#include "tcp_listener.h"
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

namespace novarix::networking {

TcpListener::~TcpListener() { stop(); }

uint32_t TcpListener::start(uint32_t bind_ipv4, uint16_t port, ConnectionHandler handler) {
    if (running_) return WSAEALREADY;
    WSADATA data{};
    int startup = WSAStartup(MAKEWORD(2, 2), &data);
    if (startup != 0) return static_cast<uint32_t>(startup);
    wsa_started_ = true;
    SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        uint32_t error = static_cast<uint32_t>(WSAGetLastError());
        stop();
        return error;
    }
    BOOL exclusive = TRUE;
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&exclusive), sizeof(exclusive));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.S_un.S_addr = bind_ipv4;
    if (::bind(s, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR || ::listen(s, 8) == SOCKET_ERROR) {
        uint32_t error = static_cast<uint32_t>(WSAGetLastError());
        closesocket(s);
        stop();
        return error;
    }
    sockaddr_in bound{};
    int length = sizeof(bound);
    getsockname(s, reinterpret_cast<sockaddr*>(&bound), &length);
    port_ = ntohs(bound.sin_port);
    socket_ = static_cast<uintptr_t>(s);
    stop_requested_ = false;
    running_ = true;
    thread_ = std::thread([this, handler = std::move(handler)]() mutable { run(std::move(handler)); });
    return 0;
}

void TcpListener::run(ConnectionHandler handler) {
    SOCKET s = static_cast<SOCKET>(socket_);
    while (!stop_requested_) {
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(s, &read_set);
        timeval timeout{0, 200000};
        int ready = ::select(0, &read_set, nullptr, nullptr, &timeout);
        if (ready == SOCKET_ERROR) break;
        if (ready == 0) continue;
        sockaddr_in peer{};
        int length = sizeof(peer);
        SOCKET client = ::accept(s, reinterpret_cast<sockaddr*>(&peer), &length);
        if (client == INVALID_SOCKET) continue;
        char text[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &peer.sin_addr, text, sizeof(text));
        closesocket(client);
        if (handler) {
            try {
                handler(text);
            } catch (...) {
            }
        }
    }
}

void TcpListener::stop() {
    stop_requested_ = true;
    if (thread_.joinable()) thread_.join();
    if (socket_ != ~static_cast<uintptr_t>(0)) {
        closesocket(static_cast<SOCKET>(socket_));
        socket_ = ~static_cast<uintptr_t>(0);
    }
    if (wsa_started_) {
        WSACleanup();
        wsa_started_ = false;
    }
    running_ = false;
    port_ = 0;
}

}
