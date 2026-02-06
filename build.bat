@echo off
REM Audio Spectrum Analyzer - Build Script for Windows
REM This script builds the Audio Spectrum Analyzer using CMake

setlocal enabledelayedexpansion

echo.
echo ========================================
echo Audio Spectrum Analyzer - Build Script
echo ========================================
echo.

REM Check if CMake is installed
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo Error: CMake is not installed or not in PATH
    echo Please install CMake from https://cmake.org/download/
    pause
    exit /b 1
)

REM Check if build directory exists
if not exist "build\" (
    echo Creating build directory...
    mkdir build
)

cd build

echo.
echo Configuring project...
echo.

REM Configure with CMake
REM If using vcpkg, adjust the toolchain path
cmake .. -G "Visual Studio 17 2022" -A x64

if %errorlevel% neq 0 (
    echo Error: CMake configuration failed
    echo.
    echo Make sure you have:
    echo  1. Visual Studio 2022 installed
    echo  2. SDL2 development libraries installed (via vcpkg or manually)
    echo  3. FFTW3 development libraries installed (via vcpkg or manually)
    echo.
    pause
    exit /b 1
)

echo.
echo Building project...
echo.

REM Build Release configuration
cmake --build . --config Release

if %errorlevel% neq 0 (
    echo Error: Build failed
    echo.
    echo Troubleshooting:
    echo  1. Check that all dependencies are installed
    echo  2. Verify SDL2 and FFTW3 libraries are in system PATH
    echo  3. Try: vcpkg install sdl2:x64-windows fftw3:x64-windows
    echo.
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build completed successfully!
echo ========================================
echo.
echo Executable location: bin\audio_spectrum_analyzer.exe
echo.
echo To run the application:
echo   .\bin\audio_spectrum_analyzer.exe
echo.
echo Press any key to continue...
pause

cd ..
