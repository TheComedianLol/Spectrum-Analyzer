#pragma once

#include <vector>
#include <mutex>
#include <condition_variable>

/**
 * Thread-safe buffer for frequency data
 * Used by Thread B (FFT processor) and Thread C (visualizer)
 */
class FrequencyBuffer {
public:
    explicit FrequencyBuffer(size_t num_bands = 128) 
        : num_bands_(num_bands), frequencies_(num_bands, 0.0f) {}

    /**
     * Write frequency data to buffer (Thread B)
     */
    void write(const std::vector<float>& data) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        // Take only up to num_bands frequencies
        size_t count = std::min(data.size(), (size_t)num_bands_);
        std::copy(data.begin(), data.begin() + count, frequencies_.begin());
        
        cond_var_.notify_one();
    }

    /**
     * Read frequency data from buffer (Thread C)
     * Returns true if new data is available
     */
    bool read(std::vector<float>& out) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        // Wait for updated frequency data with timeout
        if (cond_var_.wait_for(lock, std::chrono::milliseconds(50))) {
            out = frequencies_;
            return true;
        }
        
        return false;
    }

    /**
     * Non-blocking read of current frequency data
     */
    std::vector<float> getLatest() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return frequencies_;
    }

    size_t getNumBands() const {
        return num_bands_;
    }

private:
    size_t num_bands_;
    std::vector<float> frequencies_;
    mutable std::mutex mutex_;
    std::condition_variable cond_var_;
};
