@echo off
python "%~dp0field_test.py"
if errorlevel 1 echo Python 3.12 is needed: https://www.python.org/downloads/
pause
