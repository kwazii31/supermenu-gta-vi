@echo off
setlocal
title SuperMenu Installer

"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" ^
  -NoProfile -ExecutionPolicy Bypass ^
  -File "%~dp0install.ps1" %*

set "EXITCODE=%ERRORLEVEL%"
echo.
if not "%EXITCODE%"=="0" (
  echo Installation was not completed.
) else (
  echo Installation completed.
)
pause
exit /b %EXITCODE%
