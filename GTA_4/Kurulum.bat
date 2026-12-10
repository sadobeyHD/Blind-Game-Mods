@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  SadoMOD GTA 4 (Complete Edition) - Kurulum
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

if not defined GAME_DIR goto :ASK_FOLDER
if "%GAME_DIR:~-1%"=="\" set "GAME_DIR=%GAME_DIR:~0,-1%"
echo [BULUNDU] Oyun klasoru: "%GAME_DIR%"
echo.
goto :FOUND_GAME

:ASK_FOLDER
echo [BILGI] Oyun klasoru otomatik bulunamadi.
echo Lutfen acilan pencereden GTAIV.exe dosyasinin bulundugu klasoru secin...
echo.
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'SadoMOD GTA 4 - Kurulum - GTAIV.exe klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"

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

if not exist "%GAME_DIR%\GTAIV.exe" (
    echo [HATA] Secilen klasorde "GTAIV.exe" bulunamadi:
    echo        "%GAME_DIR%"
    echo Lutfen GTAIV.exe dosyasinin bulundugu alt klasoru sectiginizden emin olun.
    echo.
    pause
    exit /b 1
)

:FOUND_GAME
copy /Y "%~dp0Mod_Dosyalari\SadoMOD_GTA4.asi" "%GAME_DIR%\SadoMOD_GTA4.asi" >nul
copy /Y "%~dp0Mod_Dosyalari\dinput8.dll" "%GAME_DIR%\dinput8.dll" >nul
if errorlevel 1 (
    echo [HATA] Dosyalar kopyalanamadi. Oyunun kapali oldugundan emin olun.
    pause
    exit /b 1
)

echo [TAMAM] SadoMOD GTA 4 basariyla kuruldu!
echo.
echo KULLANIM:
echo - F5 : Buyuk SadoMOD Menusunu Ac / Kapat
echo - F2 : Crosshair Seklini Hizli Degistir
echo - F6 : Ucma Modunu (Noclip) Hizli Ac / Kapat
echo - Sadece TEK KISILIK (Single Player / Hikaye) modda kullanin.
echo.
pause
