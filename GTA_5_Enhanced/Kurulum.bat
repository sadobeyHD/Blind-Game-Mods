@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  SadoMOD GTA 5 (Enhanced ^& Legacy) - Kurulum
echo ========================================================
echo.
set "GAME_DIR="
if exist "%~dp0GTA5_Enhanced.exe" set "GAME_DIR=%~dp0"
if not defined GAME_DIR if exist "%~dp0GTA5.exe" set "GAME_DIR=%~dp0"

for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\GTAVEnhanced\GTAVEnhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\GTAVEnhanced\GTAVEnhanced"
    if not defined GAME_DIR if exist "%%D:\GTAVEnhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\GTAVEnhanced"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\GTAVEnhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\GTAVEnhanced"
    if not defined GAME_DIR if exist "%%D:\Epic Games\GTAVEnhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\Epic Games\GTAVEnhanced"
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto V Enhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto V Enhanced"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Grand Theft Auto V Enhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Grand Theft Auto V Enhanced"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Grand Theft Auto V Enhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Grand Theft Auto V Enhanced"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Grand Theft Auto V Enhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Grand Theft Auto V Enhanced"
    if not defined GAME_DIR if exist "%%D:\Games\GTAVEnhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\Games\GTAVEnhanced"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\GTAVEnhanced\GTA5_Enhanced.exe" set "GAME_DIR=%%D:\Oyunlar\GTAVEnhanced"
)

for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto V"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Grand Theft Auto V"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Grand Theft Auto V"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Grand Theft Auto V"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\GTAV\GTA5.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\GTAV"
    if not defined GAME_DIR if exist "%%D:\Epic Games\GTAV\GTA5.exe" set "GAME_DIR=%%D:\Epic Games\GTAV"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Grand Theft Auto V"
    if not defined GAME_DIR if exist "%%D:\Games\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\Games\Grand Theft Auto V"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\Oyunlar\Grand Theft Auto V"
    if not defined GAME_DIR if exist "%%D:\Grand Theft Auto V\GTA5.exe" set "GAME_DIR=%%D:\Grand Theft Auto V"
)

if not defined GAME_DIR goto :ASK_FOLDER
if "%GAME_DIR:~-1%"=="\" set "GAME_DIR=%GAME_DIR:~0,-1%"
echo [BULUNDU] Oyun klasoru: "%GAME_DIR%"
echo.
goto :FOUND_GAME

:ASK_FOLDER
echo [BILGI] Oyun klasoru otomatik bulunamadi.
echo Lutfen acilan pencereden GTA 5'in kurulu oldugu klasoru secin...
echo.
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'SadoMOD GTA 5 - Kurulum - Oyun klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"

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

if not exist "%GAME_DIR%\GTA5_Enhanced.exe" if not exist "%GAME_DIR%\GTA5.exe" (
    echo [HATA] Secilen klasorde "GTA5_Enhanced.exe" veya "GTA5.exe" bulunamadi:
    echo        "%GAME_DIR%"
    echo Lutfen dogru oyun klasorunu sectiginizden emin olun.
    echo.
    pause
    exit /b 1
)

:FOUND_GAME
copy /Y "%~dp0Mod_Dosyalari\SadoMOD_GTA5.asi" "%GAME_DIR%\SadoMOD_GTA5.asi" >nul
copy /Y "%~dp0Mod_Dosyalari\ScriptHookV.dll" "%GAME_DIR%\ScriptHookV.dll" >nul
copy /Y "%~dp0Mod_Dosyalari\dinput8.dll" "%GAME_DIR%\dinput8.dll" >nul
copy /Y "%~dp0Mod_Dosyalari\xinput1_4.dll" "%GAME_DIR%\xinput1_4.dll" >nul
copy /Y "%~dp0Mod_Dosyalari\args.txt" "%GAME_DIR%\args.txt" >nul
if errorlevel 1 (
    echo [HATA] Dosyalar kopyalanamadi. Oyunun kapali oldugundan emin olun.
    pause
    exit /b 1
)

echo [TAMAM] SadoMOD GTA 5 basariyla kuruldu!
echo.
echo ONEMLI NOT (BattlEye / Hikaye Modu):
echo - Sadece TEK KISILIK (Story Mode) modda kullanin.
echo - Oyun acilirken BattlEye hatasi alirsaniz Rockstar Games Launcher ^> Ayarlar
echo   icinden BattlEye secenegini kapatin (veya baslatma seceneklerine -nobattleye ekleyin).
echo.
pause
