@echo off
setlocal
cd /d "%~dp0" || exit /b 1
python -B tools\playtest.py
if errorlevel 1 echo Test incomplete. Check the message above and any local log in build/playtests.
pause
