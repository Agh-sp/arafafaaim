@echo off
setlocal
rem ============================================================
rem  بیلد پروژهٔ internal (پوشه internal/) → d3dref9.dll + injector.exe + kminject.exe
rem  خروجی در همین پوشهٔ internal ساخته می‌شود. (external دست نمی‌خوره)
rem  پیش‌نیاز: همون محیطی که build.bat کار می‌کنه (VS18 + WDK/SDK
rem  + DirectX SDK June 2010 که build.bat هم ازش استفاده می‌کنه).
rem ============================================================

set CL_PATH=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx86\x86\cl.exe
set LINK_PATH=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx86\x86\link.exe

set MSVC_INC=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include
set MSVC_LIB=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib\x86
set KIT_INC=C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0
set KIT_LIB=C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0
set DXSDK=C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)

if not exist "%DXSDK%\Include\d3dx9.h" (
    echo [!] DirectX SDK June 2010 NOT FOUND: "%DXSDK%"
    echo     d3dx9.h is required. Install DXSDK_Jun10.exe or ask for the NuGet alternative.
    goto error
)

set INCLUDES=/I. /I"%MSVC_INC%" /I"%KIT_INC%\ucrt" /I"%KIT_INC%\shared" /I"%KIT_INC%\um" /I"%DXSDK%\Include"
set LIBPATHS=/LIBPATH:"%MSVC_LIB%" /LIBPATH:"%KIT_LIB%\um\x86" /LIBPATH:"%KIT_LIB%\ucrt\x86" /LIBPATH:"%DXSDK%\Lib\x86"
set CFLAGS=/O2 /D_CRT_SECURE_NO_WARNINGS /D NDEBUG /D WIN32 /D _WINDOWS /D _USRDLL /D _CONSOLE /D_USE_MATH_DEFINES /std:c++17 /W3 /EHsc /c /Fobuild\
set LIBS=d3d9.lib d3dx9.lib winmm.lib kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib ole32.lib oleaut32.lib uuid.lib comdlg32.lib version.lib dbghelp.lib

cd /d "%~dp0Che2323at"
if not exist build mkdir build

echo [1/5] Compiling d3dref9.dll ...
"%CL_PATH%" %CFLAGS% %INCLUDES% main.cpp Fonts.cpp xor1h.cpp imgui\imgui.cpp imgui\imgui_draw.cpp imgui\imgui_impl_dx9.cpp imgui\imgui_impl_win32.cpp imgui\imgui_widgets.cpp detours-src\detours.cpp detours-src\disasm.cpp detours-src\disolx86.cpp detours-src\modules.cpp detours-src\image.cpp detours-src\creatwth.cpp
if errorlevel 1 goto error

echo [2/5] Linking d3dref9.dll ...
"%LINK_PATH%" /DLL /OUT:..\d3dref9.dll %LIBPATHS% build\main.obj build\Fonts.obj build\xor1h.obj build\imgui.obj build\imgui_draw.obj build\imgui_impl_dx9.obj build\imgui_impl_win32.obj build\imgui_widgets.obj build\detours.obj build\disasm.obj build\disolx86.obj build\modules.obj build\image.obj build\creatwth.obj %LIBS%
if errorlevel 1 goto error

echo [3/5] Building injector.exe ...
"%CL_PATH%" /O2 /D_CRT_SECURE_NO_WARNINGS /std:c++17 /W3 /EHsc %INCLUDES% /Fobuild\ /Fe:..\injector.exe ..\injector.cpp /link /SUBSYSTEM:CONSOLE %LIBPATHS% kernel32.lib
if errorlevel 1 goto error

echo [4/5] Building kminject.exe ...
"%CL_PATH%" /O2 /D_CRT_SECURE_NO_WARNINGS /std:c++17 /W3 /EHsc %INCLUDES% /I..\.. /Fobuild\ /Fe:..\kminject.exe ..\kminject.cpp ..\..\driver.cpp /link /SUBSYSTEM:CONSOLE %LIBPATHS% kernel32.lib user32.lib shell32.lib
if errorlevel 1 goto error

echo [5/5] Building launcher.exe ...
"%CL_PATH%" /O2 /D_CRT_SECURE_NO_WARNINGS /std:c++17 /W3 /EHsc %INCLUDES% /Fobuild\ /Fe:..\launcher.exe ..\launcher.cpp /link /SUBSYSTEM:WINDOWS %LIBPATHS% kernel32.lib user32.lib gdi32.lib comdlg32.lib shell32.lib advapi32.lib
if errorlevel 1 goto error

echo.
echo Build complete - outputs in internal\:
echo   internal\d3dref9.dll   internal\injector.exe   internal\kminject.exe   internal\launcher.exe
goto end

:error
echo BUILD FAILED
exit /b 1

:end
endlocal
