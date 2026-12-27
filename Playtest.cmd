@echo off
setlocal
cd /d "%~dp0" || exit /b 1
python -B tools\playtest.py
if errorlevel 1 echo Test incomplete. Leave this window open for troubleshooting.
pause
