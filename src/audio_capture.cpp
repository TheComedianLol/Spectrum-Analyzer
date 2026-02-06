#include "audio_capture.h"
#include <iostream>
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>

// WASAPI-related constants
const CLSID CLSID_MMDeviceEnumerator = __uuidof(MMDeviceEnumerator);
const IID IID_IMMDeviceEnumerator = __uuidof(IMMDeviceEnumerator);
const IID IID_IAudioClient = __uuidof(IAudioClient);
const IID IID_IAudioCaptureClient = __uuidof(IAudioCaptureClient);

AudioCapture::AudioCapture(std::shared_ptr<AudioBuffer> buffer, int sample_rate)
    : buffer_(buffer), sample_rate_(sample_rate), is_running_(false), should_stop_(false) {
}

AudioCapture::~AudioCapture() {
    stop();
}

void AudioCapture::start() {
    if (is_running_) return;
    
    should_stop_ = false;
    is_running_ = true;
    capture_thread_ = std::make_unique<std::thread>(&AudioCapture::captureThreadFunc, this);
}

void AudioCapture::stop() {
    if (!is_running_) return;
    
    should_stop_ = true;
    if (capture_thread_ && capture_thread_->joinable()) {
        capture_thread_->join();
    }
    is_running_ = false;
}

void AudioCapture::captureThreadFunc() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        std::cerr << "Failed to initialize COM" << std::endl;
        return;
    }

    try {
        // Create device enumerator
        IMMDeviceEnumerator* device_enum = nullptr;
        hr = CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL, 
                            IID_IMMDeviceEnumerator, (void**)&device_enum);
        if (FAILED(hr)) {
            std::cerr << "Failed to create device enumerator" << std::endl;
            CoUninitialize();
            return;
        }

        // Get default audio output device for loopback capture (system audio)
        // This captures the audio being played by Windows
        IMMDevice* device = nullptr;
        hr = device_enum->GetDefaultAudioEndpoint(eRender, eConsole, &device);
        if (FAILED(hr)) {
            std::cerr << "Failed to get default audio device" << std::endl;
            std::cerr << "Note: Ensure 'Stereo Mix' is enabled in Sound Settings" << std::endl;
            device_enum->Release();
            CoUninitialize();
            return;
        }

        // Activate audio client
        IAudioClient* audio_client = nullptr;
        hr = device->Activate(IID_IAudioClient, CLSCTX_ALL, nullptr, (void**)&audio_client);
        if (FAILED(hr)) {
            std::cerr << "Failed to activate audio client" << std::endl;
            device->Release();
            device_enum->Release();
            CoUninitialize();
            return;
        }

        // Get device format
        WAVEFORMATEX* device_format = nullptr;
        hr = audio_client->GetMixFormat(&device_format);
        if (FAILED(hr)) {
            std::cerr << "Failed to get device format" << std::endl;
            audio_client->Release();
            device->Release();
            device_enum->Release();
            CoUninitialize();
            return;
        }

        // Initialize audio client for rendering device loopback
        hr = audio_client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 10000000, 0, 
                                     device_format, nullptr);
        if (FAILED(hr)) {
            std::cerr << "Failed to initialize audio client" << std::endl;
            std::cerr << "HRESULT: " << std::hex << hr << std::endl;
            CoTaskMemFree(device_format);
            audio_client->Release();
            device->Release();
            device_enum->Release();
            CoUninitialize();
            return;
        }

        // Get capture client
        IAudioCaptureClient* capture_client = nullptr;
        hr = audio_client->GetService(IID_IAudioCaptureClient, (void**)&capture_client);
        if (FAILED(hr)) {
            std::cerr << "Failed to get capture client" << std::endl;
            CoTaskMemFree(device_format);
            audio_client->Release();
            device->Release();
            device_enum->Release();
            CoUninitialize();
            return;
        }

        // Start capture
        hr = audio_client->Start();
        if (FAILED(hr)) {
            std::cerr << "Failed to start audio client" << std::endl;
            capture_client->Release();
            CoTaskMemFree(device_format);
            audio_client->Release();
            device->Release();
            device_enum->Release();
            CoUninitialize();
            return;
        }

        std::cout << "Audio capture started at " << device_format->nSamplesPerSec << " Hz" << std::endl;
        std::cout << "Channels: " << device_format->nChannels << std::endl;
        std::cout << "Bits per sample: " << device_format->wBitsPerSample << std::endl;

        // Capture loop
        while (!should_stop_) {
            UINT32 packet_length = 0;
            hr = capture_client->GetNextPacketSize(&packet_length);
            if (FAILED(hr)) {
                break;
            }

            if (packet_length == 0) {
                Sleep(10);
                continue;
            }

            BYTE* data = nullptr;
            UINT32 num_frames = 0;
            DWORD flags = 0;

            hr = capture_client->GetBuffer(&data, &num_frames, &flags, nullptr, nullptr);
            if (FAILED(hr)) {
                break;
            }

            if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT) && data) {
                // Assume 32-bit float format from WASAPI
                float* float_data = (float*)data;
                UINT32 samples_to_write = num_frames * device_format->nChannels;
                
                // Mix channels to mono if needed
                std::vector<float> mono_samples(num_frames);
                for (UINT32 i = 0; i < num_frames; ++i) {
                    float sample = 0.0f;
                    for (UINT16 ch = 0; ch < device_format->nChannels; ++ch) {
                        sample += float_data[i * device_format->nChannels + ch];
                    }
                    mono_samples[i] = sample / device_format->nChannels;
                }
                
                buffer_->write(mono_samples.data(), mono_samples.size());
            }

            capture_client->ReleaseBuffer(num_frames);
        }

        // Cleanup
        audio_client->Stop();
        capture_client->Release();
        CoTaskMemFree(device_format);
        audio_client->Release();
        device->Release();
        device_enum->Release();

    } catch (const std::exception& e) {
        std::cerr << "Audio capture exception: " << e.what() << std::endl;
    }

    CoUninitialize();
    is_running_ = false;
}
