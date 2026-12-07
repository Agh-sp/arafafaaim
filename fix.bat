@echo off
setlocal
cd /d "%~dp0"

net session >nul 2>&1
if errorlevel 1 (
    echo [FAIL] Run as Administrator: right-click fix.bat -^> Run as administrator
    pause
    exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\fix_bsod.ps1" %*
echo.
pause
