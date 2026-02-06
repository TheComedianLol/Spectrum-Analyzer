#pragma once

#include "audio_buffer.h"
#include "frequency_buffer.h"
#include <memory>
#include <thread>
#include <atomic>
#include <vector>

/**
 * Thread B: Processes audio samples with FFT
 * Reads from AudioBuffer, computes FFT, writes to FrequencyBuffer
 * Outputs at least 128 frequency bands
 */
class FFTProcessor {
public:
    FFTProcessor(std::shared_ptr<AudioBuffer> audio_buf, 
                 std::shared_ptr<FrequencyBuffer> freq_buf,
                 int sample_rate = 48000,
                 size_t fft_size = 2048);
    ~FFTProcessor();

    /**
     * Start FFT processing in a separate thread
     */
    void start();

    /**
     * Stop FFT processing
     */
    void stop();

    /**
     * Check if processing is running
     */
    bool isRunning() const { return is_running_; }

    size_t getFFTSize() const { return fft_size_; }
    int getSampleRate() const { return sample_rate_; }

private:
    void processingThreadFunc();
    void computeFFT(const std::vector<float>& time_samples);
    void applyHammingWindow(std::vector<float>& samples);
    void smoothFrequencies(std::vector<float>& frequencies);

    std::shared_ptr<AudioBuffer> audio_buf_;
    std::shared_ptr<FrequencyBuffer> freq_buf_;
    int sample_rate_;
    size_t fft_size_;
    std::unique_ptr<std::thread> processing_thread_;
    std::atomic<bool> is_running_;
    std::atomic<bool> should_stop_;
    
    // FFT input buffer
    std::vector<float> fft_input_;
};
