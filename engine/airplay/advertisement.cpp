#include "advertisement.h"
#include <cwchar>

namespace novarix::airplay {

static std::wstring hex(uint64_t value) {
    wchar_t text[24]{};
    swprintf_s(text, L"0x%llX", static_cast<unsigned long long>(value));
    return text;
}

TxtRecord build_txt_record(const ReceiverIdentity& identity) {
    return {
        {L"deviceid", identity.device_id},
        {L"features", hex(kAdvertisedFeatures)},
        {L"flags", hex(kAdvertisedFlags)},
        {L"model", identity.model},
    };
}

size_t utf8_length(std::wstring_view text) {
    size_t total = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        wchar_t c = text[i];
        if (c < 0x80) total += 1;
        else if (c < 0x800) total += 2;
        else if (c >= 0xD800 && c <= 0xDBFF && i + 1 < text.size() && text[i + 1] >= 0xDC00 && text[i + 1] <= 0xDFFF) {
            total += 4;
            ++i;
        } else total += 3;
    }
    return total;
}

bool is_valid_instance_name(std::wstring_view name) {
    if (name.empty() || utf8_length(name) > 63) return false;
    for (wchar_t c : name)
        if (c < 0x20 || c == 0x7F || c == L'.' || c == L'\\') return false;
    if (name.front() == L' ' || name.back() == L' ') return false;
    return true;
}

bool txt_record_is_valid(const TxtRecord& record) {
    size_t total = 0;
    for (const auto& [key, value] : record) {
        if (key.empty() || key.find(L'=') != std::wstring::npos) return false;
        size_t entry = utf8_length(key) + 1 + utf8_length(value);
        if (entry > 255) return false;
        total += entry + 1;
    }
    return total <= 1300;
}

}
