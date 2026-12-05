@echo off
rem Runs install-deps.ps1 past the PowerShell script policy; double-click or run from a terminal.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-deps.ps1" %*
set CE_CODE=%ERRORLEVEL%
echo %cmdcmdline% | find /i "/c" >nul && pause
exit /b %CE_CODE%
