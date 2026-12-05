# پرامپت عیب‌یابی برای هوش مصنوعی روی سیستم خودت

> مشکل: بعد از `Game found.` صفحه‌ی سیاه بسته می‌شه، منو نمیاد و کنار exe هم لاگ ساخته نمی‌شه.
>
> روش کار: متن داخل کادر زیر رو کامل کپی کن و به AI روی PC خودت بده (Copilot Agent توی Visual Studio، Cursor، یا هر AI با دسترسی به فایل و ترمینال ویندوز).
> پرامپت عمداً انگلیسی نوشته شده چون AIهای برنامه‌نویسی با اصطلاحات فنی انگلیسی دقیق‌تر کار می‌کنن.

---

## 📋 متن رو از اینجا کپی کن:

```text
You are a coding agent running ON THIS Windows PC (you have access to my files and terminal).
Debug and fix this Visual Studio C++ project: zulaext (an external DirectX9/ImGui overlay for the game Zula).

SYMPTOM:
- I launch the game Zula first (windowed/borderless), then run Release\zulaext.exe as Administrator.
- Console prints "Game found." then "Please wait.", then the black console window closes completely.
- No overlay/menu ever appears on the game, and NO zulaext.log file is created next to the exe.
- It does NOT hang/wait — the process just disappears within a few seconds.

IMPORTANT FIRST CHECKS (do not guess-fix before these):
1. Pull/get the LATEST code first (branch main, after PR #3 and the crash-logging update).
   The latest code writes "=== zulaext started ===" as the FIRST line of zulaext.log next to the exe
   (path built with GetModuleFileNameA, not the current working directory) and installs an
   UnhandledExceptionLogger via SetUnhandledExceptionFilter in main().
   - If that startup line is NOT in the log, I am running an OLD binary. Prove it: clean-rebuild
     and check the exe timestamp/size changed, and that the binary contains the new log strings.
   - Build ONLY Release|Win32 (never x64, never Debug — Debug has a hardcoded wrong SDK path).
   - If you get MSB8020 (v143 toolset missing under VS2026), retarget Platform Toolset to the
     installed toolset or install the v143 component. Do not change game offsets or cheat logic.
2. Clean rebuild:
     msbuild zulaext.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=Win32 /m
   (find MSBuild via vswhere if needed). Report the exact exe path, timestamp and size.
3. Reproduce properly:
   - Delete any old zulaext.log next to the exe BEFORE the run.
   - Launch Zula, set it to Windowed/Borderless (NOT fullscreen exclusive), click the game window.
   - Open CMD, cd into the Release folder (so cwd = exe folder), run: zulaext.exe
   - Wait 10 seconds, then run: echo %ERRORLEVEL%
   - Check: (a) contents of zulaext.log next to the exe, (b) is zulaext.exe still alive in Task Manager,
     (c) Windows Security / Defender Protection History — did antivirus kill/quarantine it?
     (d) Event Viewer > Windows Logs > Application > look for "Application Error" entries for
     zulaext.exe in the last minutes: record faulting module name and exception code
     (e.g. 0xC0000005 access violation) and faulting offset.
   - If still no log and no exception event, run it under the Visual Studio debugger (F5,
     Release|Win32, break on first-chance exceptions) or WinDbg/cdb and capture the first exception.
4. Trace the exact death point. Flow after "Game found." is:
     GameProcessHandler() -> InitializeOverlayWindow() -> DirectXInit() -> MainLoop() -> RenderFrame() -> DrawMenu() -> LoopESP()
   The latest code already LogLine()s each stage (RegisterClassExA result, CreateWindowExA MyWnd,
   DirectXInit GameWnd, Direct3DCreate9Ex HRESULT, CreateDeviceEx HRESULT for HARDWARE and the
   SOFTWARE fallback, "entering MainLoop"). The LAST line in zulaext.log tells you where it died.
   Known suspects to verify with evidence (not just fix blindly):
   - Old binary still being run (see step 1) — most common cause of "no log at all".
   - Antivirus/Defender terminating the process (reads another process memory, topmost overlay).
   - RegisterClassExA/CreateWindowExA failing (already fixed: hInstance = GetModuleHandleA(NULL)).
   - Direct3DCreate9Ex / CreateDeviceEx failing (fullscreen exclusive game, wrong BackBuffer size,
     GPU/driver) — check the logged HRESULT values (e.g. 0x8876086C D3DERR_INVALIDCALL).
   - Access violation before any logging, e.g. in EnumWindowsCallback, MainLoop resize handling,
     or the first LoopESP()/DrawMenu() frame. Note: RenderFrame only draws when the game window
     is the FOREGROUND window, so also confirm the game was clicked/focused during the test.
5. Fix minimally and rebuild Release|Win32. Constraints:
   - Do NOT change the game offsets (acknex.dll + 0x243F8C matrix, + 0x265E6C entity list,
     + 0x260 model, + 0x10 model name, + 0x3DC position) or the ESP/aimbot logic.
   - Keep the LogLine/LogFatalExit/UnhandledExceptionLogger logging (exe-folder path) in place.
   - Do not claim success unless you actually reproduced the crash before the fix AND after the
     fix the overlay menu visibly appears on the game window (click game, Insert toggles the menu).

REPORT BACK (exact values, no guessing):
- Exe path + timestamp + size of the binary you tested
- Full contents of zulaext.log from the failing run
- %ERRORLEVEL% after the run, and whether the process was still alive in Task Manager
- Defender/Protection History result and Event Viewer faulting module + exception code + offset (if any)
- Root cause, files changed, and the final rebuild result (MSBuild output errors/warnings if any)
- If you cannot reproduce it, say so explicitly and give me the exact steps/commands I should run
  manually and what output to send back.

Start now: step 1 (verify latest code + clean rebuild), then step 3 (reproduce from CMD).
```

---

## بعدش چی بفرستی اینجا؟

هرچی AI روی سیستم‌ت گفت — مخصوصاً اینا — رو بیار همینجا:

1. متن کامل `zulaext.log` کنار exe
2. ارور Event Viewer (اسم ماژول و کد اکسپشن) اگه بود
3. خروجی بیلد (ارورها با کد خطا)

با اون سه‌تا دقیق معلوم می‌شه مشکل کجاست و من اصلاحش می‌کنم.
