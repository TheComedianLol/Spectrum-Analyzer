# Windows Setup Guide for Audio Spectrum Analyzer

This guide will walk you through setting up and building the Audio Spectrum Analyzer on Windows.

## Prerequisites

Before building the Audio Spectrum Analyzer, ensure you have:

1. **Windows 10/11** (with Visual Studio 2019 or later)
2. **Visual Studio 2022** with C++ workload (or VS 2019)
   - Download: https://visualstudio.microsoft.com/downloads/
   - During installation, select "Desktop development with C++"

3. **Git** for Windows
   - Download: https://git-scm.com/download/win

4. **CMake 3.16+**
   - Download: https://cmake.org/download/
   - During installation, add CMake to system PATH

## Step 1: Install Dependencies using vcpkg (Recommended)

vcpkg is a C++ package manager that makes dependency installation trivial.

### 1a. Clone vcpkg repository

Open PowerShell and run:

```powershell
cd C:\
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
```

### 1b. Integrate vcpkg with Visual Studio

```powershell
.\vcpkg integrate install
```

### 1c. Install required libraries

```powershell
.\vcpkg install sdl2:x64-windows fftw3:x64-windows
```

This will take a few minutes as it builds both libraries from source.

## Step 2: Build the Audio Spectrum Analyzer

### 2a. Open PowerShell in the project directory

Navigate to the project root directory and open PowerShell:

```powershell
cd C:\Users\<username>\OneDrive\Desktop\FileFolders\ProgramProjects\AudioSpectrumAnalyzer
```

### 2b. Run the build script

```powershell
.\build.bat
```

Or manually build:

```powershell
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
cd ..
```

### 2c. Verify build success

After building, check that the executable was created:

```powershell
Test-Path ".\bin\audio_spectrum_analyzer.exe"
```

## Step 3: Enable Stereo Mix (Important for System Audio)

To capture system audio (audio being played by your computer), you need to enable "Stereo Mix":

1. **Right-click the speaker icon** in the system tray
2. **Select "Sound settings"** (or open Settings → System → Sound)
3. **Scroll down** to "Advanced" section
4. **Click "Volume mixer"**
5. **Find "Stereo Mix"** in the list
6. **If it's disabled:** Right-click → Enable
7. **If it's not listed:** 
   - Right-click empty space in the recording devices list
   - Check "Show Disabled Devices" and "Show Disconnected Devices"
   - Right-click "Stereo Mix" → Enable

**Note:** Not all audio interfaces support Stereo Mix. If it's not available:
- Some virtual audio software (VB-Audio, VoiceMeeter) can loopback audio
- Or use a microphone/line-in to capture audio from external sources

## Step 4: Run the Application

```powershell
.\bin\audio_spectrum_analyzer.exe
```

The application will:
1. Open a 1280x720 window
2. Start capturing system audio via WASAPI
3. Process audio with FFT (2048-point, 256+ frequency bands)
4. Display real-time frequency spectrum with color gradient visualization

### Controls

- **Close window or press ESC** to exit
- **Resize window** by dragging edges (visualization will scale)

## Cleaning Up

To clean the build directory and rebuild:

```powershell
Remove-Item -Recurse -Force build
.\build.bat
```

## Troubleshooting

### "SDL2 not found" or "FFTW3 not found"

**Solution:** Make sure vcpkg is properly configured:

```powershell
# Reinstall packages
.\vcpkg remove sdl2:x64-windows fftw3:x64-windows
.\vcpkg install sdl2:x64-windows fftw3:x64-windows

# Ensure CMake uses vcpkg toolchain
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build . --config Release
```

### "CMake not found" or "cl.exe not found"

**Solution:** Add Visual Studio and CMake to PATH:

```powershell
# Visual Studio 2022 C++ compiler
[Environment]::SetEnvironmentVariable("PATH", "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.40.33807\bin\Hostx64\x64;$env:PATH", "User")

# CMake
[Environment]::SetEnvironmentVariable("PATH", "C:\Program Files\CMake\bin;$env:PATH", "User")
```

### No audio being captured

1. **Check Stereo Mix is enabled** (see Step 3 above)
2. **Try a different audio output:** Change default playback device in Sound Settings
3. **Check audio is being played:** The visualizer only shows audio when sound is actively playing
4. **Look at Console output:** The application prints debug information

### Window appears but no visualization

1. **Play some audio** - the spectrum analyzer only displays when audio is playing
2. **Check console for errors** - errors will be printed to the console window

### "This app can't run on your PC" error

Your system may be missing the Visual Studio Runtime:

1. Download: https://support.microsoft.com/en-us/help/2977003
2. Install "Visual C++ Redistributable"
3. Run the application again

## Alternative Setup (Without vcpkg)

If you prefer to manually install dependencies:

### Install SDL2

1. Download from: https://github.com/libsdl-org/SDL/releases
2. Extract and add to a known location
3. Set `SDL2_DIR` environment variable

### Install FFTW3

1. Download prebuilt binaries from: http://fftw.org/install/windows.html
2. Or compile from source
3. Add library location to CMake configuration

This manual approach is more complex - **vcpkg is strongly recommended.**

## Performance Tips

- Ensure "Stereo Mix" is enabled
- Close unnecessary applications for better performance
- Use Release build (not Debug) which is significantly faster
- If FPS is low, reduce FFT size in code (currently 2048)

## Next Steps

After successful build and run:

1. **Customize visualization:** Edit colors in [visualizer.cpp](../src/visualizer.cpp#L66)
2. **Adjust FFT parameters:** Edit FFT size in [main.cpp](../src/main.cpp#L29)
3. **Read the main README.md** for architecture details
4. **Modify buffer sizes** if needed in [main.cpp](../src/main.cpp)

## Support

If you encounter issues:

1. Check the troubleshooting section above
2. Verify all prerequisites are installed correctly
3. Check console output for detailed error messages
4. Review the application's README.md for more information
