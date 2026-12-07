@echo off
rem Double-click to start the Cyber Buddy backend.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0start_server.ps1" %*
pause
