@echo off
setlocal EnableExtensions
chcp 65001 >nul
echo ========================================================
echo  SadoMOD RDR1 - Kurulum
echo ========================================================
echo.
set "GAME_DIR="
if exist "%~dp0RDR.exe" set "GAME_DIR=%~dp0"
for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Games\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Games\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Oyunlar\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Epic Games\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Epic Games\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Red Dead Redemption"
    if not defined GAME_DIR if exist "%%D:\Red Dead Redemption\RDR.exe" set "GAME_DIR=%%D:\Red Dead Redemption"
)
for %%D in (C D E F G H I J) do (
    if not defined GAME_DIR if exist "%%D:\Program Files (x86)\Steam\steamapps\common\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Program Files (x86)\Steam\steamapps\common\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Program Files\Steam\steamapps\common\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Program Files\Steam\steamapps\common\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\SteamLibrary\steamapps\common\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\SteamLibrary\steamapps\common\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Steam\steamapps\common\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Steam\steamapps\common\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Games\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Games\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Oyunlar\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Oyunlar\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Epic Games\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Epic Games\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Program Files\Epic Games\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Program Files\Epic Games\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Program Files\Rockstar Games\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Program Files\Rockstar Games\Red Dead Redemption PC"
    if not defined GAME_DIR if exist "%%D:\Red Dead Redemption PC\RDR.exe" set "GAME_DIR=%%D:\Red Dead Redemption PC"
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
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; $f = New-Object System.Windows.Forms.FolderBrowserDialog; $f.Description = 'SadoMOD RDR1 - Kurulum - Oyun klasorunu secin'; if ($f.ShowDialog() -eq 'OK') { Write-Output $f.SelectedPath }"`) do set "GAME_DIR=%%I"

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

if not exist "%GAME_DIR%\RDR.exe" (
    echo [HATA] Secilen klasorde "RDR.exe" bulunamadi:
    echo        "%GAME_DIR%"
    echo Lutfen dogru oyun klasorunu sectiginizden emin olun.
    echo.
    pause
    exit /b 1
)

:FOUND_GAME
set "SRC_DIR=%~dp0mod_files"
echo SadoMOD dosyalari kopyalaniyor: "%GAME_DIR%"
del /F /Q "%GAME_DIR%\EnemyMarkerRDR1.red" 2>nul
copy /Y "%SRC_DIR%\winmm.dll" "%GAME_DIR%\" >nul
copy /Y "%SRC_DIR%\RedHook.dll" "%GAME_DIR%\" >nul
copy /Y "%SRC_DIR%\RedHook.ini" "%GAME_DIR%\" >nul
copy /Y "%SRC_DIR%\SadoMOD_RDR1.red" "%GAME_DIR%\" >nul
copy /Y "%SRC_DIR%\SadoMOD_cylinder3d.png" "%GAME_DIR%\" >nul

echo.
echo [TAMAM] SadoMOD RDR1 basariyla kuruldu!
echo.
echo Oyun Ici Tuslar:
echo   F6  : Kirmizi Dusman Isaretci Ac / Kapat
echo   F7  : Olumsuzluk + Sinirsiz Mermi + Dead Eye Ac / Kapat
echo   F9  : Kirmizi Isaretci Boyut Modu (Normal / Buyuk / Ince)
echo   F10 : Yesil Crosshair (Daire / Arti / Daire+Arti / Kapali)
echo   F11 : Tum Silahlari ve Mermileri Ver
echo.
pause