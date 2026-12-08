#pragma once
#define NOMINMAX 
#include <iostream>
#include <Windows.h>
#include <tlhelp32.h>
#include <Psapi.h>
#include <Memoryapi.h>
#include <thread>
#include <vector>
#include <atomic>
#include <mutex>
#include <algorithm>

inline char* ScanBasic(char* pattern, char* mask, char* begin, uintptr_t size)
{
    uintptr_t patternLen = strlen(mask);

    for (uintptr_t i = 0; i <= size - patternLen; i++)
    {
        bool found = true;
        for (uintptr_t j = 0; j < patternLen; j++)
        {
            if (mask[j] != '?' && pattern[j] != *(char*)((uintptr_t)begin + i + j))
            {
                found = false;
                break;
            }
        }
        if (found)
        {
            return (begin + i);
        }
    }
    return nullptr;
}

inline std::vector<MEMORY_BASIC_INFORMATION> GetReadableWritableRegions(char* begin, uintptr_t size)
{
    std::vector<MEMORY_BASIC_INFORMATION> regions;
    MEMORY_BASIC_INFORMATION mbi{};

    char* addr = begin;
    char* end = begin + size;

    while (addr < end)
    {
        if (VirtualQuery(addr, &mbi, sizeof(mbi)) == 0)
        {
            addr += 0x1000;
            continue;
        }

        if (mbi.State == MEM_COMMIT &&
            (mbi.Protect & PAGE_EXECUTE_READWRITE))
        {
            regions.push_back(mbi);
        }

        addr += mbi.RegionSize;
    }

    return regions;
}

inline void ScanMemoryChunk(char* pattern, char* mask, char* start, uintptr_t size, std::atomic<char*>& foundMatch, std::atomic<bool>& stopFlag)
{
    if (foundMatch.load() != nullptr || stopFlag.load())
        return;

    char* match = ScanBasic(pattern, mask, start, size);
    if (match != nullptr)
    {
        char* expected = nullptr;
        if (foundMatch.compare_exchange_strong(expected, match))
        {
            stopFlag.store(true);
        }
    }
}

inline char* Scan(char* pattern, char* mask, char* begin, uintptr_t size)
{
    std::vector<MEMORY_BASIC_INFORMATION> regions = GetReadableWritableRegions(begin, size);

    if (regions.empty())
        return nullptr;

    unsigned int numThreads = std::min<unsigned int>(std::thread::hardware_concurrency(), 8u);
    if (numThreads == 0)
        numThreads = 4; 

    std::vector<std::vector<MEMORY_BASIC_INFORMATION>> threadRegions(numThreads);
    for (size_t i = 0; i < regions.size(); ++i)
    {
        threadRegions[i % numThreads].push_back(regions[i]);
    }

    std::atomic<char*> foundMatch(nullptr);
    std::atomic<bool> stopFlag(false);

    std::vector<std::thread> threads;
    for (unsigned int t = 0; t < numThreads; ++t)
    {
        threads.emplace_back([&, t]()
            {
                for (const auto& region : threadRegions[t])
                {
                    if (foundMatch.load() != nullptr || stopFlag.load())
                        break;

                    ScanMemoryChunk(pattern, mask, (char*)region.BaseAddress, region.RegionSize, foundMatch, stopFlag);
                }
            }
        );
    }

    for (auto& th : threads)
    {
        if (th.joinable())
            th.join();
    }

    return foundMatch.load();
}

inline char* ScanProc(char* pattern, char* mask)
{
    uintptr_t maxAddress;
    char* begin = reinterpret_cast<char*>(0x20000000);

    if (sizeof(void*) == 8)
    {
        maxAddress = 0x40000000;
    }
    else
    {
        maxAddress = 0x40000000; 
    }

    uintptr_t size = maxAddress - reinterpret_cast<uintptr_t>(begin);

    return Scan(pattern, mask, begin, size);
}

