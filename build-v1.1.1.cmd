@echo off
setlocal
set "VSROOT=%ProgramFiles%\Microsoft Visual Studio\18\Community"
if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" (
  echo Nao encontrei as ferramentas MSVC do Visual Studio 18 Community.
  echo Instale o workload de C++ para desktop ou ajuste VSROOT neste arquivo.
  exit /b 1
)
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "RC=%WindowsSdkVerBinPath%x64\rc.exe"
"%RC%" /nologo /fo RungoPad.res RungoPad.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /DUNICODE /D_UNICODE /MT Rungopad.cpp RungoPad.res /link /SUBSYSTEM:WINDOWS /OUT:RungoPad-v1.1.1.exe
set "BUILD_RESULT=%errorlevel%"
del RungoPad.res >nul 2>nul
del Rungopad.obj >nul 2>nul
exit /b %BUILD_RESULT%
