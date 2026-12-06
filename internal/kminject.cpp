// ============================================================================
// kminject.exe — unified internal loader (professional edition)
//   * kernel path via livaexternal.sys (KDMapper) — bypasses BE's usermode
//     VirtualAllocEx block (gle=5) by allocating inside the target from kernel
//   * zero-arg full auto: waits for the game, auto-starts kdmapper if the
//     driver is not loaded, injects the DLL that sits next to this exe
//   * every step prints [..]/[OK]/[FAIL] and appends to
//     C:\Users\Public\che2323at.log
//
// usage:
//   kminject.exe                    auto: zula.exe + d3dref9.dll (next to exe)
//   kminject.exe <file.dll>         auto process, explicit dll
//   kminject.exe <process.exe>      explicit process, auto dll
//   kminject.exe <process.exe> <file.dll>   explicit both (legacy)
// ============================================================================
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdarg.h>
#include <wchar.h>
#include <string.h> // _stricmp/strncpy در هاک IAT
#include "driver.h"

#define LOG_FILE "C:\\Users\\Public\\che2323at.log"

static void JLog(const char* msg)
{
    printf("[kminject] %s\n", msg);
    FILE* f = fopen(LOG_FILE, "a");
    if (f) {
        fprintf(f, "[kminject] %s\n", msg);
        fclose(f);
    }
}

static void JLogf(const char* fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    JLog(buf);
}

// wide -> UTF-8: %ls in the English locale returns empty for Persian paths
static void JLogw(const wchar_t* msg)
{
    char utf8[1024];
    int n = WideCharToMultiByte(CP_UTF8, 0, msg, -1, utf8, sizeof(utf8), NULL, NULL);
    if (n > 0)
        JLog(utf8);
    else
        JLog("(path could not be converted for log)");
}

static bool EndsWithI(const wchar_t* s, const wchar_t* suffix)
{
    size_t ls = wcslen(s), lf = wcslen(suffix);
    if (ls < lf) return false;
    return _wcsicmp(s + ls - lf, suffix) == 0;
}

static bool FileExists(const wchar_t* p)
{
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static void ExeDir(wchar_t* out, size_t cch)
{
    GetModuleFileNameW(NULL, out, (DWORD)cch);
    wchar_t* slash = wcsrchr(out, L'\\');
    if (slash) *slash = 0;
}

// ---- find pid (waits up to timeout_ms for the process to appear) ----------
static DWORD FindPidWait(const wchar_t* name, DWORD timeout_ms)
{
    DWORD waited = 0;
    bool announced = false;
    while (waited <= timeout_ms) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32W pe;
            pe.dwSize = sizeof(pe);
            DWORD pid = 0;
            if (Process32FirstW(snap, &pe)) {
                do {
                    if (_wcsicmp(pe.szExeFile, name) == 0) {
                        pid = pe.th32ProcessID;
                        break;
                    }
                } while (Process32NextW(snap, &pe));
            }
            CloseHandle(snap);
            if (pid) return pid;
        }
        if (!announced) {
            JLogf("waiting for %ls ... (up to %lus)", name, (unsigned long)(timeout_ms / 1000));
            announced = true;
        }
        Sleep(500);
        waited += 500;
    }
    return 0;
}

// ---- locate kdmapper.exe --------------------------------------------------
static bool FindKdmapper(wchar_t* out, size_t cch)
{
    wchar_t dir[MAX_PATH];
    ExeDir(dir, MAX_PATH);

    // next to this exe / repo root
    const wchar_t* names[] = { L"kdmapper_Release.exe", L"kdmapper.exe" };
    for (int i = 0; i < 2; i++) {
        wchar_t c[MAX_PATH];
        swprintf_s(c, L"%s\\%s", dir, names[i]);
        if (FileExists(c)) { wcsncpy_s(out, cch, c, _TRUNCATE); return true; }
        swprintf_s(c, L"%s\\..\\%s", dir, names[i]);
        if (FileExists(c)) { wcsncpy_s(out, cch, c, _TRUNCATE); return true; }
    }

    // %USERPROFILE%\Downloads (typical manual download locations)
    const wchar_t* up = _wgetenv(L"USERPROFILE");
    if (up) {
        wchar_t c[MAX_PATH];
        swprintf_s(c, L"%s\\Downloads\\KDMapper-master\\kdmapper\\x64\\Release\\kdmapper_Release.exe", up);
        if (FileExists(c)) { wcsncpy_s(out, cch, c, _TRUNCATE); return true; }
        swprintf_s(c, L"%s\\Downloads\\kdmapper_Release.exe", up);
        if (FileExists(c)) { wcsncpy_s(out, cch, c, _TRUNCATE); return true; }
    }
    return false;
}

