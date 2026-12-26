#include "d3d11_renderer.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace novarix::rendering {

struct D3D11Renderer::Impl {
    bool initialized = false;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain1> swap_chain;
    ComPtr<ID3D11RenderTargetView> rtv;
};

static bool create_rtv(D3D11Renderer::Impl& impl) {
    impl.rtv.Reset();
    ComPtr<ID3D11Texture2D> back_buffer;
    if (FAILED(impl.swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer)))) return false;
    return SUCCEEDED(impl.device->CreateRenderTargetView(back_buffer.Get(), nullptr, &impl.rtv));
}

D3D11Renderer::D3D11Renderer() : impl_(std::make_unique<Impl>()) {}

D3D11Renderer::~D3D11Renderer() { shutdown(); }

bool D3D11Renderer::initialize(void* hwnd, uint32_t width, uint32_t height) {
    shutdown();
    if (!hwnd || width == 0 || height == 0) return false;

    D3D_FEATURE_LEVEL level{};
    if (FAILED(D3D11CreateDevice(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr, 0, D3D11_SDK_VERSION, &impl_->device, &level, &impl_->context))) {
        return false;
    }

    ComPtr<IDXGIDevice> dxgi_device;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    if (FAILED(impl_->device.As(&dxgi_device)) ||
        FAILED(dxgi_device->GetAdapter(&adapter)) ||
        FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) {
        shutdown();
        return false;
    }

    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = width;
    desc.Height = height;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    if (FAILED(factory->CreateSwapChainForHwnd(
            impl_->device.Get(), static_cast<HWND>(hwnd), &desc, nullptr, nullptr, &impl_->swap_chain))) {
        shutdown();
        return false;
    }

    if (!create_rtv(*impl_)) {
        shutdown();
        return false;
    }

    impl_->initialized = true;
    return true;
}

bool D3D11Renderer::resize(uint32_t width, uint32_t height) {
    if (!impl_->initialized || width == 0 || height == 0) return false;
    impl_->rtv.Reset();
    if (FAILED(impl_->swap_chain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0))) return false;
    return create_rtv(*impl_);
}

bool D3D11Renderer::present_clear(float r, float g, float b, float a) {
    if (!impl_->initialized) return false;
    const float color[4] = {r, g, b, a};
    impl_->context->OMSetRenderTargets(1, impl_->rtv.GetAddressOf(), nullptr);
    impl_->context->ClearRenderTargetView(impl_->rtv.Get(), color);
    return SUCCEEDED(impl_->swap_chain->Present(1, 0));
}

void D3D11Renderer::shutdown() {
    impl_->rtv.Reset();
    impl_->swap_chain.Reset();
    impl_->context.Reset();
    impl_->device.Reset();
    impl_->initialized = false;
}

bool D3D11Renderer::is_initialized() const { return impl_->initialized; }

}
