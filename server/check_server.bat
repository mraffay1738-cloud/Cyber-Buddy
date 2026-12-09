@echo off
rem Double-click to see whether the Cyber Buddy server is running.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0check_server.ps1"
pause
