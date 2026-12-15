@echo off
cd /d "%~dp0"
if not exist citu.exe (
  echo building citu.exe ...
  set "MINGW=C:\Users\Asus\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
  "%MINGW%\g++.exe" -o citu.exe citu.cpp
  if errorlevel 1 (
    echo build failed
    pause
    exit /b 1
  )
)
citu.exe
pause
