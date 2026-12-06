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
//   kminject.exe                    auto: zula.exe + d3dx9_47.dll (next to exe)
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
#include <string>   // MergeGameLogs (std::string)
#include "driver.h"

#define LOG_FILE "C:\\Users\\Public\\che2323at.log"

// لاگ کنار خود exe (internal\kminject.log) — همین فایل را DLL داخل بازی
// هم می‌نویسد (کنار خودش همان پوشه است) → فقط یک فایل برای کاربر
static char g_logPath[MAX_PATH] = "kminject.log";

static void InitLogPath()
{
    char mod[MAX_PATH] = { 0 };
    DWORD n = GetModuleFileNameA(NULL, mod, MAX_PATH);
    if (n && n < MAX_PATH) {
        for (char* p = mod; *p; p++) {
            if (*p == '\\') {
                // نام فایل را با kminject.log عوض کن
                char* last = p;
                // آخرین بک‌اسلش
                for (char* q = p; *q; q++) if (*q == '\\') last = q;
                if (last != mod) {
                    size_t pos = (size_t)(last - mod) + 1;
                    memcpy(g_logPath, mod, pos);
                    memcpy(g_logPath + pos, "kminject.log", 13); // شامل \0
                }
                break;
            }
        }
    }
}

// کشیدن لاگ سمت بازی (که ممکنه BE اجازهٔ نوشتن تو پوشهٔ پروژه رو نداده)
// داخل همین فایل — کاربر فقط یک فایل ببیند
static void JLog(const char* msg);      // forward (تعریف بعد از این بلاک است)
static void JLogf(const char* fmt, ...);

static void MergeIntoLog(const char* srcPath)
{
    FILE* in = fopen(srcPath, "r");
    if (!in) return;
    FILE* out = fopen(g_logPath, "a");
    if (!out) { fclose(in); return; }
    fprintf(out, "\n===== game-side log: %s =====\n", srcPath);
    char buf[512];
    while (fgets(buf, sizeof(buf), in)) fputs(buf, out);
    fclose(in);
    fclose(out);
    JLogf("[merge] appended: %s", srcPath);
}

static void MergeGameLogs()
{
    char tp[MAX_PATH];
    DWORD n = GetTempPathA(MAX_PATH, tp);
    if (n && n < MAX_PATH) {
        std::string a = std::string(tp) + "kminject.log";
        MergeIntoLog(a.c_str());
        std::string b = std::string(tp) + "che2323at.log";
        MergeIntoLog(b.c_str());
    }
    MergeIntoLog("C:\\Users\\Public\\che2323at.log");
    MergeIntoLog("F:\\Zula\\Game\\che2323at.log"); // پوشهٔ خود بازی (مقصد اول DLL)
}

