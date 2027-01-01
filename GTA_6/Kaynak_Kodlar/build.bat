@echo off
setlocal EnableExtensions
cd /d "%~dp0"

if not exist "build" mkdir "build"
if not exist "dist" mkdir "dist"

where cl >nul 2>&1
if not errorlevel 1 goto have_cl

set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" goto load_vc

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`""%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do (
        if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
    )
)

:load_vc
if not exist "%VCVARS%" (
    echo [HATA] Visual Studio x64 derleyicisi bulunamadi!
    exit /b 1
)
call "%VCVARS%" >nul

:have_cl
echo [SadoMOD GTA 6] Derleniyor...
cl.exe /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS ^
    /I"sdk\vicehook\inc" "src\SadoMOD_GTA6.cpp" ^
    /Fo"build\SadoMOD_GTA6.obj" ^
    /link /LIBPATH:"sdk\vicehook\lib" ViceHook.lib user32.lib gdi32.lib winmm.lib kernel32.lib ^
    /OUT:"dist\SadoMOD_GTA6.asi"

if errorlevel 1 (
    echo [HATA] Derleme basarisiz!
    exit /b 1
)

copy /Y "runtime\ViceHook.dll" "dist\ViceHook.dll" >nul
echo [OK] Derleme basarili: dist\SadoMOD_GTA6.asi + dist\ViceHook.dll
exit /b 0
