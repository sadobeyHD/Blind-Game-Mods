@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  SadoMOD Sniper Elite V2 Remastered - Kurulum
echo ========================================================
echo.
set "GAME_DIR="
if exist "%~dp0bin" set "GAME_DIR=%~dp0"
for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Steam\steamapps\common\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Games\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Games\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Oyunlar\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Epic Games\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Epic Games\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Program Files\Epic Games\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Sniper Elite V2 Remastered"
    if not defined GAME_DIR if exist "%%D:\Sniper Elite V2 Remastered\bin" set "GAME_DIR=%%D:\Sniper Elite V2 Remastered"
)

if not defined GAME_DIR goto :ASK_FOLDER
if "%GAME_DIR:~-1%"=="\" set "GAME_DIR=%GAME_DIR:~0,-1%"
echo [BULUNDU] Oyun klasoru: "%GAME_DIR%"
echo.
goto :FOUND_GAME

:ASK_FOLDER
echo [BILGI] Oyun klasoru otomatik bulunamadi.
echo Lutfen acilan pencereden oyunun kurulu oldugu klasoru secin...
echo.
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'SadoMOD Sniper Elite V2 Remastered - Kurulum - Oyun klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"

if not defined GAME_DIR (
    set /p "GAME_DIR=Oyun klasor yolunu yapistirin (veya klasoru buraya surukleyip Enter'a basin): "
)
if not defined GAME_DIR (
    echo [IPTAL] Klasor secilmedi.
    pause
    exit /b 1
)
set "GAME_DIR=%GAME_DIR:"=%"
if "%GAME_DIR:~-1%"=="\" set "GAME_DIR=%GAME_DIR:~0,-1%"

if not exist "%GAME_DIR%\bin" (
    echo [HATA] Secilen klasorde "bin" bulunamadi:
    echo        "%GAME_DIR%"
    echo Lutfen dogru oyun klasorunu sectiginizden emin olun.
    echo.
    pause
    exit /b 1
)

:FOUND_GAME
copy /Y "%~dp0Mod_Dosyalari\dinput8.dll" "%GAME_DIR%\bin\dinput8.dll" >nul
if %errorlevel%==0 (
    echo [BASARILI] SadoMOD Sniper Elite V2 Remastered kuruldu!
    echo Sadece Tek Kisilik ^(Single Player^) modda kullanin.
) else (
    echo [HATA] Kopyalama basarisiz! Oyunun kapali oldugundan emin olun.
)
pause