@echo off
setlocal EnableExtensions

set "VODKA_MODS=%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods"

tasklist /FI "IMAGENAME eq vodka.exe" 2>nul | find /I "vodka.exe" >nul
if not errorlevel 1 (
    echo [UYARI] vodka.exe su anda calisiyor! Lutfen once oyunu kapatin.
    pause
    exit /b 1
)

if exist "%VODKA_MODS%\SadoMOD_GTA6.asi" del /F /Q "%VODKA_MODS%\SadoMOD_GTA6.asi"
if exist "%VODKA_MODS%\SadoMOD_GTA6.ini" del /F /Q "%VODKA_MODS%\SadoMOD_GTA6.ini"

dir /b "%VODKA_MODS%\*.asi" >nul 2>&1
if errorlevel 1 (
    if exist "%VODKA_MODS%\ViceHook.dll" del /F /Q "%VODKA_MODS%\ViceHook.dll"
)

echo [OK] SadoMOD GTA 6 kaldirildi.
pause
exit /b 0
