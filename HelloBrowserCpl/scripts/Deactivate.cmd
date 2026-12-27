@echo off
setlocal

if "%~1"=="" (
  echo Drag a folder onto this file to turn preview mode off.
  pause
  exit /b 1
)

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Set-PreviewMode.ps1" -Folder "%~1" -Mode Off
set "RC=%ERRORLEVEL%"
pause
exit /b %RC%
