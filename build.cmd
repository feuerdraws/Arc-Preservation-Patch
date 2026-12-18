@echo off
setlocal
where cl >nul 2>nul
if errorlevel 1 (
  echo Microsoft C++ compiler not found.
  echo Run this from an x64 Native Tools Command Prompt for Visual Studio 2022.
  exit /b 1
)
if not exist build mkdir build
cl /nologo /std:c++17 /EHsc /W4 /permissive- /DUNICODE /D_UNICODE src\ArcPreservationProbe.cpp /Febuild\ArcPreservationProbe.exe /link bcrypt.lib version.lib
if errorlevel 1 exit /b 1
echo.
echo Built: build\ArcPreservationProbe.exe
