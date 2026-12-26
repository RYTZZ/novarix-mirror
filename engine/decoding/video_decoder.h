#pragma once
#include <cstdint>
#include <vector>

namespace novarix::decoding {

struct DecodedFrame {
    uint32_t width = 0;
    uint32_t height = 0;
    uint64_t pts_us = 0;
    std::vector<uint8_t> nv12_data;
};

class IVideoDecoder {
public:
    virtual ~IVideoDecoder() = default;
    virtual bool initialize(uint32_t width, uint32_t height) = 0;
    virtual bool decode(const uint8_t* data, size_t size, uint64_t pts_us, std::vector<DecodedFrame>& out_frames) = 0;
    virtual void shutdown() = 0;
};

}
