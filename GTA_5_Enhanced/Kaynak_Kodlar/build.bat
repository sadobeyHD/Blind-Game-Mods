@echo off
setlocal
if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
) else (
    echo [HATA] Visual Studio x64 derleyicisi bulunamadi.
    pause
    exit /b 1
)

cl.exe /nologo /O2 /W3 /LD /EHsc /MT /I"inc" dllmain.cpp keyboard.cpp SadoMOD_GTA5.cpp /Fe:SadoMOD_GTA5.asi /link lib\ScriptHookV.lib user32.lib
if errorlevel 1 (
    pause
    exit /b 1
)
echo [TAMAM] SadoMOD_GTA5.asi basariyla derlendi!
pause
