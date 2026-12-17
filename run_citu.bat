@echo off
cd /d "%~dp0"
if not exist build mkdir build
if not exist build\citu.exe (
  echo building build\citu.exe ...
  set "MINGW=C:\Users\Asus\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
  "%MINGW%\g++.exe" -o build\citu.exe src\citu.cpp
  if errorlevel 1 (
    echo build failed
    pause
    exit /b 1
  )
)
build\citu.exe
pause
