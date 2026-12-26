#pragma once
#include "novarix_engine.h"
#include "../discovery/mdns_advertiser.h"
#include "../networking/tcp_listener.h"
#include <atomic>
#include <functional>
#include <string>

namespace novarix::core {

class Receiver {
public:
    using LogFn = std::function<void(nm_log_level, const std::string&)>;
    explicit Receiver(LogFn log) : log_(std::move(log)) {}
    ~Receiver() { stop(); }
    Receiver(const Receiver&) = delete;
    Receiver& operator=(const Receiver&) = delete;
    nm_result start(const std::wstring& name, uint32_t interface_index, uint16_t port);
    void stop();
    nm_receiver_state state();
    uint32_t connection_attempts() const { return attempts_.load(); }
    uint16_t port() const { return listener_.port(); }

private:
    nm_result fail(const std::string& message, nm_result code);
    LogFn log_;
    discovery::MdnsAdvertiser advertiser_;
    networking::TcpListener listener_;
    std::atomic<uint32_t> attempts_{0};
    bool running_ = false;
    bool failed_ = false;
    bool failure_reported_ = false;
};

}
