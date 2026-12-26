#pragma once
#include <cstdint>
#include <memory>

namespace novarix::rendering {

class D3D11Renderer {
public:
    struct Impl;
    D3D11Renderer();
    ~D3D11Renderer();
    D3D11Renderer(const D3D11Renderer&) = delete;
    D3D11Renderer& operator=(const D3D11Renderer&) = delete;

    bool initialize(void* hwnd, uint32_t width, uint32_t height);
    bool resize(uint32_t width, uint32_t height);
    bool present_clear(float r, float g, float b, float a);
    void shutdown();
    bool is_initialized() const;

private:
    std::unique_ptr<Impl> impl_;
};

}
