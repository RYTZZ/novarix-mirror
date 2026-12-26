#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <thread>
#include "airplay/advertisement.h"
#include "decoding/mf_video_decoder.h"
#include "media/audio_queue.h"
#include "media/video_queue.h"
#include "networking/tcp_listener.h"
#include "platform/windows/network_interfaces.h"
#include "platform/windows/wasapi_output.h"
#include "rendering/d3d11_renderer.h"

using namespace novarix;

TEST(Advertisement, AcceptsTypicalName) { EXPECT_TRUE(airplay::is_valid_instance_name(L"NOVARIX Mirror")); }

TEST(Advertisement, RejectsInvalidNames) {
    EXPECT_FALSE(airplay::is_valid_instance_name(L""));
    EXPECT_FALSE(airplay::is_valid_instance_name(L"bad.name"));
    EXPECT_FALSE(airplay::is_valid_instance_name(L" padded"));
    EXPECT_FALSE(airplay::is_valid_instance_name(L"tab\tname"));
    EXPECT_FALSE(airplay::is_valid_instance_name(std::wstring(64, L'a')));
}

TEST(Advertisement, CountsUtf8Bytes) {
    EXPECT_EQ(airplay::utf8_length(L"abc"), 3u);
    EXPECT_EQ(airplay::utf8_length(L"\u00e9"), 2u);
    EXPECT_EQ(airplay::utf8_length(L"\u4e2d"), 3u);
    EXPECT_EQ(airplay::utf8_length(L"\U0001F600"), 4u);
    EXPECT_FALSE(airplay::is_valid_instance_name(std::wstring(22, L'\u4e2d')));
}

TEST(Advertisement, BuildsHonestTxtRecord) {
    auto txt = airplay::build_txt_record({L"AA:BB:CC:DD:EE:FF", L"NOVARIX,Mirror1"});
    ASSERT_TRUE(airplay::txt_record_is_valid(txt));
    bool found_features = false;
    for (const auto& [key, value] : txt) {
        if (key == L"features") {
            found_features = true;
            EXPECT_EQ(value, L"0x0");
        }
    }
    EXPECT_TRUE(found_features);
}

TEST(Advertisement, RejectsOversizedTxtEntry) {
    airplay::TxtRecord txt{{L"key", std::wstring(300, L'x')}};
    EXPECT_FALSE(airplay::txt_record_is_valid(txt));
    EXPECT_FALSE(airplay::txt_record_is_valid({{L"", L"v"}}));
    EXPECT_FALSE(airplay::txt_record_is_valid({{L"a=b", L"v"}}));
}

TEST(NetworkInterfaces, FormatsMac) {
    EXPECT_EQ(platform::format_mac({0x00, 0x1A, 0x2B, 0x3C, 0x4D, 0xFF}), L"00:1A:2B:3C:4D:FF");
}

TEST(NetworkInterfaces, SelectsRequestedAdapter) {
    std::vector<platform::AdapterInfo> adapters(2);
    adapters[0].index = 4;
    adapters[0].has_mac = true;
    adapters[1].index = 9;
    adapters[1].has_mac = true;
    auto chosen = platform::select_adapter(adapters, 9);
    ASSERT_TRUE(chosen.has_value());
    EXPECT_EQ(chosen->index, 9u);
    EXPECT_FALSE(platform::select_adapter(adapters, 77).has_value());
}

TEST(NetworkInterfaces, AutomaticPrefersGateway) {
    std::vector<platform::AdapterInfo> adapters(2);
    adapters[0].index = 4;
    adapters[0].has_mac = true;
    adapters[1].index = 9;
    adapters[1].has_mac = true;
    adapters[1].has_gateway = true;
    EXPECT_EQ(platform::select_adapter(adapters, 0)->index, 9u);
    EXPECT_FALSE(platform::select_adapter({}, 0).has_value());
}

TEST(TcpListener, AcceptsAndClosesLoopbackConnection) {
    networking::TcpListener listener;
    std::atomic<int> connections{0};
    ASSERT_EQ(listener.start(htonl(INADDR_LOOPBACK), 0, [&](const std::string& peer) {
        EXPECT_EQ(peer, "127.0.0.1");
        connections.fetch_add(1);
    }), 0u);
    ASSERT_NE(listener.port(), 0);

    WSADATA data{};
    ASSERT_EQ(WSAStartup(MAKEWORD(2, 2), &data), 0);
    SOCKET client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(listener.port());
    address.sin_addr.S_un.S_addr = htonl(INADDR_LOOPBACK);
    ASSERT_EQ(connect(client, reinterpret_cast<sockaddr*>(&address), sizeof(address)), 0);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (connections.load() == 0 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    closesocket(client);
    WSACleanup();
    listener.stop();
    EXPECT_EQ(connections.load(), 1);
    EXPECT_FALSE(listener.running());
}

TEST(TcpListener, ReportsPortConflict) {
    networking::TcpListener first;
    networking::TcpListener second;
    ASSERT_EQ(first.start(htonl(INADDR_LOOPBACK), 0, nullptr), 0u);
    EXPECT_NE(second.start(htonl(INADDR_LOOPBACK), first.port(), nullptr), 0u);
    EXPECT_FALSE(second.running());
}

TEST(VideoQueue, DropsOldestWhenFull) {
    media::VideoQueue queue(2);
    EXPECT_TRUE(queue.push({{1}, 100, true}));
    EXPECT_TRUE(queue.push({{2}, 200, false}));
    EXPECT_TRUE(queue.push({{3}, 300, false}));
    EXPECT_EQ(queue.size(), 2u);
    EXPECT_EQ(queue.dropped_count(), 1u);
    auto first = queue.pop();
    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(first->pts_us, 200u);
    queue.close();
    EXPECT_FALSE(queue.push({{4}, 400, false}));
}

TEST(MfVideoDecoder, RejectsZeroDimensions) {
    decoding::MfVideoDecoder decoder;
    EXPECT_FALSE(decoder.initialize(0, 1080));
    EXPECT_FALSE(decoder.initialize(1920, 0));
}

TEST(D3D11Renderer, RejectsNullHwnd) {
    rendering::D3D11Renderer renderer;
    EXPECT_FALSE(renderer.initialize(nullptr, 1280, 720));
    EXPECT_FALSE(renderer.is_initialized());
}

TEST(AudioQueue, DropsOldestWhenFull) {
    media::AudioQueue queue(2);
    EXPECT_TRUE(queue.push({{1, 2}, 100}));
    EXPECT_TRUE(queue.push({{3, 4}, 200}));
    EXPECT_TRUE(queue.push({{5, 6}, 300}));
    EXPECT_EQ(queue.size(), 2u);
    EXPECT_EQ(queue.dropped_count(), 1u);
    auto first = queue.pop();
    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(first->pts_us, 200u);
    queue.close();
    EXPECT_FALSE(queue.push({{7, 8}, 400}));
}

TEST(WasapiOutput, RejectsInvalidFormat) {
    platform::WasapiOutput output;
    EXPECT_FALSE(output.initialize(0, 2));
    EXPECT_FALSE(output.initialize(48000, 0));
    EXPECT_FALSE(output.is_initialized());
}
