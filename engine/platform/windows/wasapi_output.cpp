#include "wasapi_output.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#include <cstring>

using Microsoft::WRL::ComPtr;

namespace novarix::platform {

struct WasapiOutput::Impl {
    bool com_initialized = false;
    bool initialized = false;
    uint32_t buffer_frames = 0;
    uint32_t frame_bytes = 0;
    ComPtr<IMMDevice> device;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioRenderClient> render_client;
};

WasapiOutput::WasapiOutput() : impl_(std::make_unique<Impl>()) {}

WasapiOutput::~WasapiOutput() { shutdown(); }

bool WasapiOutput::initialize(uint32_t sample_rate, uint16_t channels) {
    shutdown();
    if (sample_rate == 0 || channels == 0) return false;

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) impl_->com_initialized = true;
    else if (hr != RPC_E_CHANGED_MODE) return false;

    ComPtr<IMMDeviceEnumerator> enumerator;
    if (FAILED(CoCreateInstance(
            __uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&enumerator)))) {
        shutdown();
        return false;
    }

    if (FAILED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &impl_->device))) {
        shutdown();
        return false;
    }

    if (FAILED(impl_->device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &impl_->client))) {
        shutdown();
        return false;
    }

    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = channels;
    format.nSamplesPerSec = sample_rate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = static_cast<WORD>(channels * 2);
    format.nAvgBytesPerSec = sample_rate * format.nBlockAlign;

    if (FAILED(impl_->client->Initialize(
            AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
            200000, 0, &format, nullptr))) {
        shutdown();
        return false;
    }

    if (FAILED(impl_->client->GetBufferSize(&impl_->buffer_frames)) ||
        FAILED(impl_->client->GetService(IID_PPV_ARGS(&impl_->render_client))) ||
        FAILED(impl_->client->Start())) {
        shutdown();
        return false;
    }

    impl_->frame_bytes = format.nBlockAlign;
    impl_->initialized = true;
    return true;
}

bool WasapiOutput::write_pcm(const uint8_t* data, size_t bytes) {
    if (!impl_->initialized || !data || bytes == 0 || impl_->frame_bytes == 0) return false;
    uint32_t frames = static_cast<uint32_t>(bytes / impl_->frame_bytes);
    if (frames == 0) return true;

    uint32_t padding = 0;
    if (FAILED(impl_->client->GetCurrentPadding(&padding))) return false;
    uint32_t available = impl_->buffer_frames - padding;
    if (frames > available) frames = available;
    if (frames == 0) return true;

    BYTE* dst = nullptr;
    if (FAILED(impl_->render_client->GetBuffer(frames, &dst))) return false;
    std::memcpy(dst, data, static_cast<size_t>(frames) * impl_->frame_bytes);
    return SUCCEEDED(impl_->render_client->ReleaseBuffer(frames, 0));
}

void WasapiOutput::shutdown() {
    if (impl_->client) impl_->client->Stop();
    impl_->render_client.Reset();
    impl_->client.Reset();
    impl_->device.Reset();
    if (impl_->com_initialized) {
        CoUninitialize();
        impl_->com_initialized = false;
    }
    impl_->initialized = false;
    impl_->buffer_frames = 0;
    impl_->frame_bytes = 0;
}

bool WasapiOutput::is_initialized() const { return impl_->initialized; }

}
