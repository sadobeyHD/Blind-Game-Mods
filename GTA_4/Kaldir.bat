@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  SadoMOD GTA 4 (Complete Edition) - Kaldirma
echo ========================================================
echo.
set "GAME_DIR="
if exist "%~dp0GTAIV.exe" set "GAME_DIR=%~dp0"

for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto IV\GTAIV\GTAIV.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto IV\GTAIV"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Grand Theft Auto IV\GTAIV\GTAIV.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Grand Theft Auto IV\GTAIV"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Grand Theft Auto IV\GTAIV\GTAIV.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Grand Theft Auto IV\GTAIV"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Grand Theft Auto IV\GTAIV\GTAIV.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Grand Theft Auto IV\GTAIV"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Grand Theft Auto IV\GTAIV.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Grand Theft Auto IV"
    if not defined GAME_DIR if exist "%%D:\Games\Grand Theft Auto IV\GTAIV\GTAIV.exe" set "GAME_DIR=%%D:\Games\Grand Theft Auto IV\GTAIV"
    if not defined GAME_DIR if exist "%%D:\Games\Grand Theft Auto IV\GTAIV.exe" set "GAME_DIR=%%D:\Games\Grand Theft Auto IV"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Grand Theft Auto IV\GTAIV\GTAIV.exe" set "GAME_DIR=%%D:\Oyunlar\Grand Theft Auto IV\GTAIV"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Grand Theft Auto IV\GTAIV.exe" set "GAME_DIR=%%D:\Oyunlar\Grand Theft Auto IV"
)

if not defined GAME_DIR (
    for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'SadoMOD GTA 4 - Kaldirma - GTAIV.exe klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"
)

if not defined GAME_DIR (
    echo [IPTAL] Klasor secilmedi.
    pause
    exit /b 1
)
set "GAME_DIR=%GAME_DIR:"=%"
if "%GAME_DIR:~-1%"=="\" set "GAME_DIR=%GAME_DIR:~0,-1%"

if exist "%GAME_DIR%\SadoMOD_GTA4.asi" del /F /Q "%GAME_DIR%\SadoMOD_GTA4.asi"
if exist "%GAME_DIR%\dinput8.dll" del /F /Q "%GAME_DIR%\dinput8.dll"

echo [TAMAM] SadoMOD GTA 4 dosyalari oyun klasorunden kaldirildi.
pause
