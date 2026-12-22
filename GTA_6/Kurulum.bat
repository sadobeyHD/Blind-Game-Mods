@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "LOCAL_VODKA=%LOCALAPPDATA%\vodka"
set "LEGACY_VODKA=%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release"
set "SRC_DIR="
set "INSTALLED=0"

tasklist /FI "IMAGENAME eq vodka.exe" 2>nul | find /I "vodka.exe" >nul
if not errorlevel 1 (
    echo [UYARI] vodka.exe su anda calisiyor! Lutfen once oyunu kapatin.
    pause
    exit /b 1
)

if exist "dist\SadoMOD_GTA6.asi" set "SRC_DIR=dist"
if not defined SRC_DIR if exist "Mod_Dosyalari\SadoMOD_GTA6.asi" set "SRC_DIR=Mod_Dosyalari"
if not defined SRC_DIR (
    echo [HATA] SadoMOD_GTA6.asi bulunamadi - dist veya Mod_Dosyalari klasorunde yok.
    pause
    exit /b 1
)

if exist "%LOCAL_VODKA%\vodka.exe" (
    call :install_to "%LOCAL_VODKA%\mods"
    if errorlevel 1 exit /b 1
)

if exist "%LEGACY_VODKA%\vodka.exe" (
    call :install_to "%LEGACY_VODKA%\mods"
    if errorlevel 1 exit /b 1
)

if "%INSTALLED%"=="0" (
    call :install_to "%LOCAL_VODKA%\mods"
    if errorlevel 1 exit /b 1
)

echo.
echo (Turkce yama winmm.dll ve DLSS Frame Generation korunmustur.)
pause
exit /b 0

:install_to
set "DEST=%~1"
if not exist "%DEST%" mkdir "%DEST%"
copy /Y "%SRC_DIR%\ViceHook.dll" "%DEST%\ViceHook.dll" >nul
if errorlevel 1 (
    echo [HATA] ViceHook.dll kopyalanamadi: %DEST%
    pause
    exit /b 1
)
copy /Y "%SRC_DIR%\SadoMOD_GTA6.asi" "%DEST%\SadoMOD_GTA6.asi" >nul
if errorlevel 1 (
    echo [HATA] SadoMOD_GTA6.asi kopyalanamadi: %DEST%
    pause
    exit /b 1
)
set "INSTALLED=1"
echo [OK] SadoMOD GTA 6 kuruldu: %DEST%
exit /b 0