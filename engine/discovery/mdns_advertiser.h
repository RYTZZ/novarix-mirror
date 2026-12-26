#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace novarix::discovery {

struct ServiceSpec {
    std::wstring instance_name;
    std::wstring service_type;
    std::wstring host_name;
    uint32_t interface_index = 0;
    uint32_t ipv4_address = 0;
    uint16_t port = 0;
    std::vector<std::pair<std::wstring, std::wstring>> txt;
};

enum class AdvertiserState { Idle, Registering, Registered, Failed };

class MdnsAdvertiser {
public:
    struct Impl;
    MdnsAdvertiser();
    ~MdnsAdvertiser();
    MdnsAdvertiser(const MdnsAdvertiser&) = delete;
    MdnsAdvertiser& operator=(const MdnsAdvertiser&) = delete;
    uint32_t start(const ServiceSpec& spec);
    void stop();
    AdvertiserState state() const;
    uint32_t last_status() const;

private:
    std::unique_ptr<Impl> impl_;
};

}
