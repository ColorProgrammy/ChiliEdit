@echo off
setlocal

rem ChiliEdit userdata.ngh encoder.
rem Drag one or more XML files onto this BAT, or run it without arguments
rem to encode the userdata.xml located in the same folder as this BAT.

set "APP=%~dp0ChiliEdit.exe"
set "DEFAULT_XML=%~dp0userdata.xml"

if not exist "%APP%" goto :missing_app

if "%~1"=="" goto :default_file

:next_file
if not exist "%~1" goto :missing_input
echo.
echo Encrypting: "%~1"
"%APP%" --legacy "%~1"
if errorlevel 1 goto :conversion_failed
shift
if not "%~1"=="" goto :next_file
goto :done

:default_file
if not exist "%DEFAULT_XML%" goto :missing_default
echo.
echo Encrypting default file: "%DEFAULT_XML%"
"%APP%" --legacy "%DEFAULT_XML%"
if errorlevel 1 goto :conversion_failed
goto :done

:done
echo.
echo Finished.
endlocal
exit /b 0