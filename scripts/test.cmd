@echo off
setlocal
set "BUILD=%~dp0..\build"
set "CTEST="
if exist "%BUILD%\CMakeCache.txt" (
    for /f "usebackq tokens=1,* delims==" %%I in ("%BUILD%\CMakeCache.txt") do (
        if "%%I"=="CMAKE_CTEST_COMMAND:INTERNAL" set "CTEST=%%J"
    )
)
if not defined CTEST (
    echo Run scripts\build.cmd first. >&2
    exit /b 1
)
"%CTEST%" --test-dir "%BUILD%" --output-on-failure --no-tests=error
exit /b %errorlevel%
