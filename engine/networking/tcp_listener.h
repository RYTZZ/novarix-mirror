#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>

namespace novarix::networking {

class TcpListener {
public:
    using ConnectionHandler = std::function<void(const std::string& peer)>;
    TcpListener() = default;
    ~TcpListener();
    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;
    uint32_t start(uint32_t bind_ipv4, uint16_t port, ConnectionHandler handler);
    void stop();
    uint16_t port() const { return port_.load(); }
    bool running() const { return running_.load(); }

private:
    void run(ConnectionHandler handler);
    uintptr_t socket_ = ~static_cast<uintptr_t>(0);
    bool wsa_started_ = false;
    std::thread thread_;
    std::atomic<bool> stop_requested_{false};
    std::atomic<bool> running_{false};
    std::atomic<uint16_t> port_{0};
};

}
