@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 || exit /b 1
if not exist obj mkdir obj
for %%i in (screen dust letters) do fxc /nologo /T vs_5_0 /E %%i /Fh obj\%%i.h /Vn %%iCode eye.hlsl || exit /b 1
for %%i in (organ finish ember ink) do fxc /nologo /T ps_5_0 /E %%i /Fh obj\%%i.h /Vn %%iCode eye.hlsl || exit /b 1
rc /nologo /fo obj\Witness.res Witness.rc || exit /b 1
cl /nologo /O2 /EHsc /std:c++17 /MT /Foobj\ Witness.cpp obj\Witness.res /link /out:Witness.exe /subsystem:windows user32.lib gdi32.lib d3d11.lib dxgi.lib dcomp.lib

