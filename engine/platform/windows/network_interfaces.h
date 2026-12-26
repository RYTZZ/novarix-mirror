#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace novarix::platform {

struct AdapterInfo {
    uint32_t index = 0;
    std::wstring name;
    std::array<uint8_t, 6> mac{};
    bool has_mac = false;
    uint32_t ipv4 = 0;
    bool has_gateway = false;
};

std::vector<AdapterInfo> enumerate_adapters();
std::optional<AdapterInfo> select_adapter(const std::vector<AdapterInfo>& adapters, uint32_t requested_index);
std::wstring format_mac(const std::array<uint8_t, 6>& mac);
std::wstring local_host_name();
std::string to_utf8(const std::wstring& text);

}
