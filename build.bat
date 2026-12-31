@echo off
setlocal EnableExtensions
pushd "%~dp0"

if defined VS71 goto init_vs

if exist "%ProgramFiles%\Microsoft Visual Studio .NET 2003\Vc7\bin\vcvars32.bat" (
    set "VS71=%ProgramFiles%\Microsoft Visual Studio .NET 2003"
    goto init_vs
)

if exist "%ProgramFiles(x86)%\Microsoft Visual Studio .NET 2003\Vc7\bin\vcvars32.bat" (
    set "VS71=%ProgramFiles(x86)%\Microsoft Visual Studio .NET 2003"
    goto init_vs
)

echo [ERROR] Visual Studio .NET 2003 was not found.
echo Set VS71 to its installation directory if installed elsewhere.
goto fail

:init_vs

if not exist "%VS71%\Vc7\bin\vcvars32.bat" (
    echo [ERROR] vcvars32.bat not found:
    echo "%VS71%\Vc7\bin\vcvars32.bat"
    goto fail
)

call "%VS71%\Vc7\bin\vcvars32.bat" > nul
if errorlevel 1 goto fail

set "RC_EXE="
if exist "%VS71%\Vc7\bin\rc.exe" set "RC_EXE=%VS71%\Vc7\bin\rc.exe"
if not defined RC_EXE if defined WindowsSdkDir if exist "%WindowsSdkDir%Bin\rc.exe" set "RC_EXE=%WindowsSdkDir%Bin\rc.exe"
if not defined RC_EXE if exist "%VS71%\Vc7\PlatformSDK\Bin\rc.exe" set "RC_EXE=%VS71%\Vc7\PlatformSDK\Bin\rc.exe"

if not defined RC_EXE (
    echo [ERROR] Resource Compiler RC.EXE not found.
    goto fail
)

if not exist resource.rc (
    echo [ERROR] resource.rc not found.
    goto fail
)

if exist resource.res del /q resource.res
if exist ChiliEdit.exe del /q ChiliEdit.exe
if exist ChiliEdit.obj del /q ChiliEdit.obj
if exist main.obj del /q main.obj

"%RC_EXE%" /fo resource.res resource.rc
if errorlevel 1 goto fail

cl /nologo /W3 /O2 /MT /EHsc /DWIN32 /D_CONSOLE /D_CRT_SECURE_NO_DEPRECATE main.cpp resource.res /link /SUBSYSTEM:CONSOLE /MACHINE:X86 /OUT:ChiliEdit.exe
if errorlevel 1 goto fail

echo.
echo Build completed: ChiliEdit.exe
popd
endlocal
exit /b 0

:fail
echo.
echo BUILD FAILED.
popd
endlocal
pause
exit /b 1