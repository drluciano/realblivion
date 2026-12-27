@echo off
setlocal
cd /d "%~dp0" || exit /b 1
python -B tools\menu_survey.py --run
if errorlevel 1 echo Survey incomplete. Read the message above before another launch.
pause
