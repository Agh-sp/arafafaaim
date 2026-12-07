// ============================================================================
// launcher.cpp - Fast Step one-click launcher (GUI)
//
//   [Inject into: ....] [ ... ]   <- the GAME process  (F:\Zula\Game\zula.exe)
//   [Start via:   ....] [ ... ]   <- the game LAUNCHER (F:\Zula\zula_launcher.exe)
//   [DLL .............] [ ... ]   <- defaults to d3dref9.dll NEXT TO this exe
//   [x] auto-start the game when driver is ready
//   [                 INJECT                 ]
//
// INJECT:
//   1. runs kminject.exe "<game>" "<dll>" in its own console window
//   2. polls internal\kminject.log for "driver: loaded"
//   3. when the driver is ready: starts the LAUNCHER (which spawns the game)
//   4. kminject waits for the GAME process, does the30s hold + injection
//
// Build: internal\build_internal.bat (step 5/5), output = internal\launcher.exe
// ============================================================================
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define ID_GAME     100
#define ID_GBROWSE  101
#define ID_DLL      102
#define ID_DBROWSE  103
#define ID_AUTO     104
#define ID_INJECT   105
#define ID_STATUS   106
#define ID_RUN      107
#define ID_RBROWSE  108
#define ID_INJECTNOW 109
#define TIMER_ID    1
#define LOG_NEEDLE  "driver: loaded"

static wchar_t gDir[MAX_PATH];    // dir of this exe (= internal\)
static wchar_t gGame[MAX_PATH];   // inject into this process (zula.exe)
static wchar_t gRun[MAX_PATH];    // start this to bring the game up (launcher)
static wchar_t gDll[MAX_PATH];
static wchar_t gKmin[MAX_PATH];   // internal\kminject.exe
static wchar_t gLog[MAX_PATH];    // internal\kminject.log
static DWORDLONG g_off = 0;       // log size when INJECT was pressed
static int   g_tick = 0;
static HANDLE g_kh = NULL;        // kminject process handle
static HANDLE g_injNow = NULL;    // INJECT NOW event (Local\FastStepInjectNow)
static HWND  hGame, hRun, hDll, hChk, hStatus;

