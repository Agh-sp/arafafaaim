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
#include <stdlib.h> // strtoul (تحلیل status خروجی kdmapper - C6)
#include <string>   // MergeGameLogs (std::string)
#include <vector>   // ManualMapImage (بافر تصویر PE)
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
        int uwst = 0; unsigned long long uwent = 0;
        int uw = driver::unwind_status(&uwst, &uwent);
        if (uw == 0) {
            JLog("[1/7] driver: loaded (new IOCTLs ready)");
            JLogf("[C6] unwind: registered (%llu entries) - SEH active", uwent);
            return true;
        }
        if (uw == 3) {
            JLog("[1/7] driver: loaded (new IOCTLs ready)");
            JLog("[C6] fault-free mode (SEH dependency removed - C path)");
            return true;
        }
        // IOCTL وضعیت unwind ندارد = drv.sys قدیمی → همین پایین دوباره مپ می‌شود
        JLog("[C6] loaded driver has NO unwind IOCTL (old drv.sys) - re-mapping with new drv.sys ...");
    }

    if (driver::is_connected()) {
        JLog("[1/7] driver: OLD instance loaded - running kdmapper with new drv.sys ...");
    } else {
        JLog("[1/7] driver: not loaded - trying kdmapper automatically...");
    }

    wchar_t km[MAX_PATH], drv[MAX_PATH];
    if (!FindKdmapper(km, MAX_PATH)) {
        JLog("[FAIL] kdmapper not found (looked: next to exe, repo root, %USERPROFILE%\\Downloads)");
        JLog("       run it manually: kdmapper_Release.exe <path>\\drv.sys --copy-header");
        return false;
    }
    if (!FindDrvSys(drv, MAX_PATH)) {
        JLog("[FAIL] drv.sys not found under repo (expected */x64/Release/drv.sys)");
        JLog("       rebuild it: msbuild amozesh\\drv.vcxproj /p:Configuration=Release /p:Platform=x64");
        return false;
    }

    wchar_t cmd[MAX_PATH * 2 + 32];
    // --copy-header: keep the PE headers in the mapped image (C6) - DriverEntry
    // needs them to register unwind info (RtlAddFunctionTable); without it any
    // exception in the driver = broken unwind = BSOD 0x0A.
    swprintf_s(cmd, L"\"%s\" \"%s\" --copy-header", km, drv);
    wchar_t wmsg[MAX_PATH * 2 + 32];
    swprintf_s(wmsg, L"running: %s", cmd);
    JLogw(wmsg);

    // kdmapper output -> file next to this exe. The old CREATE_NEW_CONSOLE
    // flash-by window was useless: its error never reached kminject.log.
    // Saved as kdmapper_auto_out.txt; its tail is appended to our log either way.
    wchar_t outF[MAX_PATH] = { 0 };
    GetModuleFileNameW(NULL, outF, MAX_PATH);
    wchar_t* slash = wcsrchr(outF, L'\\');
    if (slash) wcscpy_s(slash + 1, MAX_PATH - (int)(slash + 1 - outF), L"kdmapper_auto_out.txt");

    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = { 0 };
    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE }; // inheritable -> child stdout
    HANDLE hOut = CreateFileW(outF, GENERIC_WRITE, FILE_SHARE_READ, &sa,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = NULL;
    si.hStdOutput = (hOut != INVALID_HANDLE_VALUE) ? hOut : NULL;
    si.hStdError  = si.hStdOutput;
    BOOL spawned = CreateProcessW(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi);
    DWORD cgle = GetLastError();
    if (hOut != INVALID_HANDLE_VALUE) CloseHandle(hOut);
    if (!spawned) {
        JLogf("[FAIL] CreateProcess(kdmapper) GLE=%lu", cgle);
        return false;
    }
    WaitForSingleObject(pi.hProcess, 20000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    // append kdmapper's tail to our log - best effort
    {
        HANDLE hr = CreateFileW(outF, GENERIC_READ,
                                FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hr != INVALID_HANDLE_VALUE) {
            DWORD sz = GetFileSize(hr, NULL);
            const DWORD CAP = 1600;
            DWORD rd = (sz == INVALID_FILE_SIZE) ? 0 : ((sz > CAP) ? CAP : sz);
            if (rd) {
                SetFilePointer(hr, (LONG)(sz - rd), NULL, FILE_BEGIN);
                char buf[1700] = { 0 };
                DWORD got = 0;
                if (ReadFile(hr, buf, rd, &got, NULL) && got) {
                    char* p0 = buf;
                    char* nl0 = strchr(buf, '\n');
                    if (nl0 && (DWORD)(nl0 - buf) < got - 1) p0 = nl0 + 1; // drop partial line
                    JLog("---- kdmapper output (tail) ----");
                    JLog(p0);
                    JLog("---- end kdmapper output ----");
                }
                // C6 checkpoints from kdmapper's output (first 4KB)
                SetFilePointer(hr, 0, NULL, FILE_BEGIN);
                char head[4096] = { 0 };
                DWORD gotH = 0;
                if (ReadFile(hr, head, sizeof(head) - 1, &gotH, NULL) && gotH) {
                    // تأیید مثبت: هدر PE نگه داشته شده → .pdata خواندنی است
                    if (strstr(head, "Copying driver header enabled"))
                        JLog("[C6] kdmapper: PE header kept (--copy-header) - unwind info reachable");
                    // "Skipped ... PE Header" = هدر حذف شده (kdmapper قدیمی
                    // که فلگ را نمی‌فهمد) → SEH مرده → هر exception = BSOD.
                    if (strstr(head, "Skipped"))
                        JLog("[WARN] kdmapper stripped PE headers (missing --copy-header) - driver SEH will NOT work (C6)");
                    // DriverEntry رد شد؟ (fail-fast ثبت unwind در drv.sys جدید)
                    const char* deTag = "DriverEntry returned 0x";
                    char* de = strstr(head, deTag);
                    if (de) {
                        unsigned long deVal = strtoul(de + strlen(deTag), NULL, 16);
                        if (deVal) {
                            JLogf("[C6] DriverEntry FAILED 0x%08lX - register_unwind refused to load:", deVal);
                            if ((deVal & 0xF0000000ul) == 0xE0000000ul) { // packed C6 discovery status
                                unsigned sc = (deVal >> 19) & 0xFF;        // step id
                                unsigned sCand = (deVal >> 11) & 0xFF;     // candidates found
                                unsigned sCh = (deVal >> 8) & 7;           // channel
                                unsigned sEmp = (deVal >> 4) & 0xF;        // empty self-ref lists
                                unsigned sShp = deVal & 0xF;               // DFT-shaped lists
                                const char* sName =
                                    sc == 1 ? "ntoskrnl_base_scan" :
                                    sc == 2 ? "discover_list_none" :
                                    sc == 3 ? "discover_list_ambiguous" :
                                    sc == 4 ? "pdata_minmax" : "unknown_step";
                                JLogf("       [C6] step=%s cand=%u empties=%u shaped=%u channel=%s",
                                    sName, sCand, sEmp, sShp,
                                    sCh == 0 ? "code-ref" : sCh == 1 ? "brute-force" : "none");
                                if (sc >= 1 && sc <= 3)
                                    JLog("       -> next: paste 'uf nt!RtlLookupFunctionEntry' disasm (exact pattern source)");
                            }
                            else if (deVal == 0xC000007Aul)        // STATUS_PROCEDURE_NOT_FOUND
                                JLog("       required ntoskrnl export not resolvable (RtlLookupFunctionEntry) - see DbgPrint c6_fail step");
                            else if (deVal == 0xC000007Bul)        // STATUS_INVALID_IMAGE_FORMAT
                                JLog("       header/PE/scan step failed - see DbgPrint c6_fail step=...");
                            else if (deVal == 0xC0000225ul)   // STATUS_NOT_FOUND
                                JLog("       .pdata (exception directory) missing in drv.sys");
                            else if (deVal == 0xC00000BBul)   // STATUS_NOT_SUPPORTED
                                JLog("       VERIFY failed: kernel RtlLookupFunctionEntry does not see our dynamic entry (see KERNEL_LESSONS C6 phase B)");
                            else if (deVal == 0xC0000035ul)   // STATUS_OBJECT_NAME_COLLISION
                                JLog("       OLD driver instance already loaded this boot -> REBOOT, then kdmapper");
                            else
                                JLog("       (unwind registration failed - see KERNEL_LESSONS C6)");
                        }
                    }
                }
            }
            CloseHandle(hr);
        }
    }

    if (!driver::find_driver()) {
        JLog("[FAIL] driver still not loaded after kdmapper (full output above; file: kdmapper_auto_out.txt)");
        JLog("       1. run PowerShell as Administrator");
        JLog("       2. close the game + launcher FIRST (BattlEye blocks driver loads)");
        JLog("       3. or run kdmapper manually BEFORE opening the game:");
        JLog("          kdmapper_Release.exe <repo>\\...\\x64\\Release\\drv.sys --copy-header *> .\\kdmapper_out.txt");
        JLog("       4. then start the game -> MENU -> run kminject again");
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
    // C6: فقط درایوری که unwind را واقعاً ثبت کرده قابل استفاده است
    {
        int uwst = 0; unsigned long long uwent = 0;
        int uw = driver::unwind_status(&uwst, &uwent);
        if (uw == 1) {
            JLog("[FAIL] drv.sys is OLD (no unwind IOCTL = dead SEH, C6)");
            JLog("       fix: .\\fix.bat (game closed) -> REBOOT -> kdmapper --copy-header");
            return false;
        }
        if (uw != 0 && uw != 3) {
            JLogf("[FAIL] driver not usable (status=0x%08lX entries=%llu) - C6", (unsigned long)uwst, uwent);
            JLog("       kdmapper output above must show 'Copying driver header enabled'");
            return false;
        }
        if (uw == 3) {
            JLog("[C6] fault-free mode (SEH dependency removed - C path)");
        } else {
            JLogf("[C6] unwind: registered (%llu entries) - SEH active", uwent);
        }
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

// تشخیص واقعی «DLL خودِ ما» با TimeDateStamp — نسخهٔ سیستمی SysWOW64 هم
// اسم d3dref9.dll داره؛ بدون این، VERIFY همیشه دروغ میگفت
static bool ReadImageStamp(uintptr_t base, uint32_t* out)
{
    IMAGE_DOS_HEADER dos;
    if (!driver::read_buffer(base, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE)
        return false;
    if (dos.e_lfanew <= 0 || dos.e_lfanew > 0x1000) return false;
    uint32_t stamp = 0;
    // Signature(4) + FileHeader.TimeDateStamp(4) = e_lfanew + 8
    if (!driver::read_buffer(base + dos.e_lfanew + 8, &stamp, sizeof(stamp)))
        return false;
    *out = stamp;
    return true;
}

static bool LoadedOurs(uint32_t pid, uint32_t ourStamp)
{
    uintptr_t b = driver::module_base(pid, L"d3dref9.dll");
    if (!b) return false;
    uint32_t s = 0;
    return ReadImageStamp(b, &s) && s == ourStamp;
}

// سیگنال DllMain (از DLL داخل بازی) — مکمل stamp وقتی module_base
// نسخهٔ سیستمیِ اول لیست رو برگردونه
static bool AttachEventExists()
{
    HANDLE ev = OpenEventA(EVENT_MODIFY_STATE, FALSE, "Local\\che_dll_attach");
    if (ev) { CloseHandle(ev); return true; }
    return false;
}

// #136: سیگنال hooks-OK — «لود شدن» به‌تنهایی کافی نیست؛ باید هوك‌ها هم وصل شده باشند
static bool HooksEventExists()
{
    HANDLE ev = OpenEventA(EVENT_MODIFY_STATE, FALSE, "Local\\che_dll_hooks");
    if (ev) { CloseHandle(ev); return true; }
    return false;
}

// #136: ریست ایونت‌های دستیِ نشستِ قبلی قبل از تزریقِ تازه —
// ایونت‌ها manual-reset هستند و تا آخر پروسه signaled می‌مانند
static void ResetInjectEvents()
{
    const char* names[2] = { "Local\\che_dll_attach", "Local\\che_dll_hooks" };
    for (int i = 0; i < 2; i++) {
        HANDLE e = OpenEventA(EVENT_MODIFY_STATE, FALSE, names[i]);
        if (e) { ResetEvent(e); CloseHandle(e); }
    }
}

// Base of a SYSTEM image in this x86 process == its base in the x86 game:
// ASLR randomizes per image per boot, and both processes map the same file
// (System32/SysWOW64). Never walks the target - walking crashed the kernel.
static uintptr_t SysBase(uint32_t pid, const wchar_t* name)
{
    // #139: قبلاً base محلیِ خودِ اینجکتور برمی‌گشت (GetModuleHandleW/LoadLibraryExW
    // محلی + side-effect لود) → IAT بازی با آدرسِ اشتباه پر می‌شد و خط
    // «import module NOT loaded in target» هم هرگز نمی‌خورد. حالا همیشه
    // base واقعیِ درونِ بازی (0 = هنوز لود نشده).
    return driver::module_base(pid, name);
}

// pid=process, targetLLW/GMH/FL = آدرس‌ها در بازی، remotePath = بافر مسیر DLL
// شل‌کد یک‌بار: اگه d3dref9 از قبل لوده (نسخهٔ سیستمی) FreeLibrary می‌زنه،
// بعد LoadLibraryW مسیر خودِ ما رو صدا می‌زنه
static bool SetHookExec(uint32_t pid, uintptr_t targetLLW, uintptr_t targetGMH, uintptr_t targetFL, uintptr_t remotePath, uint32_t ourStamp)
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
    if (targetLLW > 0xFFFFFFFFull || targetGMH > 0xFFFFFFFFull || targetFL > 0xFFFFFFFFull ||
        remotePath > 0xFFFFFFFFull || cnh > 0xFFFFFFFFull) {
        JLog("[hook2] address above4GB - x86 shellcode cannot use it"); return false;
    }

    //3) بافر RWX + shellcode
    uintptr_t scA = 0;
    if (!driver::alloc_memory(pid, (uint64_t)160, &scA) || !scA) {
        JLogf("[hook2] shellcode alloc GLE=%lu", GetLastError()); return false;
    }
    if (scA > 0xFFFFFFFFull) { JLog("[hook2] shellcode above4GB"); return false; }
    JLogf("[hook2] shellcode @ 0x%llX", (unsigned long long)scA);

    // x86 hookproc(nCode,wParam,lParam) stdcall — با بایت وضعیت:
    //   st=0 هیچ‌وقت اجرا نشده |1=ورود |2=GMH handle داد (داره FL می‌زنه) |
    //   3=LLW اجرا شد (llwRet=نتیجه)
    // layout: 0..6 cmp |7..8 jne→75 |9..18 mov st=1 |19..28 push name+call GMH |
    //         29..30 test |31..32 jz→49 |33..42 mov st=2 |43 push eax |
    //         44..48 call FL |49..53 push path |54..58 call LLW |
    //         59..68 mov st=3 |69..74 mov llwRet,eax |75..96 chain |
    //         97..100 st |101..104 llwRet |105..128 L"d3dref9.dll\0"
    unsigned char sc[140] = { 0 };
    uint32_t stAbs = (uint32_t)(scA + 97);
    uint32_t llwAbs = (uint32_t)(scA + 101);
    uint32_t nameAbs = (uint32_t)(scA + 105);
    // cmp dword[st],0
    sc[0] = 0x83; sc[1] = 0x3D; *(uint32_t*)&sc[2] = stAbs; sc[6] = 0x00;
    // jne already(75): next=9 → rel=66
    sc[7] = 0x75; sc[8] = 66;
    // mov dword[st],1
    sc[9] = 0xC7; sc[10] = 0x05; *(uint32_t*)&sc[11] = stAbs; *(uint32_t*)&sc[15] = 1;
    // push name ; call GetModuleHandleW
    sc[19] = 0x68; *(uint32_t*)&sc[20] = nameAbs;
    sc[24] = 0xE8; *(int32_t*)&sc[25] = (int32_t)((int64_t)targetGMH - (int64_t)(scA + 29));
    // test eax,eax ; jz cont(49): next=33 → rel=16
    sc[29] = 0x85; sc[30] = 0xC0;
    sc[31] = 0x74; sc[32] = 16;
    // mov dword[st],2 ; push eax ; call FreeLibrary
    sc[33] = 0xC7; sc[34] = 0x05; *(uint32_t*)&sc[35] = stAbs; *(uint32_t*)&sc[39] = 2;
    sc[43] = 0x50;
    sc[44] = 0xE8; *(int32_t*)&sc[45] = (int32_t)((int64_t)targetFL - (int64_t)(scA + 49));
    // cont(49): push path ; call LoadLibraryW
    sc[49] = 0x68; *(uint32_t*)&sc[50] = (uint32_t)remotePath;
    sc[54] = 0xE8; *(int32_t*)&sc[55] = (int32_t)((int64_t)targetLLW - (int64_t)(scA + 59));
    // mov dword[st],3 ; mov dword[llwRet],eax
    sc[59] = 0xC7; sc[60] = 0x05; *(uint32_t*)&sc[61] = stAbs; *(uint32_t*)&sc[65] = 3;
    sc[69] = 0x89; sc[70] = 0x05; *(uint32_t*)&sc[71] = llwAbs;
    // already(75): زنجیرهٔ CallNextHookEx
    sc[75] = 0xFF; sc[76] = 0x74; sc[77] = 0x24; sc[78] = 0x0C; // push [esp+0C] lParam
    sc[79] = 0xFF; sc[80] = 0x74; sc[81] = 0x24; sc[82] = 0x0C; // wParam
    sc[83] = 0xFF; sc[84] = 0x74; sc[85] = 0x24; sc[86] = 0x0C; // nCode
    sc[87] = 0x6A; sc[88] = 0x00;                               // push0
    sc[89] = 0xE8; *(int32_t*)&sc[90] = (int32_t)((int64_t)cnh - (int64_t)(scA + 94));
    sc[94] = 0xC2; sc[95] = 0x0C; sc[96] = 0x00;                // ret12
    // st: dd0 (97..100) | llwRet: dd0 (101..104)
    // name: L"d3dref9.dll\0" (105..128)
    const wchar_t* nm = L"d3dref9.dll";
    memcpy(&sc[105], nm, 12 * sizeof(wchar_t));

    if (!driver::write_buffer(scA, sc, 129)) {
        JLogf("[hook2] shellcode write GLE=%lu", GetLastError()); return false;
    }
    unsigned char rb[140] = { 0 };
    if (!driver::read_buffer(scA, rb, 129)) { JLog("[hook2] shellcode read failed"); return false; }
    for (int k = 0; k < 129; k++) if (rb[k] != sc[k]) { JLog("[hook2] shellcode read-back mismatch"); return false; }

    //4) نصب هوک + پمپ WM_NULL تا سیستم shellcode را در ترد بازی اجرا کند
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    HHOOK hh = SetWindowsHookExW(WH_GETMESSAGE, (HOOKPROC)(uintptr_t)scA, ntdll, g_hook_tid);
    if (!hh) { JLogf("[hook2] SetWindowsHookEx GLE=%lu", GetLastError()); return false; }
    JLog("[hook2] hook installed - pumping WM_NULL...");

    // موفقیت = لود شدن DLL خودِ ما (تطابق TimeDateStamp یا سیگنال DllMain)
    for (int i = 0; i < 30 && !LoadedOurs(pid, ourStamp) && !AttachEventExists(); i++) {
        PostThreadMessageW(g_hook_tid, WM_NULL, 0, 0);
        Sleep(500);
    }
    UnhookWindowsHookEx(hh);

    // بایت وضعیت شل‌کد — دقیقاً میگه کجا وایسادیم
    uint32_t st = 0, llwRet = 0;
    driver::read_buffer(scA + 97, &st, 4);
    driver::read_buffer(scA + 101, &llwRet, 4);
    JLogf("[hook2] shellcode status=%u  LoadLibraryW=0x%08X", st, llwRet);
    if (st == 0)
        JLog("[hook2] -> shellcode NEVER RAN (hook proc not called - pump issue)");
    else if (st == 1)
        JLog("[hook2] -> ran, stopped before FreeLibrary (GMH returned NULL?)");
    else if (st == 2)
        JLog("[hook2] -> ran, stopped during FreeLibrary/LoadLibrary (crash?)");
    else if (llwRet == 0)
        JLog("[hook2] -> completed but LoadLibraryW returned NULL (BE content block?)");
    else
        JLogf("[hook2] -> completed, LoadLibraryW handle=0x%08X", llwRet);

    bool ok = LoadedOurs(pid, ourStamp) || AttachEventExists();
    if (ok) JLog("[hook2] OUR dll confirmed (stamp match or DllMain event)");
    return ok;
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

    for (int i = 0; i < 30 && !AttachEventExists(); i++)
        Sleep(500);
    return AttachEventExists();
}

// نمایش مسیر کامل ماژول(ها) با اسم داده‌شده داخل پروسهٔ هدف —
// برای فهمیدن اینکه d3dref9 پیداشده مال ماست یا پوشهٔ بازی/System32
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

// =====================================================================
// manual map (روش charliewolfe / Stealthy-Kernelmode-Injector420★)
// LoadLibrary اینجا اصلاً استفاده نمی‌شه → نه برخورد اسمی SysWOW64،
// نه چک لودر BE. اجرا: همون هوک WH + صدا زن مستقیم entry.
// =====================================================================
static bool ReadRemoteStr(uintptr_t addr, char* buf, int cap)
{
    int done = 0;
    while (done < cap) {
        char tmp[64];
        DWORD want = (DWORD)((cap - done > 64) ? 64 : (cap - done));
        if (!driver::read_buffer(addr + done, tmp, want))
            return false;
        for (DWORD i = 0; i < want; i++) {
            buf[done + i] = tmp[i];
            if (!tmp[i]) return true;
        }
        done += (int)want;
    }
    buf[cap - 1] = 0;
    return true;
}

static bool ResolveRemoteExport(uint32_t pid, uintptr_t mod, const char* fn,
                                uint16_t ordinal, bool byOrd, uintptr_t* out, int depth);

// api-set contract ها (api-ms-*/ext-ms-*) در لیست مدول‌های ویندوز نیستند؛
// پیاده‌سازی‌شان داخل میزبان‌هاست (kernelbase، ucrtbase، ...) → همون اسم رو اونجا پیدا می‌کنیم
static bool ResolveViaHosts(uint32_t pid, const char* fn, uint16_t ordinal, bool byOrd,
                            uintptr_t* out, int depth)
{
    static const wchar_t* kHosts[] = {
        L"kernelbase.dll", L"kernel32.dll", L"ntdll.dll", L"ucrtbase.dll",
        L"user32.dll", L"shcore.dll", L"ws2_32.dll", L"advapi32.dll", L"ole32.dll"
    };
    for (auto h : kHosts) {
        uintptr_t hb = SysBase(pid, h);
        if (!hb) continue;
        uintptr_t r = 0;
        if (ResolveRemoteExport(pid, hb, fn, ordinal, byOrd, &r, depth)) {
            *out = r;
            return true;
        }
    }
    JLogf("[map] api-set resolve failed via hosts: %s", byOrd ? "(ordinal)" : fn);
    return false;
}

// tier3 — روش دقیق خودِ charliewolfe (420★): resolve در همین injector با
// LoadLibraryA محلی (با DONT_RESOLVE تا DllMain اجرا نشه)، بعد آدرس نهایی =
// ماژولِ هم‌اسمِ در بازی + offset (فایل یکیه → offset ها یکسانن).
// GetProcAddress خودش forwarder و api-set رو هم شفاف حل می‌کنه.
static bool ResolveLocalThenRemote(uint32_t pid, const char* modA, const char* fn,
                                   uint16_t ord, bool byOrd, uintptr_t* out)
{
    HMODULE local = LoadLibraryExA(modA, NULL, DONT_RESOLVE_DLL_REFERENCES);
    if (!local) return false;
    FARPROC p = byOrd ? GetProcAddress(local, MAKEINTRESOURCEA(ord))
                      : (fn ? GetProcAddress(local, fn) : nullptr);
    if (!p) { FreeLibrary(local); return false; }
    uintptr_t offset = (uintptr_t)p - (uintptr_t)local;
    wchar_t wpath[MAX_PATH] = { 0 };
    GetModuleFileNameW(local, wpath, MAX_PATH);
    FreeLibrary(local);
    // system image only: same file + same boot => same base in the game
    wchar_t windir[MAX_PATH] = { 0 };
    GetWindowsDirectoryW(windir, MAX_PATH);
    if (!windir[0] || _wcsnicmp(wpath, windir, wcslen(windir)) != 0) return false;
    // #139: آدرس نهایی باید از base خودِ بازی بیاید — نه base محلی اینجکتور.
    // offset فایل-محور است (فایل یکی → RVA یکی) پس rbase+offset همیشه درست
    // است؛ اما اگر بازی هنوز ماژول را لود نکرده باشد rbase=0 → رد کن تا map
    // قطع شود و fallback سالم LoadLibrary جایگزین شود (هرگز آدرسِ محلی در IAT).
    wchar_t wmod[MAX_PATH] = { 0 };
    MultiByteToWideChar(CP_ACP, 0, modA, -1, wmod, MAX_PATH);
    uintptr_t rbase = driver::module_base(pid, wmod);
    if (!rbase) {
        JLogf("[map] tier3 rejected %s: not loaded in game (no local address in IAT)", modA);
        return false;
    }
    *out = rbase + offset;
    return true;
}

// پارس export از حافظه خودِ بازی (اسم یا ordinal، شامل forwarder مثل KERNEL32.Sleep)
static bool ResolveRemoteExport(uint32_t pid, uintptr_t mod, const char* fn,
                                uint16_t ordinal, bool byOrd, uintptr_t* out, int depth)
{
    if (depth > 4 || !mod) return false;
    IMAGE_DOS_HEADER dos;
    if (!driver::read_buffer(mod, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE)
        return false;
    IMAGE_NT_HEADERS32 nt;
    if (!driver::read_buffer(mod + dos.e_lfanew, &nt, sizeof(nt)) || nt.Signature != IMAGE_NT_SIGNATURE)
        return false;
    const auto& expd = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!expd.VirtualAddress || !expd.Size) return false;
    IMAGE_EXPORT_DIRECTORY exp;
    if (!driver::read_buffer(mod + expd.VirtualAddress, &exp, sizeof(exp)))
        return false;

    DWORD funcIdx = 0;
    if (byOrd) {
        if (ordinal < exp.Base) return false;
        funcIdx = (DWORD)(ordinal - exp.Base);
        if (funcIdx >= exp.NumberOfFunctions) return false;
    } else {
        if (!exp.NumberOfNames || !fn) return false;
        std::vector<DWORD> names(exp.NumberOfNames);
        if (!driver::read_buffer(mod + exp.AddressOfNames, names.data(),
                                 exp.NumberOfNames * sizeof(DWORD)))
            return false;
        int found = -1;
        for (DWORD i = 0; i < exp.NumberOfNames; i++) {
            char nb[128];
            if (!ReadRemoteStr(mod + names[i], nb, sizeof(nb))) return false;
            if (strcmp(nb, fn) == 0) { found = (int)i; break; }
        }
        if (found < 0) return false;
        WORD ordIdx = 0;
        if (!driver::read_buffer(mod + exp.AddressOfNameOrdinals + (uintptr_t)found * 2,
                                 &ordIdx, sizeof(ordIdx)))
            return false;
        funcIdx = ordIdx;
        if (funcIdx >= exp.NumberOfFunctions) return false;
    }

    DWORD rva = 0;
    if (!driver::read_buffer(mod + exp.AddressOfFunctions + (uintptr_t)funcIdx * 4,
                             &rva, sizeof(rva)) || !rva)
        return false;

    // forwarder: رشته "MODULE.func" داخل export dir
    if (rva >= expd.VirtualAddress && rva < expd.VirtualAddress + expd.Size) {
        char fwd[128];
        if (!ReadRemoteStr(mod + rva, fwd, sizeof(fwd))) return false;
        char* dot = strrchr(fwd, '.');
        if (!dot) return false;
        *dot = 0;
        const char* sub = dot + 1;
        wchar_t wmod[MAX_PATH] = { 0 };
        MultiByteToWideChar(CP_ACP, 0, fwd, -1, wmod, MAX_PATH);
        size_t wl = wcslen(wmod);
        if (wl < 4 || _wcsicmp(wmod + wl - 4, L".dll") != 0)
            wcscat_s(wmod, L".dll");
        uintptr_t om = SysBase(pid, wmod);
        bool subByOrd = (sub[0] == '#');
        uint16_t subOrd = 0;
        if (subByOrd) {
            for (const char* p = sub + 1; *p >= '0' && *p <= '9'; p++)
                subOrd = (uint16_t)(subOrd * 10 + (uint16_t)(*p - '0'));
        }
        if (om)
            return ResolveRemoteExport(pid, om, subByOrd ? nullptr : sub, subOrd,
                                       subByOrd, out, depth + 1);
        // forwarder به api-set → از میزبان‌ها resolve کن
        if (_wcsnicmp(wmod, L"api-ms-", 8) == 0 || _wcsnicmp(wmod, L"ext-ms-", 7) == 0)
            return ResolveViaHosts(pid, subByOrd ? nullptr : sub, subOrd,
                                   subByOrd, out, depth + 1);
        JLogf("[map] forwarder module not in target: %s.dll", fwd);
        return false;
    }
    *out = mod + rva;
    return true;
}

static bool ManualMapImage(uint32_t pid, const std::vector<uint8_t>& file,
                           uintptr_t* outBase, uintptr_t* outEntry,
                           std::vector<uintptr_t>* tlsCbs)
{
    if (file.size() < sizeof(IMAGE_DOS_HEADER)) return false;
    const auto* dos = (const IMAGE_DOS_HEADER*)file.data();
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) { JLog("[map] bad DOS signature"); return false; }
    if ((size_t)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS32) > file.size()) {
        JLog("[map] truncated PE"); return false;
    }
    const auto* nt = (const IMAGE_NT_HEADERS32*)(file.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) { JLog("[map] bad NT signature"); return false; }
    if (nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
        JLog("[map] not a32-bit PE"); return false;
    }

    DWORD sz = nt->OptionalHeader.SizeOfImage;
    DWORD hdrSz = nt->OptionalHeader.SizeOfHeaders;
    uintptr_t preferred = nt->OptionalHeader.ImageBase;
    DWORD entryRva = nt->OptionalHeader.AddressOfEntryPoint;
    const auto& tlsd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];
    JLogf("[map] SizeOfImage=%lu entryRVA=0x%lX preferred=0x%llX TLS=%s",
        sz, entryRva, (unsigned long long)preferred,
        tlsd.VirtualAddress ? "PRESENT" : "none");

    uintptr_t remote = 0;
    if (!driver::alloc_memory(pid, sz, &remote) || !remote) {
        JLogf("[map] alloc failed GLE=%lu", GetLastError());
        return false;
    }
    // نکته: هیچ محدودیت2GB نیست — بازی LAA هست و کد32بیتی ما (push imm32،
    // ریلوکیشن HIGHLOW، شل‌کد) روی هر آدرس32بیتی درست کار می‌کنه.
    JLogf("[map] remote image @0x%llX", (unsigned long long)remote);

    std::vector<uint8_t> img(sz, 0);
    size_t hdrCopy = (hdrSz < file.size()) ? hdrSz : file.size();
    if (hdrCopy > sz) hdrCopy = sz;
    memcpy(img.data(), file.data(), hdrCopy);

    const auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        if (!sec->SizeOfRawData) continue;
        if ((size_t)sec->PointerToRawData + sec->SizeOfRawData > file.size() ||
            (size_t)sec->VirtualAddress + sec->SizeOfRawData > sz) {
            JLogf("[map] section %.8s out of bounds", (const char*)sec->Name);
            return false;
        }
        memcpy(img.data() + sec->VirtualAddress,
               file.data() + sec->PointerToRawData, sec->SizeOfRawData);
    }

    // ---- ریلوکیشن (alloc آدرس دلخواه می‌ده → باید delta اعمال بشه) ----
    int64_t delta = (int64_t)remote - (int64_t)preferred;
    if (delta) {
        const auto& rd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
        if (!rd.VirtualAddress || !rd.Size) {
            JLog("[map] delta!=0 but no relocation directory");
            return false;
        }
        DWORD off = 0;
        int fixCount = 0;
        while ((size_t)rd.VirtualAddress + off + 8 <= sz && off + 8 <= rd.Size) {
            DWORD pageRva = *(const DWORD*)(img.data() + rd.VirtualAddress + off);
            DWORD blockSize = *(const DWORD*)(img.data() + rd.VirtualAddress + off + 4);
            if (blockSize < 8) break;
            DWORD cnt = (blockSize - 8) / 2;
            for (DWORD k = 0; k < cnt; k++) {
                WORD e = *(const WORD*)(img.data() + rd.VirtualAddress + off + 8 + k * 2);
                WORD type = e >> 12, ofs = e & 0xFFF;
                if (type == IMAGE_REL_BASED_ABSOLUTE) continue;
                if (type == IMAGE_REL_BASED_HIGHLOW) { // x86
                    if ((size_t)pageRva + ofs + 4 > sz) continue;
                    DWORD* p = (DWORD*)(img.data() + pageRva + ofs);
                    *p = (DWORD)((int64_t)*p + delta);
                    fixCount++;
                } else {
                    JLogf("[map] unsupported reloc type %u", type);
                    return false;
                }
            }
            off += blockSize;
        }
        JLogf("[map] relocs applied: %d fixes, delta=%lld", fixCount, (long long)delta);
    }

    // ---- TLS callbacks: لودر معمولاً قبل از DllMain می‌زنه؛ اینجا خودمون می‌زنیم ----
    // (آدرس‌ها بعد از ریلوکیشن درست شدن؛ در سورس ما thread_local نیست ولی احتیاط)
    if (tlsCbs) {
        tlsCbs->clear();
        const auto& tdir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];
        if (tdir.VirtualAddress &&
            (size_t)tdir.VirtualAddress + sizeof(IMAGE_TLS_DIRECTORY32) <= sz) {
            IMAGE_TLS_DIRECTORY32 tls;
            memcpy(&tls, img.data() + tdir.VirtualAddress, sizeof(tls));
            if (tls.AddressOfCallBacks &&
                tls.AddressOfCallBacks >= remote &&
                tls.AddressOfCallBacks + sizeof(void*) <= remote + sz) {
                size_t arrOff = (size_t)(tls.AddressOfCallBacks - remote);
                for (size_t i = 0; arrOff + (i + 1) * 4 <= sz; i++) {
                    DWORD cb = *(const DWORD*)(img.data() + arrOff + i * 4);
                    if (!cb) break;
                    tlsCbs->push_back(cb);
                }
            }
        }
        JLogf("[map] TLS callbacks: %u", (unsigned)tlsCbs->size());
    }

    // ---- رفع ایمپورت: ماژول‌ها و export ها از حافظه خودِ بازی ----
    const auto& id = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    int modCount = 0, fnCount = 0, tier1 = 0, tier2 = 0, tier3 = 0;
    if (id.VirtualAddress) {
        DWORD ioff = 0;
        for (;;) {
            if ((size_t)id.VirtualAddress + ioff + sizeof(IMAGE_IMPORT_DESCRIPTOR) > sz)
                break;
            IMAGE_IMPORT_DESCRIPTOR desc;
            memcpy(&desc, img.data() + id.VirtualAddress + ioff, sizeof(desc));
            if (!desc.Name || (size_t)desc.Name >= sz) break;

            char modNameA[128] = { 0 };
            for (int k = 0; k < 127 && (size_t)desc.Name + k < sz; k++) {
                modNameA[k] = (char)img[desc.Name + k];
                if (!img[desc.Name + k]) break;
            }
            wchar_t modNameW[MAX_PATH] = { 0 };
            MultiByteToWideChar(CP_ACP, 0, modNameA, -1, modNameW, MAX_PATH);
            uintptr_t modBase = SysBase(pid, modNameW);
            bool apiSet = false;
            if (!modBase) {
                if (_wcsnicmp(modNameW, L"api-ms-", 8) == 0 ||
                    _wcsnicmp(modNameW, L"ext-ms-", 7) == 0) {
                    apiSet = true;
                    JLogf("[map] api-set import: %s (resolving via host DLLs)", modNameA);
                } else {
                    JLogf("[map] import module NOT loaded in target: %s", modNameA);
                    return false;
                }
            }
            modCount++;

            DWORD ilt = desc.OriginalFirstThunk ? desc.OriginalFirstThunk : desc.FirstThunk;
            DWORD iat = desc.FirstThunk;
            for (DWORD t = 0; ; t++) {
                DWORD thunkRva = ilt + t * 4;
                if ((size_t)thunkRva + 4 > sz) break;
                DWORD thunk = *(const DWORD*)(img.data() + thunkRva);
                if (!thunk) break;

                uintptr_t fnAddr = 0;
                const char* fname = nullptr;
                uint16_t ord = 0;
                bool byOrd = false;
                if (thunk & IMAGE_ORDINAL_FLAG32) {
                    byOrd = true;
                    ord = (uint16_t)(thunk & 0xFFFF);
                } else {
                    DWORD nameRva = thunk & 0x7FFFFFFFu;
                    if ((size_t)nameRva + 3 >= sz) break;
                    static char fnameBuf[128];
                    memset(fnameBuf, 0, sizeof(fnameBuf));
                    for (int k = 0; k < 127 && (size_t)nameRva + 2 + k < sz; k++) {
                        fnameBuf[k] = (char)img[nameRva + 2 + k];
                        if (!img[nameRva + 2 + k]) break;
                    }
                    fname = fnameBuf;
                }

                // سه لایه: remote export parse → host های api-set → روش charliewolfe (محلی)
                bool ok = false;
                if (modBase)
                    ok = ResolveRemoteExport(pid, modBase, fname, ord, byOrd, &fnAddr, 0);
                if (ok) tier1++;
                if (!ok) {
                    ok = ResolveViaHosts(pid, fname, ord, byOrd, &fnAddr, 0);
                    if (ok) tier2++;
                }
                if (!ok) {
                    ok = ResolveLocalThenRemote(pid, modNameA, fname, ord, byOrd, &fnAddr);
                    if (ok) tier3++;
                }
                if (!ok) {
                    if (byOrd) JLogf("[map] cannot resolve %s#%u (all3 tiers)", modNameA, ord);
                    else      JLogf("[map] cannot resolve %s!%s (all3 tiers)", modNameA, fname);
                    return false;
                }
                DWORD iatRva = iat + t * 4;
                if ((size_t)iatRva + 4 > sz) break;
                *(DWORD*)(img.data() + iatRva) = (DWORD)fnAddr;
                fnCount++;
            }
            ioff += sizeof(IMAGE_IMPORT_DESCRIPTOR);
        }
    }
    JLogf("[map] imports resolved: %d modules / %d functions (remote=%d api-set=%d local-charliewolfe=%d)",
        modCount, fnCount, tier1, tier2, tier3);

    // ---- نوشتن کل تصویر (write_buffer خودش صفحه‌به‌صفحه می‌کنه) ----
    if (!driver::write_buffer(remote, img.data(), sz)) {
        JLogf("[map] write image failed GLE=%lu", GetLastError());
        return false;
    }
    uint16_t magic = 0;
    if (!driver::read_buffer(remote, &magic, sizeof(magic)) || magic != IMAGE_DOS_SIGNATURE) {
        JLog("[map] read-back verification failed");
        return false;
    }
    JLogf("[map] wrote %lu bytes - read-back OK", sz);

    *outBase = remote;
    *outEntry = remote + entryRva;
    return true;
}

