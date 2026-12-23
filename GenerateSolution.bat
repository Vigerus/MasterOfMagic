@echo off
setlocal
cd /d "%~dp0"
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
for /f "usebackq delims=" %%i in (`vswhere -latest -version "[17.0,18.0)" -property installationPath`) do set "VS_DIR=%%i"
set "CMAKE_EXE=%VS_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not exist "%CMAKE_EXE%" (
    echo Visual Studio 2022 with its CMake tools was not found.
    pause
    exit /b 1
)
"%CMAKE_EXE%" --fresh --preset vs2022
if errorlevel 1 (
    pause
    exit /b 1
)
echo Magic.sln is ready.
