#pragma once
#include "video_decoder.h"
#include <memory>

namespace novarix::decoding {

class MfVideoDecoder final : public IVideoDecoder {
public:
    struct Impl;
    MfVideoDecoder();
    ~MfVideoDecoder() override;
    MfVideoDecoder(const MfVideoDecoder&) = delete;
    MfVideoDecoder& operator=(const MfVideoDecoder&) = delete;

    bool initialize(uint32_t width, uint32_t height) override;
    bool decode(const uint8_t* data, size_t size, uint64_t pts_us, std::vector<DecodedFrame>& out_frames) override;
    void shutdown() override;

private:
    std::unique_ptr<Impl> impl_;
};

}
