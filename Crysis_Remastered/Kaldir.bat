@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  SadoMOD Crysis Remastered - Kaldirma
echo ========================================================
echo.
set "GAME_DIR="
if exist "%~dp0Bin64\CrysisRemastered.exe" set "GAME_DIR=%~dp0"
for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Games\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Games\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Oyunlar\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Epic Games\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Epic Games\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Crysis Remastered"
    if not defined GAME_DIR if exist "%%D:\Crysis Remastered\Bin64\CrysisRemastered.exe" set "GAME_DIR=%%D:\Crysis Remastered"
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
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'SadoMOD Crysis Remastered - Kaldirma - Oyun klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"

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
if not exist "%GAME_DIR%\Bin64\CrysisRemastered.exe" (
    if exist "%GAME_DIR%\CrysisRemastered.exe" (
        for %%I in ("%GAME_DIR%\..") do set "GAME_DIR=%%~fI"
    )
)
if not exist "%GAME_DIR%\Bin64\CrysisRemastered.exe" (
    echo [HATA] Secilen klasorde "Bin64\CrysisRemastered.exe" bulunamadi:
    echo        "%GAME_DIR%"
    echo Lutfen dogru oyun klasorunu sectiginizden emin olun.
    echo.
    pause
    exit /b 1
)

:FOUND_GAME
del /F /Q "%GAME_DIR%\Bin64\version.dll" 2>nul
for %%f in (diff_easy.cfg diff_normal.cfg diff_hard.cfg diff_bauer.cfg) do (
    if exist "%GAME_DIR%\Game\Config\%%f.bak" copy /Y "%GAME_DIR%\Game\Config\%%f.bak" "%GAME_DIR%\Game\Config\%%f" >nul
)
echo [TAMAM] SadoMOD Crysis Remastered kaldirildi.
pause