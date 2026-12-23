@echo off
setlocal
cd /d "%~dp0"
set "CMAKE_EXE=cmake"
where cmake >nul 2>nul
if not errorlevel 1 goto generate
set "VS_DIR="
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -version "[17.0,18.0)" -property installationPath`) do set "VS_DIR=%%i"
set "CMAKE_EXE=%VS_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if exist "%CMAKE_EXE%" goto generate
echo CMake was not found.
pause
exit /b 1

:generate
"%CMAKE_EXE%" --preset vs2022
if errorlevel 1 (
    pause
    exit /b 1
)
echo Magic.sln is ready.
