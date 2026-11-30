@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
set SRC=d:\yeni bu  pisti-game\sadomod-maxpayne
if not exist "%SRC%\build" mkdir "%SRC%\build"
cl.exe /nologo /O2 /EHsc /std:c++17 /MT /LD "%SRC%\SadoMOD_MP2.cpp" /Fe:"%SRC%\build\d3d8.dll" /Fo:"%SRC%\build\\" /link /DEF:"%SRC%\d3d8.def" user32.lib
if errorlevel 1 exit /b 1
echo BUILD SUCCESS

