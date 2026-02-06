#include <iostream>
#include <memory>
#include <chrono>
#include <thread>
#include "audio_capture.h"
#include "fft_processor.h"
#include "visualizer.h"

int main() {
    std::cout << "=== Audio Spectrum Analyzer ===" << std::endl;
    std::cout << "Press ESC or close window to exit" << std::endl << std::endl;

    try {
        // Create shared buffers
        auto audio_buffer = std::make_shared<AudioBuffer>(96000);  // 2 seconds at 48kHz
        auto frequency_buffer = std::make_shared<FrequencyBuffer>(256);  // 256 frequency bands

        // Thread A: Audio Capture (48 kHz)
        auto audio_capture = std::make_unique<AudioCapture>(audio_buffer, 48000);
        
        // Thread B: FFT Processor (2048-point FFT = 1024 frequency bins)
        auto fft_processor = std::make_unique<FFTProcessor>(audio_buffer, frequency_buffer, 48000, 2048);
        
        // Thread C: Visualizer (displays frequency spectrum)
        auto visualizer = std::make_unique<Visualizer>(frequency_buffer, 1280, 720);

        // Start all threads
        std::cout << "Starting threads..." << std::endl;
        audio_capture->start();
        std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Give audio capture time to start
        
        fft_processor->start();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        visualizer->start();

        // Run until visualizer stops (user closes window)
        while (visualizer->isRunning()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        // Cleanup
        std::cout << "\nShutting down..." << std::endl;
        visualizer->stop();
        fft_processor->stop();
        audio_capture->stop();

        std::cout << "Cleanup complete" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
