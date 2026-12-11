#pragma once
#define NOMINMAX

#include <Windows.h>
#include <Psapi.h>
#include <Memoryapi.h>
#include <thread>
#include <vector>
#include <atomic>
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <limits>

// The runtime scanner is deliberately limited to the PE images that are allowed
// to contain game code.  The old implementation fell back to a raw
// 0x20000000-0x40000000 walk.  That made a byte sequence in heap/data memory
// look like a code address and allowed an out-of-module pointer to reach the
// patching code.
struct ScanModuleInfo
{
    HMODULE module;
    uintptr_t base;
    uintptr_t size;
    char name[MAX_PATH];

    ScanModuleInfo()
        : module(NULL), base(0), size(0), name{ 0 }
    {
    }
};

struct ScanRegion
{
    char* begin;
    uintptr_t size;
};

inline bool GetModuleImageBounds(HMODULE module, uintptr_t& base, uintptr_t& size)
{
    base = 0;
    size = 0;
    if (!module)
        return false;

    __try
    {
        const uintptr_t imageBase = reinterpret_cast<uintptr_t>(module);
        const IMAGE_DOS_HEADER* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(imageBase);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0)
            return false;

        // A normal PE header is near the beginning of the image.  This guard
        // also keeps a corrupt e_lfanew from turning the validation into an
        // arbitrary memory read.
        if (static_cast<uintptr_t>(dos->e_lfanew) > 0x100000u)
            return false;

        const IMAGE_NT_HEADERS* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
            imageBase + static_cast<uintptr_t>(dos->e_lfanew));
        if (nt->Signature != IMAGE_NT_SIGNATURE)
            return false;

        const uintptr_t imageSize = static_cast<uintptr_t>(nt->OptionalHeader.SizeOfImage);
        if (imageSize < 0x1000u || imageSize > 0x40000000u)
            return false;

        base = imageBase;
        size = imageSize;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        base = 0;
        size = 0;
        return false;
    }
}

inline bool GetKnownModuleInfo(HMODULE module, const char* fallbackName, ScanModuleInfo& out)
{
    uintptr_t base = 0;
    uintptr_t size = 0;
    if (!GetModuleImageBounds(module, base, size))
        return false;

    out = ScanModuleInfo();
    out.module = module;
    out.base = base;
    out.size = size;

    char path[MAX_PATH] = { 0 };
    DWORD n = GetModuleFileNameA(module, path, static_cast<DWORD>(sizeof(path)));
    const char* leaf = fallbackName ? fallbackName : "?";
    if (n != 0 && n < sizeof(path))
    {
        const char* slash = strrchr(path, '\\');
        leaf = slash ? slash + 1 : path;
    }
    lstrcpynA(out.name, leaf, static_cast<int>(sizeof(out.name)));
    return true;
}

inline bool IsRangeInModule(const ScanModuleInfo& module, const void* address, SIZE_T length)
{
    if (!address || module.base == 0 || module.size == 0)
        return false;

    const uintptr_t p = reinterpret_cast<uintptr_t>(address);
    if (p < module.base)
        return false;

    const uintptr_t offset = p - module.base;
    if (offset > module.size)
        return false;

    return static_cast<uintptr_t>(length) <= (module.size - offset);
}

inline bool GetKnownModuleForAddress(const void* address, SIZE_T length, ScanModuleInfo& out)
{
    HMODULE zula = GetModuleHandleA(NULL);
    ScanModuleInfo info;
    if (GetKnownModuleInfo(zula, "zula.exe", info) && IsRangeInModule(info, address, length))
    {
        out = info;
        return true;
    }

    HMODULE acknex = GetModuleHandleA("acknex.dll");
    if (GetKnownModuleInfo(acknex, "acknex.dll", info) && IsRangeInModule(info, address, length))
    {
        out = info;
        return true;
    }

    return false;
}

inline bool IsKnownModuleRange(const void* address, SIZE_T length)
{
    ScanModuleInfo ignored;
    return GetKnownModuleForAddress(address, length, ignored);
}

inline bool IsReadableExecutableProtection(DWORD protection)
{
    if (protection & PAGE_GUARD)
        return false;

    switch (protection & 0xFF)
    {
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
        return true;
    default:
        return false;
    }
}

inline char* ScanBasic(char* pattern, char* mask, char* begin, uintptr_t size)
{
    if (!pattern || !mask || !begin || size == 0)
        return nullptr;

    const uintptr_t patternLen = static_cast<uintptr_t>(strlen(mask));
    if (patternLen == 0 || patternLen > size)
        return nullptr;

    // Return the address of the first byte of the match, never an address
    // derived from the pattern contents or from a value read at the match.
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(begin);
    const unsigned char* wanted = reinterpret_cast<const unsigned char*>(pattern);
    for (uintptr_t i = 0; i <= size - patternLen; ++i)
    {
        bool found = true;
        for (uintptr_t j = 0; j < patternLen; ++j)
        {
            if (mask[j] != '?' && wanted[j] != bytes[i + j])
            {
                found = false;
                break;
            }
        }
        if (found)
            return begin + i;
    }
    return nullptr;
}

