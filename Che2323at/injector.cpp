// injector.cpp — لودر سادهٔ DLL (روش LoadLibrary از راه دور)
// باید 32 بیتی بیلد بشه تا با zula.exe (x86) هم‌بیت باشه.
// استفاده:  injector.exe zula.exe C:\full\path\che2323at.dll
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <wchar.h>

static DWORD FindPid(const wchar_t* name)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return 0;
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
    return pid;
}

// همهٔ اتفاق‌ها رو توی همون لاگ DLL می‌نویسیم تا تایم‌لاین کامل باشه
static void InjectLog(const char* msg)
{
    FILE* f = fopen("C:\\Users\\Public\\che2323at.log", "a");
    if (f) {
        fprintf(f, "[injector] %s\n", msg);
        fclose(f);
    }
}

int wmain(int argc, wchar_t** argv)
{
    if (argc < 3) {
        wprintf(L"Usage: injector.exe <process.exe> <full\\path\\to.dll>\n");
        wprintf(L"Example: injector.exe zula.exe C:\\arafafaaim\\che2323at.dll\n");
        return 1;
    }

    DWORD pid = FindPid(argv[1]);
    if (!pid) {
        wprintf(L"[-] process not found: %s\n", argv[1]);
        char m[160];
        sprintf_s(m, "process not found: %ls (start the game first)", argv[1]);
        InjectLog(m);
        return 1;
    }
    wprintf(L"[+] pid=%lu\n", pid);
    {
        char m[96];
        sprintf_s(m, "target found: %ls pid=%lu", argv[1], pid);
        InjectLog(m);
    }

    wchar_t full[MAX_PATH];
    if (!GetFullPathNameW(argv[2], MAX_PATH, full, NULL)) {
        wprintf(L"[-] bad dll path\n");
        InjectLog("bad dll path");
        return 1;
    }
    if (GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES) {
        wprintf(L"[-] dll not found: %s\n", full);
        char m[MAX_PATH + 32];
        sprintf_s(m, "dll not found: %ls", full);
        InjectLog(m);
        return 1;
    }

    HANDLE proc = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);
    if (!proc) {
        wprintf(L"[-] OpenProcess failed, gle=%lu (run as Administrator)\n", GetLastError());
        char m[128];
        sprintf_s(m, "OpenProcess failed gle=%lu (run as Administrator)", GetLastError());
        InjectLog(m);
        return 1;
    }

    size_t bytes = (wcslen(full) + 1) * sizeof(wchar_t);
    LPVOID remote = VirtualAllocEx(proc, NULL, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        wprintf(L"[-] VirtualAllocEx failed, gle=%lu\n", GetLastError());
        CloseHandle(proc);
        return 1;
    }
    if (!WriteProcessMemory(proc, remote, full, bytes, NULL)) {
        wprintf(L"[-] WriteProcessMemory failed, gle=%lu\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }

    // LoadLibraryW در همهٔ پروسه‌های هم‌بیت (x86) یک آدرس دارد
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    FARPROC loadLib = GetProcAddress(k32, "LoadLibraryW");
    if (!loadLib) {
        wprintf(L"[-] GetProcAddress(LoadLibraryW) failed\n");
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }

    HANDLE th = CreateRemoteThread(proc, NULL, 0, (LPTHREAD_START_ROUTINE)loadLib, remote, 0, NULL);
    if (!th) {
        wprintf(L"[-] CreateRemoteThread failed, gle=%lu\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }

    WaitForSingleObject(th, 20000);
    DWORD code = 0;
    GetExitCodeThread(th, &code);
    if (code) {
        wprintf(L"[+] injected OK, module base = 0x%lX\n", code);
        char m[MAX_PATH + 96];
        sprintf_s(m, "injected OK pid=%lu base=0x%lX dll=%ls", pid, code, full);
        InjectLog(m);
    }
    else {
        wprintf(L"[-] LoadLibraryW returned NULL (dll failed to load — check C:\\Users\\Public\\che2323at.log)\n");
        InjectLog("LoadLibraryW returned NULL (dll failed to load in game process)");
    }

    CloseHandle(th);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);
    return code ? 0 : 1;
}
