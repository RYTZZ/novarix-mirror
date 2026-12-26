#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace novarix::airplay {

inline constexpr wchar_t kServiceType[] = L"_airplay._tcp";
inline constexpr uint64_t kAdvertisedFeatures = 0;
inline constexpr uint32_t kAdvertisedFlags = 0;

struct ReceiverIdentity {
    std::wstring device_id;
    std::wstring model;
};

using TxtRecord = std::vector<std::pair<std::wstring, std::wstring>>;

TxtRecord build_txt_record(const ReceiverIdentity& identity);
bool is_valid_instance_name(std::wstring_view name);
bool txt_record_is_valid(const TxtRecord& record);
size_t utf8_length(std::wstring_view text);

}