// اجرا: SetWindowsHookEx روی ترد بازی + شل‌کدی که TLS callbacks و بعد
// مستقیم entry را صدا می‌زند (روش Hijack::CallViaSetWindowsHookEx در charliewolfe)
static bool HookCallEntry(uint32_t pid, uintptr_t base, uintptr_t entry,
                          const std::vector<uintptr_t>& tlsCbs, uint32_t* outStatus)
{
    if (base > 0xFFFFFFFFull || entry > 0xFFFFFFFFull) {
        JLog("[map] entry/base above4GB on x86?");
        return false;
    }
    g_hook_pid = pid; g_hook_tid = 0; g_hook_visible_only = true;
    EnumWindows(EnumWndForTid, 0);
    if (!g_hook_tid) { g_hook_visible_only = false; EnumWindows(EnumWndForTid, 0); }
    if (!g_hook_tid) { JLog("[map] game window/thread not found for hook"); return false; }
    JLogf("[map] hook thread id=%u", g_hook_tid);

    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    uintptr_t cnh = u32 ? (uintptr_t)GetProcAddress(u32, "CallNextHookEx") : 0;
    if (!cnh || cnh > 0xFFFFFFFFull) { JLog("[map] CallNextHookEx resolve failed"); return false; }

    uintptr_t scA = 0;
    if (!driver::alloc_memory(pid, 128, &scA) || !scA || scA > 0xFFFFFFFFull) {
        JLogf("[map] shellcode alloc GLE=%lu", GetLastError());
        return false;
    }
    JLogf("[map] entry shellcode @0x%llX", (unsigned long long)scA);

    // ---- شل‌کد داینامیک: cmp/jne → [TLS callbacks...] → entry → status → زنجیره ----
    // st: 0=never ran / 1=entered / 2=entry returned
    std::vector<uint8_t> sc;
    auto put8 = [&](uint8_t v) { sc.push_back(v); };
    auto put32 = [&](uint32_t v) {
        sc.push_back((uint8_t)(v & 0xFF));
        sc.push_back((uint8_t)((v >> 8) & 0xFF));
        sc.push_back((uint8_t)((v >> 16) & 0xFF));
        sc.push_back((uint8_t)((v >> 24) & 0xFF));
    };
    // push0; push1; push base; mov eax,fn; call eax  (stdcall12 bytes)
    auto pushArgsCall = [&](uint32_t fn) {
        put8(0x6A); put8(0x00);
        put8(0x6A); put8(0x01);
        put8(0x68); put32((uint32_t)base);
        put8(0xB8); put32(fn);
        put8(0xFF); put8(0xD0);
    };

    size_t cmpPos = sc.size();
    put8(0x83); put8(0x3D); put32(0); put8(0x00);        // cmp [st],0  (abs patched)
    size_t jnePos = sc.size();
    put8(0x75); put8(0x00);                              // jne chain   (rel patched)
    size_t mov1Pos = sc.size();
    put8(0xC7); put8(0x05); put32(0); put32(1);          // mov [st],1  (abs patched)

    for (uintptr_t cb : tlsCbs)                          // TLS callbacks (اگه بود)
        pushArgsCall((uint32_t)cb);
    pushArgsCall((uint32_t)entry);                       // entry(base, ATTACH, NULL)

    size_t mov2Pos = sc.size();
    put8(0xC7); put8(0x05); put32(0); put32(2);          // mov [st],2  (abs patched)

    size_t chainPos = sc.size();                         // ← مقصد jne
    for (int i = 0; i < 3; i++) {                        // push [esp+0xC] ×3
        put8(0xFF); put8(0x74); put8(0x24); put8(0x0C);
    }
    put8(0x6A); put8(0x00);                              // push0
    size_t callPos = sc.size();
    put8(0xE8); put32(0);                                // call CNH (rel patched)
    put8(0xC2); put8(0x0C); put8(0x00);                  // ret12

    size_t stPos = sc.size();
    put32(0);                                            // st = 0

    // ---- پچ‌ها ----
    uint32_t stAbs = (uint32_t)(scA + stPos);
    *(uint32_t*)&sc[cmpPos + 2] = stAbs;
    *(uint32_t*)&sc[mov1Pos + 2] = stAbs;
    *(uint32_t*)&sc[mov2Pos + 2] = stAbs;
    int jneRel = (int)chainPos - (int)(jnePos + 2);
    if (jneRel < 0 || jneRel > 127) {
        JLog("[map] shellcode: jne out of range (too many TLS callbacks?)");
        return false;
    }
    sc[jnePos + 1] = (uint8_t)jneRel;
    *(int32_t*)&sc[callPos + 1] =
        (int32_t)((int64_t)cnh - (int64_t)(scA + callPos + 5));

    if (sc.size() > 128) {
        JLogf("[map] shellcode too big: %u bytes", (unsigned)sc.size());
        return false;
    }
    JLogf("[map] entry shellcode: %u bytes, %u TLS callback(s) + entry",
        (unsigned)sc.size(), (unsigned)tlsCbs.size());
    if (!driver::write_buffer(scA, sc.data(), (DWORD)sc.size())) {
        JLogf("[map] sc write GLE=%lu", GetLastError());
        return false;
    }

    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    HHOOK hh = SetWindowsHookExW(WH_GETMESSAGE, (HOOKPROC)(uintptr_t)scA,
                                 ntdll, g_hook_tid);
    if (!hh) {
        JLogf("[map] SetWindowsHookEx GLE=%lu", GetLastError());
        return false;
    }
    JLog("[map] hook installed - pumping + polling status...");
    uint32_t st = 0;
    for (int i = 0; i < 200 && st != 2; i++) { // حداکثر ~10 ثانیه
        PostThreadMessageW(g_hook_tid, WM_NULL, 0, 0);
        Sleep(50);
        driver::read_buffer(scA + stPos, &st, sizeof(st));
    }
    UnhookWindowsHookEx(hh);

    // استیلث (روش charliewolfe): صفر کردن شل‌کد بعد از اجرا تا امضا نمونه
    {
        std::vector<uint8_t> zeros(sc.size(), 0);
        if (driver::write_buffer(scA, zeros.data(), (DWORD)zeros.size()))
            JLog("[map] shellcode zeroed after use");
    }
    if (outStatus) *outStatus = st;
    JLogf("[map] entry-call status=%u (2=DllMain returned) event=%s",
        st, AttachEventExists() ? "YES" : "no");
    return (st == 2) || AttachEventExists();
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

    // process matching uses the BASENAME only (launcher passes full paths)
    {
        static wchar_t procBase[MAX_PATH];
        wcsncpy_s(procBase, procName, _TRUNCATE);
        wchar_t* sl = wcsrchr(procBase, L'\\');
        if (!sl) sl = wcsrchr(procBase, L'/');
        procName = sl ? sl + 1 : procBase;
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

    // TimeDateStamp فایل خودمون — برای تشخیص واقعی از نسخهٔ سیستمی SysWOW64
    uint32_t ourStamp = 0;
    {
        FILE* df = _wfopen(full, L"rb");
        if (df) {
            unsigned char hb[4096] = { 0 };
            size_t rd = fread(hb, 1, sizeof(hb), df);
            fclose(df);
            if (rd >= 0x40) {
                IMAGE_DOS_HEADER* d = (IMAGE_DOS_HEADER*)hb;
                if (d->e_magic == IMAGE_DOS_SIGNATURE && d->e_lfanew > 0 &&
                    (size_t)d->e_lfanew + 12 <= rd)
                    memcpy(&ourStamp, hb + d->e_lfanew + 8, 4);
            }
        }
        JLogf("[info] our d3dref9 TimeDateStamp=0x%08X", ourStamp);
    }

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

    // #136: قبلاً تزریق شده؟ → دوباره اجرا نکن. تزریقِ دوباره در شل‌کد، کپیِ زنده را
    // FreeLibrary می‌کرد ولی هوك‌ها می‌ماندند = use-after-unload (کرش EIP=...8C5C).
    if (LoadedOurs(pid, ourStamp) || HooksEventExists()) {
        JLog("[info] already injected - OUR d3dref9.dll is live (stamp/hooks signal) - skip");
        JLog("[7/7] DONE - menu key INSERT (ready in ~3 seconds)");
        printf("\n>>> SUCCESS - menu key: INSERT (already injected)\n");
        return 0;
    }
    ResetInjectEvents(); // ایونت‌های دستیِ نشستِ قبلی نباید تزریقِ تازه را «موفق» نشان دهند

    // d3dref9 سیستمی (SysWOW64) از قبل توی پروسه هست — مشکلی نیست:
    // شل‌کد اول FreeLibrary می‌زنه بعد DLL خودِ ما رو لود می‌کنه
    uintptr_t pre = driver::module_base(pid, L"d3dref9.dll");
    if (pre) {
        uint32_t preStamp = 0;
        ReadImageStamp(pre, &preStamp);
        JLogf("[info] pre-existing d3dref9.dll @0x%llX stamp=0x%08X (system copy)",
            (unsigned long long)pre, preStamp);
        JLog("[info] shellcode will FreeLibrary it first, then LoadLibrary ours");
    }

    // ===== مسیر اول (روش charliewolfe420★): manual map + صدا زن مستقیم entry =====
    // LoadLibrary اینجا اصلاً استفاده نمی‌شه → نه برخورد اسمی SysWOW64، نه چک لودر BE
    // ---- تایمینگ اینجکت (بر اساس مطالعهٔ RunBE / HadockKali / charliewolfe / SWH-Injector) ----
    // نتیجهٔ مشترک همهٔ اونا: منتظر «پنجرهٔ بازی» بمون (حلقهٔ پیام باید بچرخه تا هوک
    // fire بشه) و ریس با BE نکن — مشکل فایل محتوا-محوره (BEDaisy) نه تایمینگ.
    // این پروب تایمینگ واقعی zula رو لاگ می‌کنه تا بعداً دقیق‌تر تصمیم بگیریم:
    {
        DWORD t0 = GetTickCount();
        int lastMask = -1;
        for (int i = 0; i < 40; i++) { // حداکثر20 ثانیه برای پنجره
            g_hook_pid = pid; g_hook_tid = 0; g_hook_visible_only = true;
            EnumWindows(EnumWndForTid, 0);
            bool win = g_hook_tid != 0;
            bool be = driver::module_base(pid, L"BEClient.dll") != 0 ||
                      driver::module_base(pid, L"BattleEye_Client.dll") != 0;
            bool d3 = driver::module_base(pid, L"d3d9.dll") != 0;
            int mask = (win ? 4 : 0) | (be ? 2 : 0) | (d3 ? 1 : 0);
            if (mask != lastMask) {
                JLogf("[time] t=%2lus  window=%s  BEClient=%s  d3d9=%s",
                    (unsigned long)((GetTickCount() - t0) / 1000),
                    win ? "Y" : "N", be ? "Y" : "N", d3 ? "Y" : "N");
                lastMask = mask;
            }
            if (win) break;
            Sleep(500);
        }
        if (g_hook_tid)
            JLogf("[time] window ready (thread %u) -> injection point (standard: inject after game window)", g_hook_tid);
        else
            JLog("[time] no window after20s - hook will fire later when window appears");
    }

    // #139: سلامت lookup هسته‌ای — اگر IOCTL ماژول کار نکند همین‌جا شکستِ شفاف
    // به‌جای آبشار گیج‌کننده (صبر30s → قطع map → قطع fallback).
    if (!driver::module_base(pid, L"kernel32.dll")) {
        JLogf("[FAIL] module_base(kernel32.dll) GLE=%lu (old driver? rebuild drv.sys + kdmapper)",
              GetLastError());
        return 1;
    }
    // #139: صبر برای لود شدن ماژول‌های volatile در خودِ بازی. SysBase حالا remote
    // است؛ بدون این صبر، map هنگام نبودِ ماژول قطع می‌شود. حداکثر30 ثانیه —
    // بعد از آن fallback سالم LoadLibrary (بدون هیچ آدرسِ محلی در IAT).
    {
        DWORD tm0 = GetTickCount();
        bool d9 = false, dx = false, db = false;
        for (int i = 0; i < 60; i++) {
            d9 = driver::module_base(pid, L"d3d9.dll") != 0;
            dx = driver::module_base(pid, L"d3dx9_43.dll") != 0;
            db = driver::module_base(pid, L"dbghelp.dll") != 0;
            if (d9 && dx && db) break;
            if (i == 0)
                JLogf("[time] waiting for game modules: d3d9=%s d3dx9_43=%s dbghelp=%s ...",
                      d9 ? "Y" : "N", dx ? "Y" : "N", db ? "Y" : "N");
            Sleep(500);
        }
        JLogf("[time] game modules after %lus: d3d9=%s d3dx9_43=%s dbghelp=%s -> map",
              (unsigned long)((GetTickCount() - tm0) / 1000),
              d9 ? "Y" : "N", dx ? "Y" : "N", db ? "Y" : "N");
    }
    bool injected = false;
    {
        std::vector<uint8_t> dllFile;
        {
            FILE* f = _wfopen(full, L"rb");
            if (f) {
                fseek(f, 0, SEEK_END);
                long n = ftell(f);
                fseek(f, 0, SEEK_SET);
                if (n > 0) {
                    dllFile.resize((size_t)n);
                    if (fread(dllFile.data(), 1, (size_t)n, f) != (size_t)n)
                        dllFile.clear();
                }
                fclose(f);
            }
        }
        if (dllFile.empty()) {
            JLog("[map] cannot read d3dref9.dll file");
        } else {
            uintptr_t mmBase = 0, mmEntry = 0;
            std::vector<uintptr_t> tlsCbs;
            if (ManualMapImage(pid, dllFile, &mmBase, &mmEntry, &tlsCbs)) {
                JLogf("[4/7] manual map OK: image=0x%llX entry=0x%llX",
                    (unsigned long long)mmBase, (unsigned long long)mmEntry);
                uint32_t mst = 0;
                if (HookCallEntry(pid, mmBase, mmEntry, tlsCbs, &mst)) {
                    injected = true;
                    JLogf("[5/7] entry executed: status=%u%s", mst,
                        AttachEventExists() ? " + DllMain event OK" : "");
                } else {
                    JLog("[5/7] entry call failed (see [map] lines)");
                }
            } else {
                JLog("[3/7] manual map failed (see [map] lines) - falling back to LoadLibrary chain");
            }
        }
    }

    if (!injected) {
    // ---- target kernel32 + LoadLibraryW -----------------------------------
    uintptr_t tK32 = SysBase(pid, L"kernel32.dll");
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
    FARPROC localGMH = GetProcAddress(localK32, "GetModuleHandleW");
    FARPROC localFL = GetProcAddress(localK32, "FreeLibrary");
    if (!localK32 || !localLLW || !localGMH || !localFL) {
        JLog("[FAIL] GetProcAddress(LoadLibraryW/GetModuleHandleW/FreeLibrary) failed locally");
        return 1;
    }
    uintptr_t targetLLW = tK32 + ((uintptr_t)localLLW - (uintptr_t)localK32);
    uintptr_t targetGMH = tK32 + ((uintptr_t)localGMH - (uintptr_t)localK32);
    uintptr_t targetFL = tK32 + ((uintptr_t)localFL - (uintptr_t)localK32);
    JLogf("[3/7] kernel32@target=0x%llX  LoadLibraryW=0x%llX  GetModuleHandleW=0x%llX  FreeLibrary=0x%llX",
        (unsigned long long)tK32, (unsigned long long)targetLLW,
        (unsigned long long)targetGMH, (unsigned long long)targetFL);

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
        if (!SetHookExec(pid, targetLLW, targetGMH, targetFL, remote, ourStamp)) {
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

    } // end if(!injected) - زنجیرهٔ قدیمی LoadLibrary

    // ---- verify: واقعاً DLL خودِ ما اجرا شده؟ ----------------------------
    bool ours = false;
    if (injected) {
        // manual map → مدول در لیست modules نیست (مخفی)؛ سیگنال DllMain کافیه
        ours = AttachEventExists();
        JLogf("[6/7] VERIFY %s: manual-mapped entry %s",
            ours ? "OK" : "FAIL",
            ours ? "(DllMain event present)" : "(no event - entry was never called)");
    } else {
    for (int i = 0; i < 20 && !ours; i++) {
        ours = LoadedOurs(pid, ourStamp) || AttachEventExists();
        if (!ours) Sleep(500);
    }
    if (ours) {
        if (LoadedOurs(pid, ourStamp))
            JLog("[6/7] VERIFY OK: OUR d3dref9.dll loaded (TimeDateStamp match)");
        else
            JLog("[6/7] VERIFY OK: OUR d3dref9.dll loaded (DllMain event present)");
    } else {
        uintptr_t vb = driver::module_base(pid, L"d3dref9.dll");
        if (!vb) {
            JLog("[6/7] VERIFY FAIL: d3dref9.dll not in target module list");
            JLog("       (BE content-block? or LoadLibraryW returned NULL)");
        } else {
            uint32_t vs = 0;
            ReadImageStamp(vb, &vs);
            JLogf("[6/7] VERIFY FAIL: loaded d3dref9 @0x%llX stamp=0x%08X != ours 0x%08X",
                (unsigned long long)vb, vs, ourStamp);
            JLog("       (SYSTEM copy still there - FreeLibrary did not unload it)");
        }
        return 1;
    }
    } // end else (fallback LoadLibrary chain)
    if (!ours) return 1;
    LogModulePaths(pid, L"d3dref9.dll"); // مسیر کامل: مال ماست یا جای دیگه؟
    // تشخیص: بازی از کدوم موتور گرافیکی استفاده می‌کنه؟ (GU منتظر d3d9 است)
    JLog("[diag] module scan disabled (walk-free kernel) - engine signal = DllMain event");

    JLog("[7/7] DONE - menu key INSERT (ready in ~3 seconds)");
    printf("\n>>> SUCCESS - menu key: INSERT\n");
    // #124: به‌محض آمدن هر دو سیگنال برمی‌گردیم (قبلاً همیشه13 ثانیه صبر می‌کرد)
    JLogf("[info] waiting for in-game init signals (max 13s), then merging game log...");
    {
        // سیگنال‌های زندهٔ DLL (بدون فایل — اگه بازی نوشتن فایل رو بلوک کنه هم کار می‌کنه)
        const char* names[2] = { "Local\\che_dll_attach", "Local\\che_dll_hooks" };
        const char* labels[2] = { "DllMain-attach", "hooks-OK" };
        bool found[2] = { false, false };
        DWORD t0 = GetTickCount();
        for (int i = 0; i < 26; i++) { // سقف13 ثانیه فقط برای حالت خراب — معمولاً زودتر تمام می‌شود
            for (int s = 0; s < 2; s++) {
                if (found[s]) continue;
                HANDLE ev = OpenEventA(EVENT_MODIFY_STATE, FALSE, names[s]);
                if (ev) {
                    found[s] = true;
                    CloseHandle(ev);
                    JLogf("[probe] %s signal: FOUND after %.1fs", labels[s], (GetTickCount() - t0) / 1000.0);
                }
            }
            if (found[0] && found[1]) break; // #124: خروج زودهنگام — هر دو آمدند دیگر نمان
            Sleep(500);
        }
        if (!found[0]) JLogf("[probe] DllMain-attach signal: NOT FOUND (DllMain never ran?)");
        if (!found[1]) JLogf("[probe] hooks-OK signal: NOT FOUND (GU stuck before hooks)");
    }
    MergeGameLogs();
    JLogf("[info] DONE - full log (injector + game): %s", g_logPath);
    return 0;
}
