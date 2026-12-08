@echo off
setlocal

set CL_PATH=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx86\x86\cl.exe
set LINK_PATH=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx86\x86\link.exe

set INCLUDES=/I. /IImGui /I"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include" /I"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\atlmfc\include" /I"C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\ucrt" /I"C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\shared" /I"C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\um" /I"C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)\Include"

set CFLAGS=/O2 /D_CRT_SECURE_NO_WARNINGS /D NDEBUG /D _CONSOLE /std:c++17 /W3 /EHsc /c /Fobuild\

set LIBS=d3d9.lib d3dx9.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib version.lib atls.lib

if not exist build mkdir build

echo Compiling...
"%CL_PATH%" %CFLAGS% %INCLUDES% main.cpp ImGui\imgui.cpp ImGui\imgui_draw.cpp ImGui\imgui_impl_dx9.cpp ImGui\imgui_impl_win32.cpp ImGui\imgui_tables.cpp ImGui\imgui_widgets.cpp
if errorlevel 1 goto error
"%CL_PATH%" %CFLAGS% %INCLUDES% driver.cpp
if errorlevel 1 goto error

echo Linking...
taskkill /F /IM zulaext.exe >nul 2>&1
"%LINK_PATH%" /OUT:zulaext.exe /SUBSYSTEM:CONSOLE /LIBPATH:"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib\x86" /LIBPATH:"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\atlmfc\lib\x86" /LIBPATH:"C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\um\x86" /LIBPATH:"C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\ucrt\x86" /LIBPATH:"C:\Program Files (x86)\Microsoft DirectX SDK (June 2010)\Lib\x86" build\main.obj build\driver.obj build\imgui.obj build\imgui_draw.obj build\imgui_impl_dx9.obj build\imgui_impl_win32.obj build\imgui_tables.obj build\imgui_widgets.obj %LIBS%

if errorlevel 1 goto error

echo Build complete: zulaext.exe
goto end

:error
echo BUILD FAILED
:end
endlocal