// ---- locate newest drv.sys under repo root (any subdir, newest wins) ------
static bool FindDrvSys(wchar_t* out, size_t cch)
{
    wchar_t dir[MAX_PATH];
    ExeDir(dir, MAX_PATH);              // <repo>\internal
    wchar_t root[MAX_PATH];
    swprintf_s(root, L"%s\\..", dir);   // <repo>

    wchar_t pattern[MAX_PATH];
    swprintf_s(pattern, L"%s\\*", root);

    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return false;

    ULONGLONG bestTime = 0;
    bool found = false;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (fd.cFileName[0] == L'.') continue;

        wchar_t cand[MAX_PATH];
        swprintf_s(cand, L"%s\\%s\\x64\\Release\\drv.sys", root, fd.cFileName);
        if (FileExists(cand)) {
            ULONGLONG t = ((ULONGLONG)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime;
            if (t >= bestTime) {
                bestTime = t;
                wcsncpy_s(out, cch, cand, _TRUNCATE);
                found = true;
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

// ---- make sure livaexternal.sys is loaded (auto-kdmapper if needed) -------
static bool EnsureDriver()
{
    if (driver::find_driver() && driver::is_new_driver()) {
        JLog("[1/7] driver: loaded (new IOCTLs ready)");
        return true;
    }

    if (driver::is_connected()) {
        JLog("[1/7] driver: OLD instance loaded - running kdmapper with new drv.sys ...");
    } else {
        JLog("[1/7] driver: not loaded - trying kdmapper automatically...");
    }

    wchar_t km[MAX_PATH], drv[MAX_PATH];
    if (!FindKdmapper(km, MAX_PATH)) {
        JLog("[FAIL] kdmapper not found (looked: next to exe, repo root, %USERPROFILE%\\Downloads)");
        JLog("       run it manually: kdmapper_Release.exe <path>\\drv.sys");
        return false;
    }
    if (!FindDrvSys(drv, MAX_PATH)) {
        JLog("[FAIL] drv.sys not found under repo (expected */x64/Release/drv.sys)");
        JLog("       rebuild it: msbuild amozesh\\drv.vcxproj /p:Configuration=Release /p:Platform=x64");
        return false;
    }

    wchar_t cmd[MAX_PATH * 2 + 16];
    swprintf_s(cmd, L"\"%s\" \"%s\"", km, drv);
    wchar_t wmsg[MAX_PATH * 2 + 32];
    swprintf_s(wmsg, L"running: %s", cmd);
    JLogw(wmsg);

    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = { 0 };
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
        JLogf("[FAIL] CreateProcess(kdmapper) GLE=%lu", GetLastError());
        return false;
    }
    WaitForSingleObject(pi.hProcess, 20000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (!driver::find_driver()) {
        JLog("[FAIL] driver still not loaded after kdmapper (check its console output / run as Admin)");
        return false;
    }
    if (!driver::is_new_driver()) {
        JLog("[FAIL] kdmapper did NOT upgrade the driver.");
        JLog("       most likely the game/BattlEye was already running (blocks kdmapper).");
        JLog("       1) close the game + its launcher completely");
        JLog("       2) run kdmapper manually with repo\\...\\x64\\Release\\drv.sys");
        JLog("       3) start the game, then run kminject again");
        JLog("       (paste the kdmapper console output if it still fails)");
        return false;
    }
    JLog("[1/7] driver: loaded OK (new IOCTLs via kdmapper)");
    return true;
}

// ---- fallback execution: IAT hook — بازی خودش LoadLibraryW را صدا می‌زند ---
// (APIهای ساخت ترد از ntoskrnl حذف شدن → ترد جدیدی نمی‌سازیم؛ یکی از
// توابعی که بازی مدام صدا می‌زند (GetTickCount و ...) را هاک می‌کنیم)
static bool IatHookExec(uint32_t pid, uintptr_t targetLLW, uintptr_t remotePath)
{
    uintptr_t zbase = driver::module_base(pid, L"zula.exe");
    if (!zbase) { JLog("[hook] zula.exe base not found"); return false; }
    JLogf("[hook] zula.exe @ 0x%llX", (unsigned long long)zbase);

    IMAGE_DOS_HEADER dos;
    if (!driver::read_buffer(zbase, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE) {
        JLog("[hook] bad DOS header"); return false;
    }
    IMAGE_NT_HEADERS32 nt;
    if (!driver::read_buffer(zbase + dos.e_lfanew, &nt, sizeof(nt)) || nt.Signature != IMAGE_NT_SIGNATURE) {
        JLog("[hook] bad NT header"); return false;
    }

    uint32_t impRva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!impRva) { JLog("[hook] no import directory"); return false; }

    static const char* wantFns[] = {
        // timing (frame loops)
        "GetTickCount", "GetTickCount64", "QueryPerformanceCounter",
        "timeGetTime", "GetLocalTime", "GetSystemTime", "GetSystemTimeAsFileTime",
        // input / message pump (per-frame)
        "GetAsyncKeyState", "GetAsyncKeyState", "PeekMessageA", "PeekMessageW",
        "GetMessageA", "GetMessageW", "DispatchMessageA", "DispatchMessageW",
        "PostMessageA", "PostThreadMessageA", "TranslateMessage",
        "GetCursorPos", "SetCursorPos", "GetKeyState", "GetKeyboardState",
        "GetSystemMetrics", "ShowCursor",
        // misc hot kernel32
        "Sleep", "SwitchToThread", "GetLastError", "SetLastError",
        "GetModuleHandleA", "GetModuleHandleW", "GetModuleFileNameA",
        "MultiByteToWideChar", "WideCharToMultiByte",
        "lstrlenA", "lstrlenW", "lstrcmpiA", "lstrcpyA",
        "CreateFileA", "CreateFileW", "ReadFile", "WriteFile", "CloseHandle",
        "GetFileSize", "GetFullPathNameA", "GetFullPathNameW",
        "HeapAlloc", "HeapFree", "HeapReAlloc", "GetProcessHeap",
        "VirtualAlloc", "VirtualFree", "VirtualProtect",
        "GlobalAlloc", "GlobalFree", "GlobalLock", "GlobalUnlock",
        "LoadLibraryA", "LoadLibraryW", "LoadLibraryExA", "GetProcAddress", "FreeLibrary",
        "WaitForSingleObject", "WaitForMultipleObjects",
        "CreateEventA", "CreateEventW", "SetEvent", "ResetEvent",
        "CreateMutexA", "ReleaseMutex",
        "InitializeCriticalSection", "EnterCriticalSection",
        "LeaveCriticalSection", "DeleteCriticalSection",
        "TlsGetValue", "TlsSetValue",
        "IsDebuggerPresent", "CheckRemoteDebuggerPresent",
        "GetVersionExA", "GetComputerNameA", "GetUserNameA",
        "GetPrivateProfileStringA", "WritePrivateProfileStringA",
        "RegOpenKeyExA", "RegQueryValueExA", "RegCloseKey",
        // winmm / network (per-frame in games)
        "timeBeginPeriod", "timeEndPeriod", "joyGetPos",
        "select", "recv", "send", "WSASend", "WSARecv", "socket", "closesocket",
        "CoInitialize", "CoInitializeEx", "CoCreateInstance"
    };

    uint32_t iatVa = 0, origFn = 0, dllCount = 0, fnCount = 0;
    char foundName[64] = { 0 };
    for (uint32_t di = 0; di < 128 && !iatVa; di++) {
        IMAGE_IMPORT_DESCRIPTOR desc;
        if (!driver::read_buffer(zbase + impRva + di * sizeof(desc), &desc, sizeof(desc))) {
            JLogf("[hook] desc read failed at index %u", di);
            break;
        }
        if (!desc.FirstThunk) break;
        dllCount++;
        char dllname[48] = { 0 };
        driver::read_buffer(zbase + desc.Name, dllname, sizeof(dllname) - 1);
        JLogf("[hook] scanning dll: %s", dllname[0] ? dllname : "?");
        uint32_t ilt = desc.OriginalFirstThunk ? desc.OriginalFirstThunk : desc.FirstThunk;
        for (uint32_t ti = 0; ti < 512; ti++) {
            IMAGE_THUNK_DATA32 thunk;
            if (!driver::read_buffer(zbase + ilt + ti * 4, &thunk, 4)) {
                JLogf("[hook] thunk read failed in %s at %u", dllname, ti);
                break;
            }
            if (!thunk.u1.AddressOfData) break;
            if (thunk.u1.Ordinal & IMAGE_ORDINAL_FLAG32) continue;
            fnCount++;
            char fname[64] = { 0 };
            if (!driver::read_buffer(zbase + thunk.u1.AddressOfData + 2, fname, sizeof(fname) - 1)) continue;
            for (size_t w = 0; w < sizeof(wantFns) / sizeof(wantFns[0]); w++) {
                if (_stricmp(fname, wantFns[w]) == 0) {
                    uint32_t slot = (uint32_t)(zbase + desc.FirstThunk + ti * 4);
                    uint32_t cur = 0;
                    if (!driver::read_buffer(slot, &cur, 4) || !cur) break;
                    iatVa = slot; origFn = cur;
                    strncpy(foundName, fname, sizeof(foundName) - 1);
                    break;
                }
            }
            if (iatVa) break;
        }
    }
    if (!iatVa || !origFn) {
        JLogf("[hook] no suitable import - scanned %u dlls / %u named fns", dllCount, fnCount);
        return false;
    }
    if (targetLLW > 0xFFFFFFFFull || remotePath > 0xFFFFFFFFull || origFn > 0xFFFFFFFFull) {
        JLog("[hook] address above4GB - x86 shellcode cannot use it"); return false;
    }
    JLogf("[hook] IAT slot for %s @ 0x%X -> orig 0x%X", foundName, iatVa, origFn);

    // RWX buffer for shellcode (falloc = PAGE_EXECUTE_READWRITE + fault-in)
    uintptr_t scA = 0;
    if (!driver::alloc_memory(pid, (uint64_t)64, &scA) || !scA) {
        JLogf("[hook] shellcode alloc GLE=%lu", GetLastError()); return false;
    }
    JLogf("[hook] shellcode @ 0x%llX", (unsigned long long)scA);
    if (scA > 0xFFFFFFFFull) { JLog("[hook] shellcode above4GB"); return false; }

    // x86 shellcode: cmp [flag],0 / jne orig / mov [flag],1 / push path /
    //                call LoadLibraryW / jmp orig / flag:0
    // layout: 0..6 cmp |7..8 jne(+0x14→29) |9..18 mov |19..23 push |
    //         24..28 call |29..33 jmp |34..37 flag
    unsigned char scb[40] = { 0 };
    uint32_t flagAbs = (uint32_t)(scA + 34);
    scb[0] = 0x83; scb[1] = 0x3D; *(uint32_t*)&scb[2] = flagAbs; scb[6] = 0x00;
    scb[7] = 0x75; scb[8] = 0x14;
    scb[9] = 0xC7; scb[10] = 0x05; *(uint32_t*)&scb[11] = flagAbs; *(uint32_t*)&scb[15] = 1;
    scb[19] = 0x68; *(uint32_t*)&scb[20] = (uint32_t)remotePath;
    scb[24] = 0xE8; *(int32_t*)&scb[25] = (int32_t)((int64_t)targetLLW - (int64_t)(scA + 29));
    scb[29] = 0xE9; *(int32_t*)&scb[30] = (int32_t)((int64_t)origFn - (int64_t)(scA + 34));

    if (!driver::write_buffer(scA, scb, 38)) {
        JLogf("[hook] shellcode write GLE=%lu", GetLastError()); return false;
    }
    unsigned char rb[40] = { 0 };
    if (!driver::read_buffer(scA, rb, 38)) { JLog("[hook] shellcode read failed"); return false; }
    for (int k = 0; k < 38; k++) if (rb[k] != scb[k]) { JLog("[hook] shellcode read-back mismatch"); return false; }

    // patch IAT (صفحه ReadOnly — درایور با CR0.WP می‌نویسد)
    uint32_t sc32 = (uint32_t)scA;
    if (!driver::write_buffer(iatVa, &sc32, 4)) {
        JLogf("[hook] IAT patch GLE=%lu", GetLastError()); return false;
    }
    uint32_t chk = 0;
    if (!driver::read_buffer(iatVa, &chk, 4) || chk != sc32) {
        JLog("[hook] IAT patch read-back mismatch"); return false;
    }
    JLog("[hook] IAT patched - waiting for the game to call it...");

    for (int i = 0; i < 30 && !driver::module_base(pid, L"d3dref9.dll"); i++)
        Sleep(500);
    return driver::module_base(pid, L"d3dref9.dll") != 0;
}

int wmain(int argc, wchar_t** argv)
{
    SetConsoleTitleW(L"internal loader");
    printf("============================================\n");
    printf(" internal loader  (kernel injection path)\n");
    printf("============================================\n");

    // ---- resolve process name + dll path from args ------------------------
    const wchar_t* procName = L"zula.exe";
    wchar_t dllPath[MAX_PATH] = { 0 };
    wchar_t defDll[MAX_PATH];

    if (argc == 2) {
        if (EndsWithI(argv[1], L".dll")) {
            wcsncpy_s(dllPath, argv[1], _TRUNCATE);
        } else {
            procName = argv[1];
        }
    } else if (argc >= 3) {
        procName = argv[1];
        wcsncpy_s(dllPath, argv[2], _TRUNCATE);
    }

    if (!dllPath[0]) {
        // default: d3dref9.dll next to this exe (internal\d3dref9.dll)
        ExeDir(defDll, MAX_PATH);
        wcscat_s(defDll, L"\\d3dref9.dll");
        wcsncpy_s(dllPath, defDll, _TRUNCATE);
    }

    wchar_t full[MAX_PATH];
    if (!GetFullPathNameW(dllPath, MAX_PATH, full, NULL) ||
        GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES) {
        JLogf("[FAIL] dll not found: %ls (build first: internal\\build_internal.bat)", dllPath);
        return 1;
    }
    JLogf("dll: %ls", full);

    // ---- wait for the game -------------------------------------------------
    DWORD pid = FindPidWait(procName, 30000);
    if (!pid) {
        JLogf("[FAIL] %ls not found after30s - start the game first", procName);
        return 1;
    }
    JLogf("[2/7] game: %ls pid=%lu", procName, pid);

    // ---- driver ------------------------------------------------------------
    if (!EnsureDriver()) return 1;
    driver::process_id = pid;

    // ---- target kernel32 + LoadLibraryW -----------------------------------
    uintptr_t tK32 = driver::module_base(pid, L"kernel32.dll");
    if (!tK32) {
        DWORD gle = GetLastError();
        if (gle == KMI_ERROR_OLD_DRIVER)
            JLog("[FAIL] OLD driver (no code_mb) - kminject should have auto-upgraded; re-run me");
        else
            JLogf("[FAIL] module_base(kernel32.dll) failed in target, GLE=%lu", gle);
        return 1;
    }

    HMODULE localK32 = GetModuleHandleW(L"kernel32.dll");
    FARPROC localLLW = GetProcAddress(localK32, "LoadLibraryW");
    if (!localK32 || !localLLW) {
        JLog("[FAIL] GetProcAddress(LoadLibraryW) failed locally");
        return 1;
    }
    uintptr_t targetLLW = tK32 + ((uintptr_t)localLLW - (uintptr_t)localK32);
    JLogf("[3/7] kernel32@target=0x%llX  LoadLibraryW=0x%llX",
        (unsigned long long)tK32, (unsigned long long)targetLLW);

    // ---- kernel alloc + write path ----------------------------------------
    size_t bytesW = (wcslen(full) + 1) * sizeof(wchar_t);
    uintptr_t remote = 0;
    if (!driver::alloc_memory(pid, (uint64_t)bytesW, &remote)) {
        DWORD gle = GetLastError();
        if (gle == KMI_ERROR_OLD_DRIVER) {
            JLog("[FAIL] driver is OLD - rebuild drv.sys (new IOCTL missing) with msbuild, then re-run kdmapper");
        } else {
            JLogf("[FAIL] kernel alloc GLE=%lu (BE may block this too)", gle);
        }
        return 1;
    }
    if (remote > 0x7FFFFFFFull) {
        JLogf("[FAIL] kernel buffer 0x%llX is above4GB - x86 target cannot use it", remote);
        return 1;
    }
    if (!driver::write_buffer(remote, full, (DWORD)bytesW)) {
        JLogf("[FAIL] write_buffer GLE=%lu", GetLastError());
        return 1;
    }
    // راستی‌آزمایی: واقعاً نوشته شده؟ (قبلاً write بدون نتیجه SUCCESS می‌داد)
    {
        wchar_t rb[MAX_PATH] = { 0 };
        if (!driver::read_buffer(remote, rb, (DWORD)bytesW) || wcscmp(rb, full) != 0) {
            JLog("[FAIL] write read-back mismatch - path did NOT land in target memory");
            return 1;
        }
    }
    JLogf("[4/7] remote buffer=0x%llX (%zu bytes) - path written + read-back OK",
        (unsigned long long)remote, bytesW);

    // ---- create the thread IN-KERNEL first (BE blocks usermode CRT);
    //      if the OS removed all thread APIs (GLE=127) or BE blocks it →
    //      fall back to the IAT hook (game calls LoadLibraryW itself)
    if (!driver::create_thread(pid, targetLLW, remote)) {
        DWORD gle = GetLastError();
        JLogf("[info] kernel thread create GLE=%lu - falling back to IAT hook", gle);
        if (!IatHookExec(pid, targetLLW, remote)) {
            JLog("[FAIL] IAT hook fallback failed (see [hook] lines above)");
            return 1;
        }
        JLog("[5/7] IAT hook executed LoadLibraryW (no thread needed)");
    } else {
        JLog("[5/7] kernel thread started - LoadLibraryW running...");
    }

    // ---- verify (poll up to10s while LoadLibrary finishes) ------------------
    uintptr_t verify = 0;
    for (int i = 0; i < 20 && !verify; i++) {
        verify = driver::module_base(pid, L"d3dref9.dll");
        if (!verify)
            Sleep(500);
    }
    if (!verify) {
        JLog("[6/7] VERIFY FAIL: thread ran but d3dref9.dll not in target module list");
        JLog("       (BE content-block on the dll? or LoadLibraryW returned NULL)");
        return 1;
    }
    JLogf("[6/7] VERIFY OK: d3dref9.dll @ 0x%llX", (unsigned long long)verify);

    JLog("[7/7] DONE - wait10 seconds, then press INSERT in-game");
    printf("\n>>> SUCCESS - menu key: INSERT\n");
    return 0;
}
