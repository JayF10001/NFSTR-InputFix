@echo off
setlocal
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "BUILD=%ROOT%\build"
if not exist "%BUILD%\temp" mkdir "%BUILD%\temp"
set "TEMP=%BUILD%\temp"
set "TMP=%TEMP%"

rem Keep machine-specific overrides in the environment or this checkout's Git config.
if not defined NFSTR_VS set "NFSTR_VS=%VSINSTALLDIR%"
if exist "%ROOT%\.git" (
    if not defined NFSTR_VS for /f "delims=" %%I in ('git -C "%ROOT%" config --local --get nfstr.vs 2^>nul') do set "NFSTR_VS=%%I"
    if not defined NFSTR_LLVM for /f "delims=" %%I in ('git -C "%ROOT%" config --local --get nfstr.llvm 2^>nul') do set "NFSTR_LLVM=%%I"
)
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not defined NFSTR_VS if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "NFSTR_VS=%%I"
)
if not defined NFSTR_VS goto missingvs
if not exist "%NFSTR_VS%\VC\Auxiliary\Build\vcvars32.bat" goto missingvs
call "%NFSTR_VS%\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
set "TOOLS=%NFSTR_VS%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%TOOLS%\CMake\bin;%TOOLS%\Ninja;%PATH%"
if defined NFSTR_LLVM (
    set "CC=%NFSTR_LLVM%\bin\clang.exe"
    set "CXX=%NFSTR_LLVM%\bin\clang++.exe"
    set "TARGET=-DCMAKE_C_COMPILER_TARGET=i686-pc-windows-msvc -DCMAKE_CXX_COMPILER_TARGET=i686-pc-windows-msvc"
) else (
    set "CC=cl"
    set "CXX=cl"
    set "TARGET="
)
cmake -S "%ROOT%" -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON ^
    "-DCMAKE_C_COMPILER=%CC%" "-DCMAKE_CXX_COMPILER=%CXX%" %TARGET%
if errorlevel 1 exit /b 1
cmake --build "%BUILD%" --parallel 4
if errorlevel 1 exit /b 1
echo Output: %BUILD%\bin\NFSTR_input.asi
exit /b 0

:missingvs
echo Set NFSTR_VS to the Visual Studio installation with the x86 C++ tools. >&2
exit /b 1
