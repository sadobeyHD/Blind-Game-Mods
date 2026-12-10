@echo off
setlocal EnableExtensions

set "VCVARS="
if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat" (
    set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
)
if not defined VCVARS if exist "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" (
    set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
)
if not defined VCVARS if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" (
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat"
)

if not defined VCVARS (
    echo [HATA] 32-bit Visual Studio C++ derleyicisi bulunamadi!
    exit /b 1
)

call "%VCVARS%" >nul
if not exist "%~dp0..\Mod_Dosyalari" mkdir "%~dp0..\Mod_Dosyalari"

cl /nologo /O2 /MT /EHsc /std:c++17 /LD ^
   "%~dp0SadoMOD_GTA4.cpp" ^
   /Fe:"%~dp0..\Mod_Dosyalari\SadoMOD_GTA4.asi" ^
   /Fo:"%~dp0SadoMOD_GTA4.obj" ^
   user32.lib d3d9.lib

if errorlevel 1 (
    echo [HATA] Derleme basarisiz oldu!
    pause
    exit /b 1
)

if exist "%~dp0SadoMOD_GTA4.obj" del /F /Q "%~dp0SadoMOD_GTA4.obj"
if exist "%~dp0..\Mod_Dosyalari\SadoMOD_GTA4.lib" del /F /Q "%~dp0..\Mod_Dosyalari\SadoMOD_GTA4.lib"
if exist "%~dp0..\Mod_Dosyalari\SadoMOD_GTA4.exp" del /F /Q "%~dp0..\Mod_Dosyalari\SadoMOD_GTA4.exp"

echo [TAMAM] SadoMOD_GTA4.asi basariyla derlendi: "%~dp0..\Mod_Dosyalari\SadoMOD_GTA4.asi"
pause
