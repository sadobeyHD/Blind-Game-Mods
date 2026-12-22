@echo off
setlocal EnableExtensions

set "LOCAL_MODS=%LOCALAPPDATA%\vodka\mods"
set "LEGACY_MODS=%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods"

tasklist /FI "IMAGENAME eq vodka.exe" 2>nul | find /I "vodka.exe" >nul
if not errorlevel 1 (
    echo [UYARI] vodka.exe su anda calisiyor! Lutfen once oyunu kapatin.
    pause
    exit /b 1
)

call :remove_from "%LOCAL_MODS%"
call :remove_from "%LEGACY_MODS%"

echo [OK] SadoMOD GTA 6 kaldirildi.
pause
exit /b 0

:remove_from
set "DEST=%~1"
if not exist "%DEST%" exit /b 0
if exist "%DEST%\SadoMOD_GTA6.asi" del /F /Q "%DEST%\SadoMOD_GTA6.asi"
if exist "%DEST%\SadoMOD_GTA6.ini" del /F /Q "%DEST%\SadoMOD_GTA6.ini"
dir /b "%DEST%\*.asi" >nul 2>&1
if errorlevel 1 (
    if exist "%DEST%\ViceHook.dll" del /F /Q "%DEST%\ViceHook.dll"
)
exit /b 0