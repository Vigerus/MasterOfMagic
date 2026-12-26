@echo off
setlocal
cd /d "%~dp0"
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
set "VS_VERSION="
set "VS_DIR="
set "VS_QUERY=vswhere -latest -version "[17.0,19.0)" -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property"
for /f "usebackq delims=." %%i in (`%VS_QUERY% installationVersion`) do set "VS_VERSION=%%i"
for /f "usebackq delims=" %%i in (`%VS_QUERY% installationPath`) do set "VS_DIR=%%i"
if "%VS_VERSION%"=="17" (
    set "PRESET=vs2022"
    set "SOLUTION=Magic.sln"
) else if "%VS_VERSION%"=="18" (
    set "PRESET=vs2026"
    set "SOLUTION=Magic.slnx"
) else (
    echo Visual Studio 2022 or 2026 with its CMake tools was not found.
    pause
    exit /b 1
)
echo Using Visual Studio in %VS_DIR%
"%VS_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --fresh --preset %PRESET%
if errorlevel 1 (
    pause
    exit /b 1
)
echo %SOLUTION% is ready.
