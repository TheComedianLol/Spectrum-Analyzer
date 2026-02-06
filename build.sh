#!/bin/bash

# Audio Spectrum Analyzer - Build Script for Linux/macOS
# This script builds the Audio Spectrum Analyzer using CMake

echo ""
echo "========================================"
echo "Audio Spectrum Analyzer - Build Script"
echo "========================================"
echo ""

# Check if CMake is installed
if ! command -v cmake &> /dev/null; then
    echo "Error: CMake is not installed"
    echo "Please install CMake first:"
    echo "  Ubuntu/Debian: sudo apt-get install cmake"
    echo "  macOS: brew install cmake"
    exit 1
fi

# Create build directory if it doesn't exist
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

echo ""
echo "Configuring project..."
echo ""

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

if [ $? -ne 0 ]; then
    echo "Error: CMake configuration failed"
    echo ""
    echo "Make sure you have:"
    echo "  1. SDL2 development libraries installed"
    echo "  2. FFTW3 development libraries installed"
    echo ""
    echo "Ubuntu/Debian:"
    echo "  sudo apt-get install libsdl2-dev libfftw3-dev"
    echo ""
    echo "macOS:"
    echo "  brew install sdl2 fftw"
    exit 1
fi

echo ""
echo "Building project..."
echo ""

# Build
cmake --build . --config Release

if [ $? -ne 0 ]; then
    echo "Error: Build failed"
    exit 1
fi

echo ""
echo "========================================"
echo "Build completed successfully!"
echo "========================================"
echo ""
echo "Executable location: bin/audio_spectrum_analyzer"
echo ""
echo "To run the application:"
echo "  ./bin/audio_spectrum_analyzer"
echo ""

cd ..
