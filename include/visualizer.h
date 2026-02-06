#pragma once

#include "frequency_buffer.h"
#include <memory>
#include <thread>
#include <atomic>
#include <SDL2/SDL.h>

/**
 * Thread C: Displays spectrum analyzer visualization
 * Reads from FrequencyBuffer and renders in an SDL2 window
 * Uses gradient colors from red (high freq) to blue (low freq)
 */
class Visualizer {
public:
    Visualizer(std::shared_ptr<FrequencyBuffer> freq_buf,
               int window_width = 1280,
               int window_height = 720);
    ~Visualizer();

    /**
     * Start visualization in a separate thread
     */
    void start();

    /**
     * Stop visualization
     */
    void stop();

    /**
     * Check if visualization is running
     */
    bool isRunning() const { return is_running_; }

private:
    void visualizationThreadFunc();
    void renderFrame(const std::vector<float>& frequencies);
    void drawBars(const std::vector<float>& frequencies);
    void drawWaveform(const std::vector<float>& frequencies);
    SDL_Color getColorForFrequency(float normalized_value, size_t index, size_t total);
    void handleEvents();

    std::shared_ptr<FrequencyBuffer> freq_buf_;
    int window_width_;
    int window_height_;
    std::unique_ptr<std::thread> visualization_thread_;
    std::atomic<bool> is_running_;
    std::atomic<bool> should_stop_;
    
    SDL_Window* window_;
    SDL_Renderer* renderer_;
};