// ------------------------------------------------------------------ helpers
static HWND Mk(HWND p, const wchar_t* cls, const wchar_t* txt,
               DWORD style, int x, int y, int w, int h, int id)
{
    HWND hwnd = CreateWindowExW(0, cls, txt,
        WS_CHILD | WS_VISIBLE | style, x, y, w, h,
        p, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(hwnd, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return hwnd;
}

static void SetStatus(const wchar_t* s)
{
    SetWindowTextW(hStatus, s);
}

static bool FileExistsW2(const wchar_t* p)
{
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static void IniPath(wchar_t* out)
{
    swprintf_s(out, MAX_PATH, L"%s\\launcher.ini", gDir);
}
static void IniRead(const wchar_t* key, wchar_t* out, DWORD cch, const wchar_t* def)
{
    wchar_t ini[MAX_PATH];
    IniPath(ini);
    GetPrivateProfileStringW(L"faststep", key, def, out, cch, ini);
}
static void IniWrite(const wchar_t* key, const wchar_t* val)
{
    wchar_t ini[MAX_PATH];
    IniPath(ini);
    WritePrivateProfileStringW(L"faststep", key, val, ini);
}

static bool ProcRunning(const wchar_t* exeBase)
{
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (s == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    bool found = false;
    if (Process32FirstW(s, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeBase) == 0) { found = true; break; }
        } while (Process32NextW(s, &pe));
    }
    CloseHandle(s);
    return found;
}

static void Basename(const wchar_t* path, wchar_t* out, size_t cch)
{
    wcsncpy_s(out, cch, path, _TRUNCATE);
    wchar_t* sl = wcsrchr(out, L'\\');
    if (sl) memmove(out, sl + 1, (wcslen(sl + 1) + 1) * sizeof(wchar_t));
}

static bool ContainsI(const wchar_t* hay, const wchar_t* needle)
{
    size_t nl = wcslen(needle);
    for (const wchar_t* p = hay; *p; p++) {
        if (_wcsnicmp(p, needle, nl) == 0) return true;
    }
    return false;
}

// read log content appended after `off`; returns true if needle found
static bool LogHasNew(const wchar_t* path, DWORDLONG off, const char* needle,
                      DWORDLONG* newOff)
{
    FILE* f = _wfopen(path, L"rb");
    if (!f) return false;
    _fseeki64(f, 0, SEEK_END);
    __int64 sz = _ftelli64(f);
    if (sz < 0) { fclose(f); return false; }
    *newOff = (DWORDLONG)sz;
    __int64 n = sz - (__int64)off;
    if (n <= 0) { fclose(f); return false; }
    if (n > 262144) { off = (DWORDLONG)sz - 262144; n = 262144; }
    _fseeki64(f, (__int64)off, SEEK_SET);
    char buf[262145];
    size_t rd = fread(buf, 1, (size_t)n, f);
    buf[rd] = 0;
    fclose(f);
    return strstr(buf, needle) != NULL;
}

static DWORDLONG LogSize(const wchar_t* path)
{
    FILE* f = _wfopen(path, L"rb");
    if (!f) return 0;
    _fseeki64(f, 0, SEEK_END);
    __int64 sz = _ftelli64(f);
    fclose(f);
    if (sz < 0) return 0;
    return (DWORDLONG)sz;
}

static void StartGameNow()
{
    wchar_t base[MAX_PATH];
    Basename(gGame, base, MAX_PATH);
    if (ProcRunning(base)) {
        SetStatus(L"driver ready - game already running, watch kminject window");
        return;
    }
    // prefer the configured launcher (zula_launcher.exe spawns zula.exe);
    // fall back to starting the game exe directly when the field is empty
    const wchar_t* target = gRun[0] ? gRun : gGame;
    wchar_t dir[MAX_PATH];
    wcsncpy_s(dir, target, _TRUNCATE);
    wchar_t* sl = wcsrchr(dir, L'\\');
    LPCWSTR cwd = NULL;
    if (sl) { *sl = 0; cwd = dir; }
    ShellExecuteW(NULL, L"open", target, NULL, cwd, SW_SHOWNORMAL);
    if (gRun[0])
        SetStatus(L"DRIVER READY - launcher started! watch kminject for [wait] lines");
    else
        SetStatus(L"DRIVER READY - game started! watch kminject for [wait] lines");
}

// ------------------------------------------------------------------ browse
static bool Browse(HWND owner, wchar_t* out, DWORD cch,
                   const wchar_t* filter, const wchar_t* title)
{
    wchar_t tmp[MAX_PATH];
    wcsncpy_s(tmp, out, _TRUNCATE);
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = tmp;
    ofn.nMaxFile = cch;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return false;
    wcsncpy_s(out, cch, tmp, _TRUNCATE);
    return true;
}

// ------------------------------------------------------------------ inject
static void DoInject(HWND hwnd)
{
    GetWindowTextW(hGame, gGame, MAX_PATH);
    GetWindowTextW(hRun,  gRun,  MAX_PATH);
    GetWindowTextW(hDll,  gDll,  MAX_PATH);

    if (!FileExistsW2(gGame))   { MessageBoxW(hwnd, L"Game exe not found:\n(set the path with the ... button)",
                                              L"Fast Step", MB_ICONERROR); return; }
    if (gRun[0] && !FileExistsW2(gRun)) {
        MessageBoxW(hwnd, L"Start-via path not found:\n(check the 'Start via' field, or clear it to start the game directly)",
                    L"Fast Step", MB_ICONERROR); return;
    }
    if (!FileExistsW2(gDll))    { MessageBoxW(hwnd, L"DLL not found:\n(build first: internal\\build_internal.bat)",
                                              L"Fast Step", MB_ICONERROR); return; }
    if (!FileExistsW2(gKmin))   { MessageBoxW(hwnd, L"kminject.exe not found next to the launcher\n(build first: internal\\build_internal.bat)",
                                              L"Fast Step", MB_ICONERROR); return; }

    // guard: the DLL must load into the GAME (zula.exe), never its launcher
    {
        wchar_t gbase[MAX_PATH];
        Basename(gGame, gbase, MAX_PATH);
        if (ContainsI(gbase, L"launcher")) {
            MessageBoxW(hwnd,
                L"'Inject into' must be the GAME, not the launcher.\n\n"
                L"Pick for example:\n"
                L"  Inject into:  F:\\Zula\\Game\\zula.exe\n"
                L"  Start via:    F:\\Zula\\zula_launcher.exe\n\n"
                L"The cheat DLL must load into zula.exe.",
                L"Fast Step - wrong exe", MB_ICONWARNING | MB_OK);
            return;
        }
    }

    IniWrite(L"game", gGame);
    IniWrite(L"run",  gRun);
    IniWrite(L"dll",  gDll);
    IniWrite(L"autostart",
             (SendMessageW(hChk, BM_GETCHECK, 0, 0) == BST_CHECKED) ? L"1" : L"0");

    // snapshot the log so we only watch for NEW lines
    g_off = LogSize(gLog);
    g_tick = 0;
    if (g_kh) { CloseHandle(g_kh); g_kh = NULL; }

    wchar_t cmd[MAX_PATH * 2 + 64];
    swprintf_s(cmd, L"\"%s\" \"%s\" \"%s\"", gKmin, gGame, gDll);

    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
                        NULL, gDir, &si, &pi)) {
        SetStatus(L"FAILED to start kminject (CreateProcess error)");
        return;
    }
    CloseHandle(pi.hThread);
    g_kh = pi.hProcess;

    SetStatus(L"kminject started - mapping driver... watch its console window");
    SetTimer(hwnd, TIMER_ID, 1000, NULL);
}

