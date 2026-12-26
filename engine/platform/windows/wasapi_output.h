#pragma once
#include <cstdint>
#include <memory>

namespace novarix::platform {

class WasapiOutput {
public:
    struct Impl;
    WasapiOutput();
    ~WasapiOutput();
    WasapiOutput(const WasapiOutput&) = delete;
    WasapiOutput& operator=(const WasapiOutput&) = delete;

    bool initialize(uint32_t sample_rate, uint16_t channels);
    bool write_pcm(const uint8_t* data, size_t bytes);
    void shutdown();
    bool is_initialized() const;

private:
    std::unique_ptr<Impl> impl_;
};

}
