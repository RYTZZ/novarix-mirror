#include "network_interfaces.h"
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <cwchar>

namespace novarix::platform {

std::vector<AdapterInfo> enumerate_adapters() {
    std::vector<AdapterInfo> result;
    ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG size = 16384;
    std::vector<unsigned char> buffer;
    ULONG status = ERROR_BUFFER_OVERFLOW;
    for (int attempt = 0; attempt < 3 && status == ERROR_BUFFER_OVERFLOW; ++attempt) {
        buffer.resize(size);
        status = GetAdaptersAddresses(AF_INET, flags, nullptr, reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data()), &size);
    }
    if (status != NO_ERROR) return result;
    for (auto* a = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data()); a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        AdapterInfo info;
        info.index = a->IfIndex;
        info.name = a->FriendlyName ? a->FriendlyName : L"";
        if (a->PhysicalAddressLength == 6) {
            for (size_t i = 0; i < 6; ++i) info.mac[i] = a->PhysicalAddress[i];
            info.has_mac = true;
        }
        for (auto* u = a->FirstUnicastAddress; u; u = u->Next) {
            if (u->Address.lpSockaddr && u->Address.lpSockaddr->sa_family == AF_INET) {
                info.ipv4 = reinterpret_cast<sockaddr_in*>(u->Address.lpSockaddr)->sin_addr.S_un.S_addr;
                break;
            }
        }
        info.has_gateway = a->FirstGatewayAddress != nullptr;
        if (info.ipv4 != 0) result.push_back(info);
    }
    return result;
}

std::optional<AdapterInfo> select_adapter(const std::vector<AdapterInfo>& adapters, uint32_t requested_index) {
    if (requested_index != 0) {
        for (const auto& a : adapters)
            if (a.index == requested_index) return a;
        return std::nullopt;
    }
    for (const auto& a : adapters)
        if (a.has_gateway && a.has_mac) return a;
    for (const auto& a : adapters)
        if (a.has_mac) return a;
    return std::nullopt;
}

std::wstring format_mac(const std::array<uint8_t, 6>& mac) {
    wchar_t text[18]{};
    swprintf_s(text, L"%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return text;
}

std::wstring local_host_name() {
    wchar_t name[256]{};
    DWORD size = 256;
    if (!GetComputerNameExW(ComputerNameDnsHostname, name, &size) || size == 0) return L"novarix-mirror.local";
    return std::wstring(name, size) + L".local";
}

std::string to_utf8(const std::wstring& text) {
    if (text.empty()) return {};
    int length = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (length <= 0) return {};
    std::string out(static_cast<size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), length, nullptr, nullptr);
    return out;
}

}