// درایور رو همین الان لود کن (بازی بسته باشه) — kminject --driver-only
static void PreloadDriver(void)
{
    if (!FileExistsW2(gKmin)) {
        SetStatus(L"kminject.exe not found - build first (internal\\build_internal.bat)");
        return;
    }
    wchar_t cmd[MAX_PATH + 40];
    swprintf_s(cmd, L"\"%s\" --driver-only", gKmin);
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW,
                        NULL, gDir, &si, &pi)) {
        SetStatus(L"driver: preload FAILED to start (CreateProcess)");
        return;
    }
    CloseHandle(pi.hThread);
    SetStatus(L"driver: mapping now (keep the GAME closed)...");
    DWORD t0 = GetTickCount();
    DWORD code = 1;
    bool done = false;
    for (;;) {
        if (WaitForSingleObject(pi.hProcess, 50) == WAIT_OBJECT_0) {
            GetExitCodeProcess(pi.hProcess, &code);
            done = true;
            break;
        }
        if (GetTickCount() - t0 > 30000) break;
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    CloseHandle(pi.hProcess);
    if (!done)
        SetStatus(L"driver: still mapping in background - wait a moment before INJECT");
    else if (code == 0)
        SetStatus(L"driver: READY (mapped at startup) - start the game, then INJECT");
    else
        SetStatus(L"driver: map FAILED (game/BE probably open) - close it, then press INJECT");
}

