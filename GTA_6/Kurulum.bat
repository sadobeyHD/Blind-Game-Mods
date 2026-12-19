@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "VODKA_MODS=%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods"

tasklist /FI "IMAGENAME eq vodka.exe" 2>nul | find /I "vodka.exe" >nul
if not errorlevel 1 (
    echo [UYARI] vodka.exe su anda calisiyor! Lutfen once oyunu kapatin.
    pause
    exit /b 1
)

if not exist "dist\SadoMOD_GTA6.asi" (
    echo [HATA] dist\SadoMOD_GTA6.asi bulunamadi. Once build.bat calistirin.
    pause
    exit /b 1
)

if not exist "%VODKA_MODS%" mkdir "%VODKA_MODS%"

copy /Y "dist\ViceHook.dll" "%VODKA_MODS%\ViceHook.dll" >nul
if errorlevel 1 (
    echo [HATA] ViceHook.dll kopyalanamadi.
    pause
    exit /b 1
)

copy /Y "dist\SadoMOD_GTA6.asi" "%VODKA_MODS%\SadoMOD_GTA6.asi" >nul
if errorlevel 1 (
    echo [HATA] SadoMOD_GTA6.asi kopyalanamadi.
    pause
    exit /b 1
)

echo [OK] SadoMOD GTA 6 basariyla kuruldu:
echo      %VODKA_MODS%
echo      (Turkce yama winmm.dll ve DLSS Frame Generation korunmustur.)
pause
exit /b 0
