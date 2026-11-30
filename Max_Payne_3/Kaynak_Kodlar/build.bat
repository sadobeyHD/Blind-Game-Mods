@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
cl /O2 /LD /EHsc /MT dllmain.cpp keyboard.cpp script.cpp stdafx.cpp /Fe:SadoMOD_MP3.asi /link lib\ScriptHook.lib user32.lib kernel32.lib
pause
