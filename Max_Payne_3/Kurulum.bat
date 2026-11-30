@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  SadoMOD Max Payne 3 - Kurulum
echo ========================================================
echo.
set "GAME_DIR="
if exist "%~dp0MaxPayne3.exe" set "GAME_DIR=%~dp0"
for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Games\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Games\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Oyunlar\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Epic Games\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Epic Games\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Max Payne 3\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Max Payne 3\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Max Payne 3\Max Payne 3"
)
for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Games\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Games\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Oyunlar\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Epic Games\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Epic Games\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Max Payne 3"
    if not defined GAME_DIR if exist "%%D:\Max Payne 3\MaxPayne3.exe" set "GAME_DIR=%%D:\Max Payne 3"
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
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'SadoMOD Max Payne 3 - Kurulum - Oyun klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"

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

if not exist "%GAME_DIR%\MaxPayne3.exe" (
    echo [HATA] Secilen klasorde "MaxPayne3.exe" bulunamadi:
    echo        "%GAME_DIR%"
    echo Lutfen dogru oyun klasorunu sectiginizden emin olun.
    echo.
    pause
    exit /b 1
)

:FOUND_GAME
copy /Y "%~dp0Mod_Dosyalari\dinput8.dll" "%GAME_DIR%\dinput8.dll" >nul
copy /Y "%~dp0Mod_Dosyalari\ScriptHook.dll" "%GAME_DIR%\ScriptHook.dll" >nul
copy /Y "%~dp0Mod_Dosyalari\SadoMOD_MP3.asi" "%GAME_DIR%\SadoMOD_MP3.asi" >nul
echo [TAMAM] SadoMOD Max Payne 3 kuruldu!
pause