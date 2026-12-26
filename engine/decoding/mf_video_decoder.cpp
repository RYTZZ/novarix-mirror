#include "mf_video_decoder.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mftransform.h>
#include <wmcodecdsp.h>
#include <wrl/client.h>
#include <cstring>

using Microsoft::WRL::ComPtr;

namespace novarix::decoding {

struct MfVideoDecoder::Impl {
    bool mf_started = false;
    bool initialized = false;
    uint32_t width = 0;
    uint32_t height = 0;
    ComPtr<IMFTransform> transform;
};

MfVideoDecoder::MfVideoDecoder() : impl_(std::make_unique<Impl>()) {}

MfVideoDecoder::~MfVideoDecoder() { shutdown(); }

bool MfVideoDecoder::initialize(uint32_t width, uint32_t height) {
    shutdown();
    if (width == 0 || height == 0) return false;
    if (FAILED(MFStartup(MF_VERSION))) return false;
    impl_->mf_started = true;

    if (FAILED(CoCreateInstance(CLSID_CMSH264DecoderMFT, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&impl_->transform)))) {
        shutdown();
        return false;
    }

    ComPtr<IMFMediaType> input_type;
    if (FAILED(MFCreateMediaType(&input_type))) {
        shutdown();
        return false;
    }
    input_type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    input_type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    MFSetAttributeSize(input_type.Get(), MF_MT_FRAME_SIZE, width, height);
    if (FAILED(impl_->transform->SetInputType(0, input_type.Get(), 0))) {
        shutdown();
        return false;
    }

    ComPtr<IMFMediaType> output_type;
    for (DWORD i = 0; SUCCEEDED(impl_->transform->GetOutputAvailableType(0, i, &output_type)); ++i) {
        GUID subtype{};
        if (SUCCEEDED(output_type->GetGUID(MF_MT_SUBTYPE, &subtype)) && subtype == MFVideoFormat_NV12) {
            if (SUCCEEDED(impl_->transform->SetOutputType(0, output_type.Get(), 0))) {
                impl_->width = width;
                impl_->height = height;
                impl_->initialized = true;
                impl_->transform->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
                return true;
            }
        }
        output_type.Reset();
    }

    shutdown();
    return false;
}

bool MfVideoDecoder::decode(const uint8_t* data, size_t size, uint64_t pts_us, std::vector<DecodedFrame>& out_frames) {
    if (!impl_->initialized || !data || size == 0) return false;

    ComPtr<IMFSample> sample;
    ComPtr<IMFMediaBuffer> buffer;
    if (FAILED(MFCreateSample(&sample)) || FAILED(MFCreateMemoryBuffer(static_cast<DWORD>(size), &buffer))) return false;

    BYTE* dst = nullptr;
    if (FAILED(buffer->Lock(&dst, nullptr, nullptr))) return false;
    std::memcpy(dst, data, size);
    buffer->Unlock();
    buffer->SetCurrentLength(static_cast<DWORD>(size));
    sample->AddBuffer(buffer.Get());
    sample->SetSampleTime(static_cast<LONGLONG>(pts_us * 10));

    if (FAILED(impl_->transform->ProcessInput(0, sample.Get(), 0))) return false;

    while (true) {
        MFT_OUTPUT_STREAM_INFO stream_info{};
        if (FAILED(impl_->transform->GetOutputStreamInfo(0, &stream_info))) break;

        ComPtr<IMFSample> out_sample;
        ComPtr<IMFMediaBuffer> out_buffer;
        if (FAILED(MFCreateSample(&out_sample)) || FAILED(MFCreateMemoryBuffer(stream_info.cbSize, &out_buffer))) break;
        out_sample->AddBuffer(out_buffer.Get());

        MFT_OUTPUT_DATA_BUFFER output_data{};
        output_data.pSample = out_sample.Get();
        DWORD status = 0;
        HRESULT hr = impl_->transform->ProcessOutput(0, 1, &output_data, &status);
        if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT) break;
        if (hr == MF_E_TRANSFORM_STREAM_CHANGE) {
            ComPtr<IMFMediaType> new_type;
            for (DWORD i = 0; SUCCEEDED(impl_->transform->GetOutputAvailableType(0, i, &new_type)); ++i) {
                GUID subtype{};
                if (SUCCEEDED(new_type->GetGUID(MF_MT_SUBTYPE, &subtype)) && subtype == MFVideoFormat_NV12) {
                    impl_->transform->SetOutputType(0, new_type.Get(), 0);
                    MFGetAttributeSize(new_type.Get(), MF_MT_FRAME_SIZE, &impl_->width, &impl_->height);
                    break;
                }
                new_type.Reset();
            }
            continue;
        }
        if (FAILED(hr)) break;

        ComPtr<IMFMediaBuffer> contig;
        if (SUCCEEDED(out_sample->ConvertToContiguousBuffer(&contig))) {
            BYTE* src = nullptr;
            DWORD len = 0;
            if (SUCCEEDED(contig->Lock(&src, nullptr, &len))) {
                DecodedFrame frame;
                frame.width = impl_->width;
                frame.height = impl_->height;
                frame.pts_us = pts_us;
                frame.nv12_data.assign(src, src + len);
                contig->Unlock();
                out_frames.push_back(std::move(frame));
            }
        }
    }
    return true;
}

void MfVideoDecoder::shutdown() {
    if (impl_->transform) {
        impl_->transform->ProcessMessage(MFT_MESSAGE_NOTIFY_END_OF_STREAM, 0);
        impl_->transform.Reset();
    }
    if (impl_->mf_started) {
        MFShutdown();
        impl_->mf_started = false;
    }
    impl_->initialized = false;
    impl_->width = 0;
    impl_->height = 0;
}

}
