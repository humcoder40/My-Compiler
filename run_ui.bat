@echo off
cd /d "%~dp0"
python "%~dp0ui.py"
if errorlevel 1 pause