// ------------------------------------------------------------------ window
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_GBROWSE:
            if (Browse(hwnd, gGame, MAX_PATH,
                       L"Game executable (*.exe)\0*.exe\0All files (*.*)\0*.*\0",
                       L"Select the GAME exe (inject into this)")) {
                SetWindowTextW(hGame, gGame);
            }
            return 0;
        case ID_RBROWSE:
            if (Browse(hwnd, gRun, MAX_PATH,
                       L"Game launcher (*.exe)\0*.exe\0All files (*.*)\0*.*\0",
                       L"Select the game launcher (starts the game)")) {
                SetWindowTextW(hRun, gRun);
            }
            return 0;
        case ID_DBROWSE:
            if (Browse(hwnd, gDll, MAX_PATH,
                       L"DLL (*.dll)\0*.dll\0All files (*.*)\0*.*\0",
                       L"Select the cheat DLL")) {
                SetWindowTextW(hDll, gDll);
            }
            return 0;
        case ID_INJECT:
            DoInject(hwnd);
            return 0;
        case ID_INJECTNOW:
            if (g_injNow) SetEvent(g_injNow);
            SetStatus(L"INJECT NOW signaled - kminject skips the hold at its next check "
                      L"(press INJECT first if it is not running)");
            return 0;
        }
        break;

    case WM_TIMER: {
        if (wp != TIMER_ID) break;
        g_tick++;

        // did kminject die without the driver becoming ready?
        if (g_kh) {
            DWORD code = 0;
            if (GetExitCodeProcess(g_kh, &code) && code != STILL_ACTIVE) {
                KillTimer(hwnd, TIMER_ID);
                CloseHandle(g_kh);
                g_kh = NULL;
                SetStatus(L"kminject EXITED - read its console window for the reason");
                break;
            }
        }

        // driver ready?
        DWORDLONG off = g_off;
        if (LogHasNew(gLog, g_off, LOG_NEEDLE, &off)) {
            g_off = off;
            KillTimer(hwnd, TIMER_ID);
            if (SendMessageW(hChk, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                StartGameNow();
            } else {
                SetStatus(L"DRIVER READY - start the game now (watch kminject)");
            }
            break;
        }
        g_off = off;

        if (g_tick % 5 == 0) {
            wchar_t s[128];
            swprintf_s(s, L"waiting for driver... (t=%ds) - accept the UAC prompt if shown", g_tick);
            SetStatus(s);
        }
        if (g_tick >= 180) {
            KillTimer(hwnd, TIMER_ID);
            SetStatus(L"TIMEOUT waiting for driver - read the kminject console");
        }
        return 0;
    }

    case WM_DESTROY:
        GetWindowTextW(hGame, gGame, MAX_PATH);
        GetWindowTextW(hRun,  gRun,  MAX_PATH);
        GetWindowTextW(hDll,  gDll,  MAX_PATH);
        IniWrite(L"game", gGame);
        IniWrite(L"run",  gRun);
        IniWrite(L"dll",  gDll);
        if (g_kh) { CloseHandle(g_kh); g_kh = NULL; }
        if (g_injNow) { CloseHandle(g_injNow); g_injNow = NULL; }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ------------------------------------------------------------------ entry
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
    // run elevated: kminject + kdmapper + the driver device all want admin
    // (TokenElevation via OpenProcessToken - no IsUserAnAdmin header risks)
    bool elevated = false;
    {
        HANDLE tok = NULL;
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) {
            TOKEN_ELEVATION te;
            DWORD sz = 0;
            if (GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &sz))
                elevated = te.TokenIsElevated != 0;
            CloseHandle(tok);
        }
    }
    if (!elevated) {
        wchar_t me[MAX_PATH];
        GetModuleFileNameW(NULL, me, MAX_PATH);
        SHELLEXECUTEINFOW sei;
        ZeroMemory(&sei, sizeof(sei));
        sei.cbSize = sizeof(sei);
        sei.lpVerb = L"runas";
        sei.lpFile = me;
        sei.nShow = SW_SHOWNORMAL;
        if (ShellExecuteExW(&sei)) return 0;   // relaunched elevated
        return 1;                              // UAC declined
    }

    // paths: everything next to this exe (internal\)
    GetModuleFileNameW(NULL, gDir, MAX_PATH);
    wchar_t* slash = wcsrchr(gDir, L'\\');
    if (slash) *slash = 0;
    swprintf_s(gKmin, MAX_PATH, L"%s\\kminject.exe", gDir);
    swprintf_s(gLog,  MAX_PATH, L"%s\\kminject.log",  gDir);

    wchar_t defDll[MAX_PATH];
    swprintf_s(defDll, MAX_PATH, L"%s\\d3dref9.dll", gDir);
    IniRead(L"game", gGame, MAX_PATH, L"F:\\Zula\\Game\\zula.exe");
    IniRead(L"run",  gRun,  MAX_PATH, L"F:\\Zula\\zula_launcher.exe");
    IniRead(L"dll",  gDll,  MAX_PATH, defDll);
    wchar_t autoBuf[8] = L"1";
    IniRead(L"autostart", autoBuf, 8, L"1");

    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"FastStepLauncher";
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"FastStepLauncher", L"Fast Step Launcher",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 545, 345,
        NULL, NULL, hInst, NULL);

    Mk(hwnd, L"STATIC", L"Inject into:", SS_LEFT, 12, 18, 74, 18, 0);
    hGame = Mk(hwnd, L"EDIT", gGame,
               WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 90, 14, 368, 22, ID_GAME);
    Mk(hwnd, L"BUTTON", L"...", BS_PUSHBUTTON | WS_TABSTOP, 464, 13, 48, 24, ID_GBROWSE);

    Mk(hwnd, L"STATIC", L"Start via:", SS_LEFT, 12, 52, 74, 18, 0);
    hRun = Mk(hwnd, L"EDIT", gRun,
              WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 90, 48, 368, 22, ID_RUN);
    Mk(hwnd, L"BUTTON", L"...", BS_PUSHBUTTON | WS_TABSTOP, 464, 47, 48, 24, ID_RBROWSE);

    Mk(hwnd, L"STATIC", L"DLL:", SS_LEFT, 12, 86, 74, 18, 0);
    hDll = Mk(hwnd, L"EDIT", gDll,
              WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 90, 82, 368, 22, ID_DLL);
    Mk(hwnd, L"BUTTON", L"...", BS_PUSHBUTTON | WS_TABSTOP, 464, 81, 48, 24, ID_DBROWSE);

    hChk = Mk(hwnd, L"BUTTON", L"auto-start the game when driver is ready",
              BS_AUTOCHECKBOX | WS_TABSTOP, 12, 118, 380, 20, ID_AUTO);
    SendMessageW(hChk, BM_SETCHECK,
                 (wcscmp(autoBuf, L"1") == 0) ? BST_CHECKED : BST_UNCHECKED, 0);

    Mk(hwnd, L"BUTTON", L"I N J E C T", BS_DEFPUSHBUTTON | WS_TABSTOP,
       12, 150, 245, 44, ID_INJECT);
    Mk(hwnd, L"BUTTON", L"INJECT NOW", BS_PUSHBUTTON | WS_TABSTOP,
       267, 150, 245, 44, ID_INJECTNOW);

    hStatus = Mk(hwnd, L"STATIC",
                 L"Ready. Inject into = the GAME (zula.exe), Start via = its launcher.\r\n"
                 L"INJECT = auto (>=1 min + game mature). INJECT NOW = inject immediately.",
                 SS_LEFT, 12, 204, 500, 60, ID_STATUS);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // INJECT NOW event lives for the whole launcher lifetime (kminject attaches to it)
    g_injNow = CreateEventW(NULL, FALSE, FALSE, L"Local\\FastStepInjectNow");
    // driver loads RIGHT NOW (game must be closed) so INJECT is instant later
    PreloadDriver();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
