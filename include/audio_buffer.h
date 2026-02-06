#pragma once

#include <vector>
#include <mutex>
#include <condition_variable>
#include <cstring>

/**
 * Thread-safe circular buffer for audio samples
 * Used by Thread A (audio capture) and Thread B (FFT processor)
 */
class AudioBuffer {
public:
    AudioBuffer(size_t capacity = 48000) : capacity_(capacity), buffer_(capacity), write_pos_(0), read_pos_(0), filled_(0) {}

    /**
     * Write audio samples to buffer (Thread A)
     */
    void write(const float* samples, size_t count) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        for (size_t i = 0; i < count; ++i) {
            buffer_[write_pos_] = samples[i];
            write_pos_ = (write_pos_ + 1) % capacity_;
            if (filled_ < capacity_) {
                ++filled_;
            } else {
                read_pos_ = (read_pos_ + 1) % capacity_;
            }
        }
        
        cond_var_.notify_one();
    }

    /**
     * Read audio samples from buffer (Thread B)
     * Blocks if not enough samples available
     */
    bool read(std::vector<float>& out, size_t samples_needed) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        // Wait until we have enough samples
        cond_var_.wait_for(lock, std::chrono::milliseconds(100), 
                          [this, samples_needed] { return filled_ >= samples_needed; });
        
        if (filled_ < samples_needed) {
            return false;
        }

        out.resize(samples_needed);
        for (size_t i = 0; i < samples_needed; ++i) {
            out[i] = buffer_[read_pos_];
            read_pos_ = (read_pos_ + 1) % capacity_;
            --filled_;
        }
        
        return true;
    }

    size_t available() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return filled_;
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        write_pos_ = 0;
        read_pos_ = 0;
        filled_ = 0;
    }

private:
    size_t capacity_;
    std::vector<float> buffer_;
    size_t write_pos_;
    size_t read_pos_;
    size_t filled_;
    mutable std::mutex mutex_;
    std::condition_variable cond_var_;
};
