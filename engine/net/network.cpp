// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#include "network.hpp"
#include "../core/logger.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#endif

Network::Network() = default;
Network::~Network() { shutdown(); }

bool Network::init() {
    if (initialized_) return true;

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        LOG_ERROR("WSAStartup failed");
        return false;
    }
#endif

    initialized_ = true;
    LOG_INFO("Network initialized");
    return true;
}

void Network::shutdown() {
    if (!initialized_) return;
    for (auto s : sockets_) close_socket(s);
    sockets_.clear();

#ifdef _WIN32
    WSACleanup();
#endif

    initialized_ = false;
}

SocketHandle Network::create_socket(u16 port) {
    if (!initialized_) return INVALID_SOCKET;

    SocketHandle sock = (SocketHandle)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        LOG_ERROR("socket() failed");
        return INVALID_SOCKET;
    }

    if (port > 0) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
            LOG_ERROR("bind() failed on port %u", port);
            close_socket(sock);
            return INVALID_SOCKET;
        }
    }

    // Non-blocking
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);
#else
    fcntl(sock, F_SETFL, O_NONBLOCK);
#endif

    sockets_.push_back(sock);
    LOG_INFO("Socket created (port=%u, fd=%d)", port, sock);
    return sock;
}

void Network::close_socket(SocketHandle sock) {
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
}

bool Network::send_to(SocketHandle sock, const void* data, u32 size,
                       const char* addr, u16 port) {
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(port);
    inet_pton(AF_INET, addr, &dest.sin_addr);

    int sent = sendto(sock, (const char*)data, size, 0,
                      (sockaddr*)&dest, sizeof(dest));
    return sent == (int)size;
}

i32 Network::recv_from(SocketHandle sock, void* buffer, u32 max_size,
                        std::string& from_addr, u16& from_port) {
    sockaddr_in from{};
#ifdef _WIN32
    int from_len = sizeof(from);
#else
    socklen_t from_len = sizeof(from);
#endif

    i32 received = recvfrom(sock, (char*)buffer, max_size, 0,
                             (sockaddr*)&from, &from_len);
    if (received > 0) {
        char addr_buf[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &from.sin_addr, addr_buf, sizeof(addr_buf));
        from_addr = addr_buf;
        from_port = ntohs(from.sin_port);
    }
    return received;
}

void Network::update() {
    // For future use: pump events
}
