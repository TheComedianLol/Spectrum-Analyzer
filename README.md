# Audio Spectrum Analyzer

A real-time audio spectrum analyzer for Windows that captures system audio and displays it using an animated frequency spectrum visualization.

## Architecture

The application uses a **three-thread architecture** for efficient real-time processing:

### Thread A: Audio Capture (`AudioCapture`)
- **Purpose**: Captures audio from the system using Windows WASAPI (Windows Audio Session API)
- **Sampling Rate**: 48 kHz
- **Output**: Writes raw audio samples to `AudioBuffer`
- **Features**:
  - Uses WASAPI for low-latency system audio capture
  - Supports both rendering (sys audio) and capture endpoints
  - Circular buffer prevents memory overflow

### Thread B: FFT Processing (`FFTProcessor`)
- **Purpose**: Processes audio samples and computes Fast Fourier Transform
- **FFT Size**: 2048 samples (0-1024 frequency bins, 1024+ used for detail)
- **Output**: Writes 256 normalized frequency bands to `FrequencyBuffer`
- **Features**:
  - Uses FFTW3 library for efficient FFT computation
  - Applies Hamming window to reduce spectral leakage
  - Converts to dB scale for better visualization
  - Applies exponential moving average smoothing
  - Outputs **256+ frequency bands** (exceeds requirement of 20)

### Thread C: Visualization (`Visualizer`)
- **Purpose**: Displays frequency spectrum in a window with animated bars
- **Graphics**: SDL2 for cross-platform rendering
- **Visualization Style**: Vertical bars with color gradient
- **Color Mapping**: 
  - Red → low frequencies (left)
  - Cyan/Green → mid frequencies (middle)
  - Blue → high frequencies (right)
- **Features**:
  - Real-time animated spectrum bars
  - 60 FPS rendering
  - Resizable window
  - ESC key or window close to exit

## Thread-Safe Buffers

### AudioBuffer
- Circular buffer for audio samples
- Capacity: 96,000 samples (2 seconds at 48 kHz)
- Thread-safe with mutex and condition variables
- Supports blocking reads with timeout

### FrequencyBuffer
- Stores 256 frequency magnitude values
- Thread-safe with mutex and condition variables
- Latest-data semantics for visualization

## Building

### Prerequisites
- **Windows 10/11**
- **Visual Studio 2019+** or GCC/Clang with C++17 support
- **CMake 3.16+**
- **SDL2** development libraries
- **FFTW3F** (single-precision floating-point version)

### Windows Setup

#### Using vcpkg (Recommended)
```bash
# Install vcpkg if not already installed
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\vcpkg\integrate install

# Install dependencies
.\vcpkg install sdl2:x64-windows fftw3:x64-windows
```

#### Using Chocolatey (Alternative)
```bash
choco install sdl2 fftw -y
```

### Build Instructions

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake (using vcpkg)
cmake .. -DCMAKE_TOOLCHAIN_FILE=<path-to-vcpkg>\scripts\buildsystems\vcpkg.cmake

# Build
cmake --build . --config Release

# Run
.\bin\audio_spectrum_analyzer.exe
```

## File Structure

```
AudioSpectrumAnalyzer/
├── CMakeLists.txt                 # Build configuration
├── include/
│   ├── audio_buffer.h             # Thread-safe audio buffer
│   ├── frequency_buffer.h         # Thread-safe frequency buffer
│   ├── audio_capture.h            # Audio capture interface
│   ├── fft_processor.h            # FFT processing interface
│   └── visualizer.h               # Visualization interface
└── src/
    ├── main.cpp                   # Application entry point
    ├── audio_capture.cpp          # Thread A implementation
    ├── fft_processor.cpp          # Thread B implementation
    └── visualizer.cpp             # Thread C implementation
```

## Performance Characteristics

| Metric | Value |
|--------|-------|
| Audio Sample Rate | 48 kHz |
| FFT Size | 2,048 samples |
| Frequency Resolution | 48,000 / 2,048 ≈ 23.4 Hz per bin |
| Frequency Bands Output | 256 bands |
| Max Frequency | 24 kHz (Nyquist) |
| Processing Latency | ~43 ms (FFT block time) |
| Visualization FPS | 60 |

## Usage

1. **Launch the application**
   ```
   ./bin/audio_spectrum_analyzer.exe
   ```

2. **Play audio** from any Windows application (music, videos, games, etc.)

3. **View the spectrum** - The bars will animate in real-time showing the frequency content

4. **Exit** - Press ESC or close the window

## Technical Details

### Frequency Domain Analysis
- **Window Function**: Hamming window reduces spectral leakage
- **Magnitude Scaling**: Converted to dB scale for perceptual accuracy
- **Normalization**: Dynamic range normalization for visibility
- **Smoothing**: Exponential moving average (α=0.7) reduces jitter

### Color Scheme
- HSV color space for intuitive hue-to-frequency mapping
- Brightness reflects magnitude
- Position-based hue creates smooth gradient from low to high frequencies

## Compilation Issues & Solutions

### FFTW3 Not Found
- Ensure fftw3f (single-precision) is installed, not fftw3d
- Update CMake to include FFTW finding logic if needed

### SDL2 Missing
- Install SDL2 development libraries
- For Windows: Use vcpkg or manual installation

### WASAPI Errors on Startup
- Some systems may have loopback capture disabled
- Ensure "Stereo Mix" is enabled in Sound Settings (if available)

## Future Enhancements

- 3D waterfall plot for frequency over time
- Parametric EQ visualization
- Real-time level metering
- Support for audio input visualization
- Frequency range filtering

## License

This project is provided as-is for educational and personal use.