static void JLog(const char* msg)
{
    printf("[kminject] %s\n", msg);
    FILE* f = fopen(g_logPath, "a");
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

// ---- fallback1: SetWindowsHookEx(WH_GETMESSAGE) — تکنیک face-injector-v2 ---
// نه handle لازم دارد (فقط thread_id → BE از مسدودکنندهٔ handle عبور می‌کند)،
// نه API حذف‌شدهٔ کرنل (مشکل GLE=127): سیستم خودش shellcode را داخل حلقهٔ
// پیام بازی اجرا می‌کند؛ PostThreadMessage(WM_NULL) تضمین اجراست.
static uint32_t g_hook_pid = 0;
static DWORD g_hook_tid = 0;
static bool g_hook_visible_only = true;

static BOOL CALLBACK EnumWndForTid(HWND hw, LPARAM)
{
    DWORD p = 0;
    DWORD t = GetWindowThreadProcessId(hw, &p);
    if (p == g_hook_pid && (!g_hook_visible_only || IsWindowVisible(hw))) {
        g_hook_tid = t;
        return FALSE;
    }
    return TRUE;
}

static bool SetHookExec(uint32_t pid, uintptr_t targetLLW, uintptr_t remotePath)
{
    //1) تردِ پنجرهٔ بازی (همون تردی که حلقهٔ پیام را pump می‌کند)
    g_hook_pid = pid; g_hook_tid = 0; g_hook_visible_only = true;
    EnumWindows(EnumWndForTid, 0);
    if (!g_hook_tid) { // اگه پنجرهٔ visible پیدا نشد، هر پنجره‌ای
        g_hook_visible_only = false;
        EnumWindows(EnumWndForTid, 0);
    }
    if (!g_hook_tid) { JLog("[hook2] game window/thread not found"); return false; }
    JLogf("[hook2] game thread id = %u", g_hook_tid);

    //2) CallNextHookEx در بازی = همان آدرس محلی (user32 سیستمی، همه‌جا یکی)
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    uintptr_t cnh = u32 ? (uintptr_t)GetProcAddress(u32, "CallNextHookEx") : 0;
    if (!cnh) { JLog("[hook2] CallNextHookEx not found locally"); return false; }
    if (targetLLW > 0xFFFFFFFFull || remotePath > 0xFFFFFFFFull || cnh > 0xFFFFFFFFull) {
        JLog("[hook2] address above4GB - x86 shellcode cannot use it"); return false;
    }

    //3) بافر RWX + shellcode
    uintptr_t scA = 0;
    if (!driver::alloc_memory(pid, (uint64_t)64, &scA) || !scA) {
        JLogf("[hook2] shellcode alloc GLE=%lu", GetLastError()); return false;
    }
    if (scA > 0xFFFFFFFFull) { JLog("[hook2] shellcode above4GB"); return false; }
    JLogf("[hook2] shellcode @ 0x%llX", (unsigned long long)scA);

    // x86 hookproc(nCode,wParam,lParam) stdcall — یک‌بار LoadLibraryW بعد
    // زنجیره به CallNextHookEx (وگرنه پیام‌رسانی بازی خراب می‌شود):
    //   if(!flag){flag=1; LoadLibraryW(path);} return CallNextHookEx(0,...);
    // layout: 0..6 cmp |7..8 jne→29 |9..18 mov |19..23 push path |
    //         24..28 call LLW |29..403×push [esp+C] |41..42 push0 |
    //         43..47 call CNH |48..50 ret12 |51..54 flag
    unsigned char sc[60] = { 0 };
    uint32_t flagAbs = (uint32_t)(scA + 51);
    sc[0] = 0x83; sc[1] = 0x3D; *(uint32_t*)&sc[2] = flagAbs; sc[6] = 0x00;
    sc[7] = 0x75; sc[8] = 0x14;
    sc[9] = 0xC7; sc[10] = 0x05; *(uint32_t*)&sc[11] = flagAbs; *(uint32_t*)&sc[15] = 1;
    sc[19] = 0x68; *(uint32_t*)&sc[20] = (uint32_t)remotePath;
    sc[24] = 0xE8; *(int32_t*)&sc[25] = (int32_t)((int64_t)targetLLW - (int64_t)(scA + 29));
    sc[29] = 0xFF; sc[30] = 0x74; sc[31] = 0x24; sc[32] = 0x0C; // push [esp+0C] lParam
    sc[33] = 0xFF; sc[34] = 0x74; sc[35] = 0x24; sc[36] = 0x0C; // wParam
    sc[37] = 0xFF; sc[38] = 0x74; sc[39] = 0x24; sc[40] = 0x0C; // nCode
    sc[41] = 0x6A; sc[42] = 0x00;                               // push0
    sc[43] = 0xE8; *(int32_t*)&sc[44] = (int32_t)((int64_t)cnh - (int64_t)(scA + 48));
    sc[48] = 0xC2; sc[49] = 0x0C; sc[50] = 0x00;                // ret12

    if (!driver::write_buffer(scA, sc, 55)) {
        JLogf("[hook2] shellcode write GLE=%lu", GetLastError()); return false;
    }
    unsigned char rb[60] = { 0 };
    if (!driver::read_buffer(scA, rb, 55)) { JLog("[hook2] shellcode read failed"); return false; }
    for (int k = 0; k < 55; k++) if (rb[k] != sc[k]) { JLog("[hook2] shellcode read-back mismatch"); return false; }

    //4) نصب هوک + پمپ WM_NULL تا سیستم shellcode را در ترد بازی اجرا کند
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    HHOOK hh = SetWindowsHookExW(WH_GETMESSAGE, (HOOKPROC)(uintptr_t)scA, ntdll, g_hook_tid);
    if (!hh) { JLogf("[hook2] SetWindowsHookEx GLE=%lu", GetLastError()); return false; }
    JLog("[hook2] hook installed - pumping WM_NULL...");

    for (int i = 0; i < 30 && !driver::module_base(pid, L"d3dx9_47.dll"); i++) {
        PostThreadMessageW(g_hook_tid, WM_NULL, 0, 0);
        Sleep(500);
    }
    UnhookWindowsHookEx(hh);
    return driver::module_base(pid, L"d3dx9_47.dll") != 0;
}

// ---- fallback2: IAT hook — بازی خودش LoadLibraryW را صدا می‌زند ------------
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

    for (int i = 0; i < 30 && !driver::module_base(pid, L"d3dx9_47.dll"); i++)
        Sleep(500);
    return driver::module_base(pid, L"d3dx9_47.dll") != 0;
}

