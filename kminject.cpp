// kminject.exe — تزریق DLL به بازی با کمک درایور کرنلی livaexternal.sys
// (همون درایوری که با KDMapper لود می‌شود). چون تخصیص حافظه داخل کرنل انجام
// می‌شود، VirtualAllocEx کاربری که BE با gle=5 رد می‌کرد دور زده می‌شود.
//
// استفاده:  kminject.exe zula.exe C:\full\path\d3dref9.dll
// پیش‌نیاز: kdmapper درایور رو لود کرده + بازی استارت شده + ادمین
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdarg.h>
#include <wchar.h>
#include "driver.h"

static void JLog(const char* msg)
{
    printf("[kminject] %s\n", msg);
    FILE* f = fopen("C:\\Users\\Public\\che2323at.log", "a");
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

int wmain(int argc, wchar_t** argv)
{
    if (argc < 3) {
        wprintf(L"Usage: kminject.exe <process.exe> <full\\path\\to.dll>\n");
        wprintf(L"Example: kminject.exe zula.exe C:\\arafafaaim\\d3dref9.dll\n");
        return 1;
    }

    // 1) پیدا کردن پروسه
    DWORD pid = FindPid(argv[1]);
    if (!pid) {
        JLogf("process not found: %ls (start the game first)", argv[1]);
        return 1;
    }
    JLogf("target: %ls pid=%lu", argv[1], pid);

    // 2) وصل شدن به درایور (باید با kdmapper لود شده باشد)
    if (!driver::find_driver()) {
        JLog("driver NOT loaded - run kdmapper_Release.exe drv.sys first");
        return 1;
    }
    driver::process_id = pid;

    // 3) پایهٔ kernel32 در پروسهٔ بازی (از داخل کرنل)
    uintptr_t tK32 = driver::module_base(pid, L"kernel32.dll");
    if (!tK32) {
        JLog("module_base(kernel32.dll) FAILED in target");
        return 1;
    }
    JLogf("target kernel32 = 0x%llX", (unsigned long long)tK32);

    // 4) آدرس LoadLibraryW در بازی = پایهٔ بازی + آفست نسخهٔ خودمان
    HMODULE localK32 = GetModuleHandleW(L"kernel32.dll");
    FARPROC localLLW = GetProcAddress(localK32, "LoadLibraryW");
    if (!localK32 || !localLLW) {
        JLog("GetProcAddress(LoadLibraryW) failed locally");
        return 1;
    }
    uintptr_t offset = (uintptr_t)localLLW - (uintptr_t)localK32;
    uintptr_t targetLLW = tK32 + offset;
    JLogf("LoadLibraryW @ target = 0x%llX (offset 0x%llX)",
        (unsigned long long)targetLLW, (unsigned long long)offset);

    // 5) مسیر کامل DLL (باید از قبل ساخته شده باشد)
    wchar_t full[MAX_PATH];
    if (!GetFullPathNameW(argv[2], MAX_PATH, full, NULL)) {
        JLog("bad dll path");
        return 1;
    }
    if (GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES) {
        JLogf("dll not found: %ls", full);
        return 1;
    }

    // 6) تخصیص حافظه در بازی (از کرنل) + نوشتن مسیر
    size_t bytesW = (wcslen(full) + 1) * sizeof(wchar_t);
    uintptr_t remote = 0;
    if (!driver::alloc_memory(pid, (uint64_t)bytesW, &remote)) {
        JLogf("alloc_memory FAILED GLE=%lu (BE may block kernel alloc too)", GetLastError());
        return 1;
    }
    JLogf("remote buffer = 0x%llX size=%zu", (unsigned long long)remote, bytesW);

    if (!driver::write_buffer(remote, full, (DWORD)bytesW)) {
        JLogf("write_buffer FAILED GLE=%lu", GetLastError());
        return 1;
    }
    JLog("path written to target");

    // 7) اجرای LoadLibraryW داخل بازی با CreateRemoteThread
    HANDLE proc = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);
    if (!proc) {
        JLogf("OpenProcess FAILED GLE=%lu (run as Administrator)", GetLastError());
        return 1;
    }

    HANDLE th = CreateRemoteThread(proc, NULL, 0,
        (LPTHREAD_START_ROUTINE)targetLLW, (LPVOID)remote, 0, NULL);
    if (!th) {
        JLogf("CreateRemoteThread FAILED GLE=%lu (BE may block thread creation)", GetLastError());
        CloseHandle(proc);
        return 1;
    }

    DWORD wait = WaitForSingleObject(th, 20000);
    DWORD code = 0;
    GetExitCodeThread(th, &code);
    CloseHandle(th);
    CloseHandle(proc);

    if (wait != WAIT_OBJECT_0) {
        JLog("LoadLibrary thread did not finish in20s");
        return 1;
    }

    if (!code) {
        JLog("LoadLibraryW returned NULL (BE file-block or dll failed to load)");
        return 1;
    }
    JLogf("LoadLibraryW OK, module base = 0x%lX", code);

    // 8) تأیید نهایی: ماژول داخل پروسهٔ بازی هست؟
    uintptr_t verify = driver::module_base(pid, L"d3dref9.dll");
    if (verify)
        JLogf("VERIFY: d3dref9.dll present in target @ 0x%llX - wait10s, press INSERT",
            (unsigned long long)verify);
    else
        JLog("VERIFY: d3dref9.dll NOT found in target module list");

    return code ? 0 : 1;
}
