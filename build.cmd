@echo off
cd /d "%~dp0"
if not defined VSCMD_VER call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
rc /nologo app.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT main.cpp app.res /Fe:Kurs.exe /link /SUBSYSTEM:WINDOWS d2d1.lib dwrite.lib windowscodecs.lib winhttp.lib windowsapp.lib user32.lib gdi32.lib ole32.lib shlwapi.lib dwmapi.lib
