@echo off
setlocal
cd /d "%~dp0..\.."
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
if not exist .phase71 mkdir .phase71
cl /nologo /std:c++20 /utf-8 /EHsc /MD /Od /LD /Fo.phase71\Fast.obj Tools\Offscreen\Fast.cpp /link /OUT:.phase71\Probe.dll /IMPLIB:.phase71\Probe.lib windowsapp.lib crypt32.lib windowscodecs.lib ole32.lib dxgi.lib d3d12.lib d3dcompiler.lib user32.lib psapi.lib
