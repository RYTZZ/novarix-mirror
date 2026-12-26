#include "mdns_advertiser.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windns.h>
#include <atomic>
#include <chrono>
#include <thread>

namespace novarix::discovery {

struct MdnsAdvertiser::Impl {
    DNS_SERVICE_REGISTER_REQUEST request{};
    PDNS_SERVICE_INSTANCE instance = nullptr;
    std::atomic<AdvertiserState> state{AdvertiserState::Idle};
    std::atomic<uint32_t> status{0};
    std::atomic<bool> stopping{false};
    std::atomic<int> pending{0};
    std::wstring full_name;
    std::wstring host;
};

static VOID WINAPI on_registration(DWORD status, PVOID context, PDNS_SERVICE_INSTANCE instance) {
    auto* impl = static_cast<MdnsAdvertiser::Impl*>(context);
    if (instance) DnsServiceFreeInstance(instance);
    if (!impl->stopping.load()) {
        impl->status = status;
        impl->state = status == ERROR_SUCCESS ? AdvertiserState::Registered : AdvertiserState::Failed;
    }
    impl->pending.fetch_sub(1);
}

MdnsAdvertiser::MdnsAdvertiser() : impl_(std::make_unique<Impl>()) {}

MdnsAdvertiser::~MdnsAdvertiser() { stop(); }

uint32_t MdnsAdvertiser::start(const ServiceSpec& spec) {
    stop();
    impl_->full_name = spec.instance_name + L"." + spec.service_type + L".local";
    impl_->host = spec.host_name;
    std::vector<PCWSTR> keys;
    std::vector<PCWSTR> values;
    for (const auto& kv : spec.txt) {
        keys.push_back(kv.first.c_str());
        values.push_back(kv.second.c_str());
    }
    IP4_ADDRESS ip = spec.ipv4_address;
    impl_->instance = DnsServiceConstructInstance(
        impl_->full_name.c_str(), impl_->host.c_str(), spec.ipv4_address ? &ip : nullptr, nullptr,
        spec.port, 0, 0, static_cast<DWORD>(keys.size()), keys.data(), values.data());
    if (!impl_->instance) {
        impl_->state = AdvertiserState::Failed;
        impl_->status = ERROR_OUTOFMEMORY;
        return ERROR_OUTOFMEMORY;
    }
    impl_->request = {};
    impl_->request.Version = DNS_QUERY_REQUEST_VERSION1;
    impl_->request.InterfaceIndex = spec.interface_index;
    impl_->request.pServiceInstance = impl_->instance;
    impl_->request.pRegisterCompletionCallback = on_registration;
    impl_->request.pQueryContext = impl_.get();
    impl_->stopping = false;
    impl_->status = 0;
    impl_->state = AdvertiserState::Registering;
    impl_->pending = 1;
    DWORD result = DnsServiceRegister(&impl_->request, nullptr);
    if (result != DNS_REQUEST_PENDING) {
        impl_->pending = 0;
        DnsServiceFreeInstance(impl_->instance);
        impl_->instance = nullptr;
        impl_->state = AdvertiserState::Failed;
        impl_->status = result;
        return result;
    }
    return ERROR_SUCCESS;
}

void MdnsAdvertiser::stop() {
    if (!impl_ || !impl_->instance) return;
    impl_->stopping = true;
    if (impl_->state.load() != AdvertiserState::Failed) {
        impl_->pending.fetch_add(1);
        DWORD result = DnsServiceDeRegister(&impl_->request, nullptr);
        if (result != DNS_REQUEST_PENDING) impl_->pending.fetch_sub(1);
    }
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (impl_->pending.load() > 0 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    if (impl_->pending.load() > 0) {
        (void)impl_.release();
        impl_ = std::make_unique<Impl>();
        return;
    }
    DnsServiceFreeInstance(impl_->instance);
    impl_->instance = nullptr;
    impl_->state = AdvertiserState::Idle;
    impl_->stopping = false;
}

AdvertiserState MdnsAdvertiser::state() const { return impl_->state.load(); }

uint32_t MdnsAdvertiser::last_status() const { return impl_->status.load(); }

}
