@echo off
setlocal
set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" (
  echo Inno Setup 6 nao encontrado. Instale Inno Setup 6 e tente novamente.
  exit /b 1
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0create-wizard-art.ps1"
if errorlevel 1 exit /b 1
"%ISCC%" "%~dp0RungoPad-v1.1.1.iss"
exit /b %errorlevel%
