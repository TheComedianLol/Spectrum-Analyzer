#pragma once

#include "audio_buffer.h"
#include <memory>
#include <thread>
#include <atomic>

/**
 * Thread A: Captures audio from system (Windows WASAPI)
 * Reads audio samples at 48 kHz and writes to AudioBuffer
 */
class AudioCapture {
public:
    AudioCapture(std::shared_ptr<AudioBuffer> buffer, int sample_rate = 48000);
    ~AudioCapture();

    /**
     * Start audio capture in a separate thread
     */
    void start();

    /**
     * Stop audio capture
     */
    void stop();

    /**
     * Check if capture is running
     */
    bool isRunning() const { return is_running_; }

    int getSampleRate() const { return sample_rate_; }

private:
    void captureThreadFunc();
    
    std::shared_ptr<AudioBuffer> buffer_;
    int sample_rate_;
    std::unique_ptr<std::thread> capture_thread_;
    std::atomic<bool> is_running_;
    std::atomic<bool> should_stop_;
};
