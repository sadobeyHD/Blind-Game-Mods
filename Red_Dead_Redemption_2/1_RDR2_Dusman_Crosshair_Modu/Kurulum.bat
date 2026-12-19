@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  RDR2 - 3D Kirmizi Dusman Isaretci Modu Kurulumu
echo ========================================================
echo.
set "GAME_DIR="
if exist "%~dp0RDR2.exe" set "GAME_DIR=%~dp0"
for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Games\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Games\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Oyunlar\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Epic Games\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Epic Games\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Red Dead Redemption 2"
    if not defined GAME_DIR if exist "%%D:\Red Dead Redemption 2\RDR2.exe" set "GAME_DIR=%%D:\Red Dead Redemption 2"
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
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'RDR2 - 3D Kirmizi Dusman Isaretci Modu Kurulumu - Oyun klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"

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

if not exist "%GAME_DIR%\RDR2.exe" (
    echo [HATA] Secilen klasorde "RDR2.exe" bulunamadi:
    echo        "%GAME_DIR%"
    echo Lutfen dogru oyun klasorunu sectiginizden emin olun.
    echo.
    pause
    exit /b 1
)

:FOUND_GAME
set "MOD_SRC=%~dp0mod_files"
if exist "%GAME_DIR%\freearc*.tmp" (
    echo [UYARI] Oyun kurulumu hala devam ediyor gibi gorunuyor!
    echo Lutfen kurulum tamamen bittikten sonra bu dosyayi tekrar calistirin.
    pause
    exit /b 1
)
echo Mod dosyalari kopyalaniyor: "%GAME_DIR%"
xcopy "%MOD_SRC%\*" "%GAME_DIR%\" /E /Y /I >nul
if %ERRORLEVEL% EQU 0 (
    echo.
    echo [BASARILI] Mod basariyla kuruldu!
    echo.
    echo Oyun ici kisayollar:
    echo   F5  : Sinirsiz Sarjor ^(Sarjor Degistirmeme^) Ac / Kapat
    echo   F6  : 3D Dusman Vucut Sekli Isaretcisi Ac / Kapat
    echo   F7  : Olumsuzluk + Sinirsiz Mermi Ac / Kapat
    echo   F9  : Gorunum Modu ^(Vucut Sekli / Ince Vucut / Saf Model + Isik / Silindir^)
    echo   F10 : Yesil Crosshair Cesidi ^(Daire / Arti / Daire+Arti / Kapali^)
    echo   F11 : Tum Silahlari ve Mermileri Ver
    echo.
    echo Not: Sadece Hikaye Modu ^(Story Mode^) icin kullanin.
) else (
    echo [HATA] Dosyalar kopyalanirken bir sorun olustu.
)
echo.
pause