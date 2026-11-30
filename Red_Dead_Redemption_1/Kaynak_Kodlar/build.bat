@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1

set SDK=d:\yeni bu  pisti-game\rdr1-mods\refs\RedHookSDK
set OUTDIR=d:\yeni bu  pisti-game\rdr1-mods\EnemyMarkerRDR1\build
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

cl.exe /nologo /O2 /EHsc /std:c++latest /MD /LD ^
  /I"%SDK%" ^
  /I"%SDK%\Resources\Includes" ^
  "d:\yeni bu  pisti-game\rdr1-mods\EnemyMarkerRDR1\EnemyMarkerRDR1.cpp" ^
  /Fe:"%OUTDIR%\SadoMOD_RDR1.red" ^
  /Fo:"%OUTDIR%\\" ^
  /link /LIBPATH:"%SDK%\Resources\Libraries" RedHook.lib user32.lib

if errorlevel 1 exit /b 1
echo BUILD SUCCESS: %OUTDIR%\SadoMOD_RDR1.red