// نمایش مسیر کامل ماژول(ها) با اسم داده‌شده داخل پروسهٔ هدف —
// برای فهمیدن اینکه d3dx9_47 پیداشده مال ماست یا پوشهٔ بازی/System32
// (Toolhelp بدون OpenProcess — BE دسترسی handle رو بلوک می‌کنه)
static void LogModulePaths(uint32_t pid, const wchar_t* modName)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) {
        JLogf("[mod] snapshot failed GLE=%lu (only name-check available)", GetLastError());
        return;
    }
    MODULEENTRY32W me;
    me.dwSize = sizeof(me);
    bool any = false;
    if (Module32FirstW(snap, &me)) {
        do {
            if (_wcsicmp(me.szModule, modName) == 0) {
                any = true;
                JLogf("[mod] %ls @ 0x%p   path=%ls", me.szModule, me.modBaseAddr, me.szExePath);
            }
        } while (Module32NextW(snap, &me));
    }
    if (!any) JLogf("[mod] %ls: not found in snapshot", modName);
    CloseHandle(snap);
}

int wmain(int argc, wchar_t** argv)
{
    InitLogPath();
    SetConsoleTitleW(L"internal loader");
    printf("============================================\n");
    printf(" internal loader  (kernel injection path)\n");
    printf("============================================\n");
    JLogf("log file: %s", g_logPath);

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
        // default: d3dx9_47.dll next to this exe (internal\d3dx9_47.dll)
        ExeDir(defDll, MAX_PATH);
        wcscat_s(defDll, L"\\d3dx9_47.dll");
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

    // جلوگیری از تزریق تکراری به همون پروسه: LoadLibrary دومی هیچ کاری
    // نمی‌کنه (DllMain دوباره اجرا نمی‌شه) → فقط باعث سردرگمی میشه
    uintptr_t pre = driver::module_base(pid, L"d3dx9_47.dll");
    if (pre) {
        JLogf("[FAIL] d3dx9_47.dll ALREADY loaded in this game process: base=0x%llX", (unsigned long long)pre);
        LogModulePaths(pid, L"d3dx9_47.dll");
        JLog("[FAIL] If path=F:\\Zula\\Game\\... -> old sideload copy: DELETE that file.");
        JLog("[FAIL] If path=...\\internal\\... -> truly injected: close zula.exe, start fresh.");
        return 1;
    }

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

    // ---- execution chain: kernel thread (GLE=127 on modern ntoskrnl) →
    //      SetWindowsHookEx (face-injector-v2 technique) → IAT hook
    if (!driver::create_thread(pid, targetLLW, remote)) {
        DWORD gle = GetLastError();
        JLogf("[info] kernel thread create GLE=%lu - trying SetWindowsHookEx...", gle);
        if (!SetHookExec(pid, targetLLW, remote)) {
            JLog("[info] SetWindowsHookEx path failed - trying IAT hook...");
            if (!IatHookExec(pid, targetLLW, remote)) {
                JLog("[FAIL] all execution paths failed (see [hook]/[hook2] lines)");
                return 1;
            }
            JLog("[5/7] IAT hook executed LoadLibraryW (no thread needed)");
        } else {
            JLog("[5/7] SetWindowsHookEx executed LoadLibraryW (no thread needed)");
        }
    } else {
        JLog("[5/7] kernel thread started - LoadLibraryW running...");
    }

    // ---- verify (poll up to10s while LoadLibrary finishes) ------------------
    uintptr_t verify = 0;
    for (int i = 0; i < 20 && !verify; i++) {
        verify = driver::module_base(pid, L"d3dx9_47.dll");
        if (!verify)
            Sleep(500);
    }
    if (!verify) {
        JLog("[6/7] VERIFY FAIL: thread ran but d3dx9_47.dll not in target module list");
        JLog("       (BE content-block on the dll? or LoadLibraryW returned NULL)");
        return 1;
    }
    JLogf("[6/7] VERIFY OK: d3dx9_47.dll @ 0x%llX", (unsigned long long)verify);
    LogModulePaths(pid, L"d3dx9_47.dll"); // مسیر کامل: مال ماست یا جای دیگه؟
    // تشخیص: بازی از کدوم موتور گرافیکی استفاده می‌کنه؟ (GU منتظر d3d9 است)
    JLogf("[diag] d3d9=%s dxgi=%s opengl32=%s d3dx9_42=%s d3dx9_43=%s acknex=%s",
        driver::module_base(pid, L"d3d9.dll") ? "Y" : "N",
        driver::module_base(pid, L"dxgi.dll") ? "Y" : "N",
        driver::module_base(pid, L"opengl32.dll") ? "Y" : "N",
        driver::module_base(pid, L"d3dx9_42.dll") ? "Y" : "N",
        driver::module_base(pid, L"d3dx9_43.dll") ? "Y" : "N",
        driver::module_base(pid, L"acknex.dll") ? "Y" : "N");

    JLog("[7/7] DONE - wait10 seconds, then press INSERT in-game");
    printf("\n>>> SUCCESS - menu key: INSERT\n");
    // 13 ثانیه صبر تا GU از Sleep اولیه بیرون بیاد و خطوطش رو بنویسه،
    // بعد لاگ سمت بازی (TEMP/Public که بازی نوشته) رو همین‌جا اضافه کن
    JLogf("[info] waiting 13s for in-game init, then merging game log...");
    {
        // سیگنال‌های زندهٔ DLL (بدون فایل — اگه بازی نوشتن فایل رو بلوک کنه هم کار می‌کنه)
        const char* names[2] = { "Local\\che_dll_attach", "Local\\che_dll_hooks" };
        const char* labels[2] = { "DllMain-attach", "hooks-OK" };
        bool found[2] = { false, false };
        DWORD t0 = GetTickCount();
        for (int i = 0; i < 26; i++) { // ~13 ثانیه با فاصلهٔ 500ms
            for (int s = 0; s < 2; s++) {
                if (found[s]) continue;
                HANDLE ev = OpenEventA(EVENT_MODIFY_STATE, FALSE, names[s]);
                if (ev) {
                    found[s] = true;
                    CloseHandle(ev);
                    JLogf("[probe] %s signal: FOUND after %.1fs", labels[s], (GetTickCount() - t0) / 1000.0);
                }
            }
            Sleep(500);
        }
        if (!found[0]) JLogf("[probe] DllMain-attach signal: NOT FOUND (DllMain never ran?)");
        if (!found[1]) JLogf("[probe] hooks-OK signal: NOT FOUND (GU stuck before hooks)");
    }
    MergeGameLogs();
    JLogf("[info] DONE - full log (injector + game): %s", g_logPath);
    return 0;
}