inline std::vector<ScanRegion> GetExecutableRegions(char* begin, uintptr_t size)
{
    std::vector<ScanRegion> regions;
    if (!begin || size == 0)
        return regions;

    const uintptr_t requestedBegin = reinterpret_cast<uintptr_t>(begin);
    if (size > (std::numeric_limits<uintptr_t>::max)() - requestedBegin)
        return regions;
    const uintptr_t requestedEnd = requestedBegin + size;

    uintptr_t address = requestedBegin;
    while (address < requestedEnd)
    {
        MEMORY_BASIC_INFORMATION mbi = {};
        if (VirtualQuery(reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)) == 0)
        {
            const uintptr_t next = address + 0x1000u;
            if (next <= address)
                break;
            address = (next < requestedEnd) ? next : requestedEnd;
            continue;
        }

        const uintptr_t regionBegin = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        const uintptr_t regionSize = static_cast<uintptr_t>(mbi.RegionSize);
        if (regionSize == 0 || regionBegin > (std::numeric_limits<uintptr_t>::max)() - regionSize)
            break;
        const uintptr_t regionEnd = regionBegin + regionSize;
        const uintptr_t next = (regionEnd > address) ? regionEnd : address + 0x1000u;

        const uintptr_t scanBegin = (regionBegin > requestedBegin) ? regionBegin : requestedBegin;
        const uintptr_t scanEnd = (regionEnd < requestedEnd) ? regionEnd : requestedEnd;
        if (mbi.State == MEM_COMMIT &&
            IsReadableExecutableProtection(mbi.Protect) &&
            scanEnd > scanBegin)
        {
            // Clip a VirtualQuery region to the requested PE image.  Without
            // this, a region that straddled the old fallback limit could
            // return a pointer outside the image being scanned.
            regions.push_back({ reinterpret_cast<char*>(scanBegin), scanEnd - scanBegin });
        }

        if (next <= address)
            break;
        address = (next < requestedEnd) ? next : requestedEnd;
    }

    return regions;
}

inline void ScanMemoryChunk(char* pattern, char* mask, char* start, uintptr_t size,
    std::atomic<char*>& foundMatch, std::atomic<bool>& stopFlag)
{
    if (foundMatch.load() != nullptr || stopFlag.load())
        return;

    char* match = ScanBasic(pattern, mask, start, size);
    if (!match)
        return;

    char* expected = nullptr;
    if (foundMatch.compare_exchange_strong(expected, match))
        stopFlag.store(true);
}

inline char* Scan(char* pattern, char* mask, char* begin, uintptr_t size)
{
    const std::vector<ScanRegion> regions = GetExecutableRegions(begin, size);
    if (regions.empty())
        return nullptr;

    unsigned int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0)
        numThreads = 1;
    numThreads = std::min<unsigned int>(numThreads, 8u);
    numThreads = std::min<unsigned int>(numThreads, static_cast<unsigned int>(regions.size()));
    if (numThreads == 0)
        return nullptr;

    std::vector<std::vector<ScanRegion>> threadRegions(numThreads);
    for (size_t i = 0; i < regions.size(); ++i)
        threadRegions[i % numThreads].push_back(regions[i]);

    std::atomic<char*> foundMatch(nullptr);
    std::atomic<bool> stopFlag(false);
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    for (unsigned int t = 0; t < numThreads; ++t)
    {
        threads.emplace_back([&, t]()
        {
            for (const ScanRegion& region : threadRegions[t])
            {
                if (foundMatch.load() != nullptr || stopFlag.load())
                    break;
                ScanMemoryChunk(pattern, mask, region.begin, region.size, foundMatch, stopFlag);
            }
        });
    }

    for (std::thread& thread : threads)
    {
        if (thread.joinable())
            thread.join();
    }
    return foundMatch.load();
}

inline char* ScanProc(char* pattern, char* mask)
{
    // Cache both successful and failed lookups, but never reuse a successful
    // pointer after its module has moved or been unloaded.
    static struct CacheEntry
    {
        char* pattern;
        char* mask;
        char* result;
    } cache[64] = {};
    static volatile LONG cacheN = 0;

    const LONG count = cacheN;
    for (LONG i = 0; i < count; ++i)
    {
        if (cache[i].pattern == pattern && cache[i].mask == mask)
        {
            if (!cache[i].result || IsKnownModuleRange(cache[i].result, 1))
                return cache[i].result;
            cache[i].result = nullptr;
            break;
        }
    }

    char* result = nullptr;
    const HMODULE modules[] = {
        GetModuleHandleA(NULL),
        GetModuleHandleA("acknex.dll")
    };

    for (HMODULE module : modules)
    {
        ScanModuleInfo info;
        if (!GetKnownModuleInfo(module, module == modules[0] ? "zula.exe" : "acknex.dll", info))
            continue;

        result = Scan(pattern, mask, reinterpret_cast<char*>(info.base), info.size);
        const SIZE_T patternLength = mask ? strlen(mask) : 0;
        if (result && IsRangeInModule(info, result, patternLength))
            break;
        result = nullptr;
    }

    const LONG slot = cacheN;
    if (slot < static_cast<LONG>(sizeof(cache) / sizeof(cache[0])))
    {
        cache[slot].pattern = pattern;
        cache[slot].mask = mask;
        cache[slot].result = result;
        cacheN = slot + 1;
    }
    return result;
}
