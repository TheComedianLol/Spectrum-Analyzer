#include "fft_processor.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <fftw3.h>

FFTProcessor::FFTProcessor(std::shared_ptr<AudioBuffer> audio_buf,
                           std::shared_ptr<FrequencyBuffer> freq_buf,
                           int sample_rate,
                           size_t fft_size)
    : audio_buf_(audio_buf), freq_buf_(freq_buf), sample_rate_(sample_rate),
      fft_size_(fft_size), is_running_(false), should_stop_(false),
      fft_input_(fft_size, 0.0f) {
}

FFTProcessor::~FFTProcessor() {
    stop();
}

void FFTProcessor::start() {
    if (is_running_) return;
    
    should_stop_ = false;
    is_running_ = true;
    processing_thread_ = std::make_unique<std::thread>(&FFTProcessor::processingThreadFunc, this);
}

void FFTProcessor::stop() {
    if (!is_running_) return;
    
    should_stop_ = true;
    if (processing_thread_ && processing_thread_->joinable()) {
        processing_thread_->join();
    }
    is_running_ = false;
}

void FFTProcessor::applyHammingWindow(std::vector<float>& samples) {
    for (size_t i = 0; i < samples.size(); ++i) {
        float window = 0.54f - 0.46f * std::cos(2.0f * M_PI * i / (samples.size() - 1));
        samples[i] *= window;
    }
}

void FFTProcessor::smoothFrequencies(std::vector<float>& frequencies) {
    // Simple exponential moving average for smoother visualization
    static std::vector<float> prev_frequencies;
    
    if (prev_frequencies.size() != frequencies.size()) {
        prev_frequencies = frequencies;
        return;
    }
    
    const float alpha = 0.7f; // Smoothing factor
    for (size_t i = 0; i < frequencies.size(); ++i) {
        frequencies[i] = alpha * frequencies[i] + (1.0f - alpha) * prev_frequencies[i];
    }
    
    prev_frequencies = frequencies;
}

void FFTProcessor::computeFFT(const std::vector<float>& time_samples) {
    // Allocate complex output buffer for real-to-complex FFT
    std::vector<fftwf_complex> complex_output(fft_size_ / 2 + 1);
    
    // Create FFTW plan for real-to-complex FFT
    fftwf_plan plan = fftwf_plan_dft_r2c_1d(
        fft_size_, 
        (float*)time_samples.data(),
        complex_output.data(),
        FFTW_ESTIMATE
    );

    // Execute FFT
    fftwf_execute(plan);
    fftwf_destroy_plan(plan);

    // Convert complex output to magnitude spectrum (at least 128 bands)
    std::vector<float> magnitude_spectrum(fft_size_ / 2 + 1);
    
    for (size_t i = 0; i < magnitude_spectrum.size(); ++i) {
        float real = complex_output[i][0];
        float imag = complex_output[i][1];
        float magnitude = std::sqrt(real * real + imag * imag);
        
        // Convert to dB scale (with floor to avoid log(0))
        magnitude_spectrum[i] = 20.0f * std::log10(magnitude + 1e-10f);
    }

    // Normalize to 0-1 range
    float min_val = *std::min_element(magnitude_spectrum.begin(), magnitude_spectrum.end());
    float max_val = *std::max_element(magnitude_spectrum.begin(), magnitude_spectrum.end());
    float range = max_val - min_val + 1e-10f;

    for (auto& val : magnitude_spectrum) {
        val = (val - min_val) / range;
        val = std::max(0.0f, std::min(1.0f, val)); // Clamp to [0, 1]
    }

    // Apply smoothing
    smoothFrequencies(magnitude_spectrum);

    // Write to frequency buffer
    freq_buf_->write(magnitude_spectrum);
}

void FFTProcessor::processingThreadFunc() {
    std::cout << "FFT processing started with FFT size: " << fft_size_ << std::endl;
    
    std::vector<float> audio_samples;
    
    while (!should_stop_) {
        // Read audio samples from buffer
        if (audio_buf_->read(audio_samples, fft_size_)) {
            // Apply window function
            applyHammingWindow(audio_samples);
            
            // Compute FFT
            computeFFT(audio_samples);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    
    is_running_ = false;
}
