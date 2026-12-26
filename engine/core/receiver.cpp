#include "receiver.h"
#include "../airplay/advertisement.h"
#include "../platform/windows/network_interfaces.h"

namespace novarix::core {

nm_result Receiver::fail(const std::string& message, nm_result code) {
    failed_ = true;
    log_(NM_LOG_ERROR, message);
    return code;
}

nm_result Receiver::start(const std::wstring& name, uint32_t interface_index, uint16_t port) {
    if (running_) return NM_ALREADY_RUNNING;
    failed_ = false;
    failure_reported_ = false;
    if (!airplay::is_valid_instance_name(name))
        return fail("Receiver name must be 1 to 63 bytes, without dots, backslashes, control characters or surrounding spaces.", NM_INVALID_ARGUMENT);
    auto adapter = platform::select_adapter(platform::enumerate_adapters(), interface_index);
    if (!adapter)
        return fail(interface_index ? "The selected network interface is not connected or has no IPv4 address." : "No connected network interface with an IPv4 address and hardware address was found.", NM_NETWORK_ERROR);
    if (!adapter->has_mac)
        return fail("The selected network interface has no hardware address, which is required for the receiver identity.", NM_NETWORK_ERROR);
    uint32_t listen_error = listener_.start(adapter->ipv4, port, [this](const std::string& peer) {
        attempts_.fetch_add(1);
        log_(NM_LOG_WARN, "Connection from " + peer + " was closed because AirPlay sessions are not implemented in this version.");
    });
    if (listen_error != 0)
        return fail("Could not listen on TCP port " + std::to_string(port) + " (Winsock error " + std::to_string(listen_error) + "). Another application may be using it.", NM_NETWORK_ERROR);
    discovery::ServiceSpec spec;
    spec.instance_name = name;
    spec.service_type = airplay::kServiceType;
    spec.host_name = platform::local_host_name();
    spec.interface_index = adapter->index;
    spec.ipv4_address = adapter->ipv4;
    spec.port = listener_.port();
    spec.txt = airplay::build_txt_record({platform::format_mac(adapter->mac), L"NOVARIX,Mirror1"});
    if (!airplay::txt_record_is_valid(spec.txt)) {
        listener_.stop();
        return fail("The service TXT record is invalid.", NM_INTERNAL_ERROR);
    }
    uint32_t status = advertiser_.start(spec);
    if (status != 0) {
        listener_.stop();
        return fail("mDNS registration could not start (error " + std::to_string(status) + ").", NM_NETWORK_ERROR);
    }
    running_ = true;
    log_(NM_LOG_INFO, "Advertising \"" + platform::to_utf8(name) + "\" on " + platform::to_utf8(adapter->name) + ", TCP port " + std::to_string(spec.port) + ".");
    return NM_OK;
}

void Receiver::stop() {
    if (!running_) return;
    advertiser_.stop();
    listener_.stop();
    running_ = false;
    log_(NM_LOG_INFO, "Receiver stopped.");
}

nm_receiver_state Receiver::state() {
    if (!running_) return failed_ ? NM_RECEIVER_FAILED : NM_RECEIVER_STOPPED;
    switch (advertiser_.state()) {
    case discovery::AdvertiserState::Registering:
        return NM_RECEIVER_STARTING;
    case discovery::AdvertiserState::Registered:
        return NM_RECEIVER_ADVERTISING;
    case discovery::AdvertiserState::Failed:
        if (!failure_reported_) {
            failure_reported_ = true;
            log_(NM_LOG_ERROR, "mDNS registration failed (error " + std::to_string(advertiser_.last_status()) + ").");
        }
        return NM_RECEIVER_FAILED;
    default:
        return NM_RECEIVER_STOPPED;
    }
}

}
