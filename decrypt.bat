@echo off
setlocal

rem ChiliEdit userdata.ngh decoder.
rem Drag one or more NGH files onto this BAT, or run it
rem without arguments to decode userdata.ngh in this folder.

set "APP=%~dp0ChiliEdit.exe"
set "DEFAULT_NGH=%~dp0userdata.ngh"

if not exist "%APP%" goto :missing_app

if "%~1"=="" goto :default_file

:next_file
if not exist "%~1" goto :missing_input
echo.
echo Decrypting: "%~1"
"%APP%" "%~1"
if errorlevel 1 goto :conversion_failed
shift
if not "%~1"=="" goto :next_file
goto :done

:default_file
if not exist "%DEFAULT_NGH%" goto :missing_default
echo.
echo Decrypting default file: "%DEFAULT_NGH%"
"%APP%" "%DEFAULT_NGH%"
if errorlevel 1 goto :conversion_failed
goto :done

:done
echo.
echo Finished.
endlocal
exit /b 0

:missing_app
echo ERROR: ChiliEdit.exe was not found next to decrypt.bat.
goto :failed

:missing_input
echo ERROR: Input file not found: "%~1"
goto :failed

:missing_default
echo ERROR: userdata.ngh was not found next to decrypt.bat.
goto :failed

:conversion_failed
echo ERROR: ChiliEdit reported a conversion failure.
goto :failed

:failed
echo.
pause
endlocal
exit /b 1