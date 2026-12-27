@echo off
setlocal

if "%~1"=="" (
  echo Drag a folder onto this file to activate preview mode.
  pause
  exit /b 1
)

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Set-PreviewMode.ps1" -Folder "%~1" -Mode On
set "RC=%ERRORLEVEL%"
pause
exit /b %RC%
