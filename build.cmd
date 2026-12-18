@echo off
setlocal
cd /d "%~dp0"

where cl >nul 2>nul && goto build

rem Find the same MSVC and Windows SDK toolchain used by WinDiaTweaks.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo Visual Studio C++ build tools not found & exit /b 1)

set /p VCVER=<"%VS%\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt"
set "VC=%VS%\VC\Tools\MSVC\%VCVER: =%"
set "SDK=%ProgramFiles(x86)%\Windows Kits\10"
for /f "delims=" %%v in ('dir /b /ad /o-n "%SDK%\Include\10.*" 2^>nul') do if not defined SV set "SV=%%v"
if not defined SV (echo Windows 10/11 SDK not found & exit /b 1)

set "PATH=%VC%\bin\Hostx64\x64;%SystemRoot%\System32;%SystemRoot%"
set "INCLUDE=%VC%\include;%SDK%\Include\%SV%\ucrt;%SDK%\Include\%SV%\um;%SDK%\Include\%SV%\shared"
set "LIB=%VC%\lib\x64;%SDK%\Lib\%SV%\ucrt\x64;%SDK%\Lib\%SV%\um\x64"

:build
if not exist build mkdir build
set FLAGS=/nologo /utf-8 /std:c++17 /O2 /EHsc /W3 /DUNICODE /D_UNICODE
cl %FLAGS% src\ArcPreservationProbe.cpp /Febuild\ArcPreservationProbe.exe /link bcrypt.lib version.lib
if errorlevel 1 exit /b 1

echo Built build\ArcPreservationProbe.exe
