#include "visualizer.h"
#include <iostream>
#include <cmath>
#include <algorithm>

Visualizer::Visualizer(std::shared_ptr<FrequencyBuffer> freq_buf,
                       int window_width,
                       int window_height)
    : freq_buf_(freq_buf), window_width_(window_width), window_height_(window_height),
      is_running_(false), should_stop_(false), window_(nullptr), renderer_(nullptr) {
}

Visualizer::~Visualizer() {
    stop();
    
    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
    }
    if (window_) {
        SDL_DestroyWindow(window_);
    }
    SDL_Quit();
}

SDL_Color Visualizer::getColorForFrequency(float normalized_value, size_t index, size_t total) {
    // Color gradient from red (high freq) to blue (low freq)
    // Higher index = lower frequency = more blue
    float position = static_cast<float>(index) / static_cast<float>(total);
    
    // Combine frequency value with position for richer colors
    float hue = position; // 0 = red, 1 = blue
    float brightness = normalized_value;
    
    // Simple HSV to RGB conversion
    float h = hue * 360.0f;
    float s = 1.0f;
    float v = brightness;
    
    float c = v * s;
    float x = c * (1.0f - std::abs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    
    float r = 0, g = 0, b = 0;
    
    if (h < 60) { r = c; g = x; b = 0; }
    else if (h < 120) { r = x; g = c; b = 0; }
    else if (h < 180) { r = 0; g = c; b = x; }
    else if (h < 240) { r = 0; g = x; b = c; }
    else if (h < 300) { r = x; g = 0; b = c; }
    else { r = c; g = 0; b = x; }
    
    return SDL_Color{
        static_cast<Uint8>((r + m) * 255),
        static_cast<Uint8>((g + m) * 255),
        static_cast<Uint8>((b + m) * 255),
        255
    };
}

void Visualizer::drawBars(const std::vector<float>& frequencies) {
    int num_bars = static_cast<int>(std::min(static_cast<size_t>(128), frequencies.size()));
    float bar_width = static_cast<float>(window_width_) / num_bars;
    
    for (int i = 0; i < num_bars; ++i) {
        float magnitude = frequencies[i];
        magnitude = std::max(0.0f, std::min(1.0f, magnitude));
        
        float bar_height = magnitude * window_height_ * 0.9f;
        
        SDL_Rect bar_rect{
            static_cast<int>(i * bar_width),
            static_cast<int>(window_height_ - bar_height),
            static_cast<int>(bar_width) - 1,
            static_cast<int>(bar_height)
        };
        
        SDL_Color color = getColorForFrequency(magnitude, i, num_bars);
        SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer_, &bar_rect);
    }
}

void Visualizer::drawWaveform(const std::vector<float>& frequencies) {
    // Draw a waveform representation on top
    int num_points = static_cast<int>(frequencies.size());
    float x_scale = static_cast<float>(window_width_) / num_points;
    float center_y = window_height_ / 2.0f;
    
    for (int i = 0; i < num_points - 1; ++i) {
        float magnitude1 = frequencies[i];
        float magnitude2 = frequencies[i + 1];
        
        magnitude1 = std::max(0.0f, std::min(1.0f, magnitude1));
        magnitude2 = std::max(0.0f, std::min(1.0f, magnitude2));
        
        int x1 = static_cast<int>(i * x_scale);
        int y1 = static_cast<int>(center_y - magnitude1 * 100);
        int x2 = static_cast<int>((i + 1) * x_scale);
        int y2 = static_cast<int>(center_y - magnitude2 * 100);
        
        SDL_SetRenderDrawColor(renderer_, 100, 255, 100, 255);
        SDL_RenderDrawLine(renderer_, x1, y1, x2, y2);
    }
}

void Visualizer::renderFrame(const std::vector<float>& frequencies) {
    // Clear screen
    SDL_SetRenderDrawColor(renderer_, 20, 20, 30, 255);
    SDL_RenderClear(renderer_);
    
    if (!frequencies.empty()) {
        drawBars(frequencies);
    }
    
    // Present frame
    SDL_RenderPresent(renderer_);
}

void Visualizer::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                should_stop_ = true;
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    should_stop_ = true;
                }
                break;
        }
    }
}

void Visualizer::visualizationThreadFunc() {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "Failed to initialize SDL: " << SDL_GetError() << std::endl;
        is_running_ = false;
        return;
    }
    
    // Create window
    window_ = SDL_CreateWindow(
        "Audio Spectrum Analyzer",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        window_width_,
        window_height_,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    
    if (!window_) {
        std::cerr << "Failed to create SDL window: " << SDL_GetError() << std::endl;
        SDL_Quit();
        is_running_ = false;
        return;
    }
    
    // Create renderer
    renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        std::cerr << "Failed to create SDL renderer: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window_);
        SDL_Quit();
        is_running_ = false;
        return;
    }
    
    std::cout << "Visualization started" << std::endl;
    
    // Render loop
    while (!should_stop_) {
        handleEvents();
        
        std::vector<float> frequencies = freq_buf_->getLatest();
        if (!frequencies.empty()) {
            renderFrame(frequencies);
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(16)); // ~60 FPS
    }
    
    is_running_ = false;
}

void Visualizer::start() {
    if (is_running_) return;
    
    should_stop_ = false;
    is_running_ = true;
    visualization_thread_ = std::make_unique<std::thread>(&Visualizer::visualizationThreadFunc, this);
}

void Visualizer::stop() {
    if (!is_running_) return;
    
    should_stop_ = true;
    if (visualization_thread_ && visualization_thread_->joinable()) {
        visualization_thread_->join();
    }
    is_running_ = false;
}
