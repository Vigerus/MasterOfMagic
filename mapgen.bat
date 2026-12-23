@echo off
python3 "%~dp0tools\mapgen" %*
if errorlevel 1 pause
