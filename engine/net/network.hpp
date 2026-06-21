// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "../core/types.hpp"
#include <string>
#include <vector>
#include <functional>

// ---------------------------------------------------------------------------
// Minimal UDP networking
// ---------------------------------------------------------------------------
using SocketHandle = i32;
static constexpr SocketHandle INVALID_SOCKET = -1;

class Network {
public:
    Network();
    ~Network();

    bool init();
    void shutdown();

    SocketHandle create_socket(u16 port = 0);
    void close_socket(SocketHandle sock);

    bool send_to(SocketHandle sock, const void* data, u32 size,
                 const char* addr, u16 port);
    i32 recv_from(SocketHandle sock, void* buffer, u32 max_size,
                  std::string& from_addr, u16& from_port);

    void update();

private:
    bool initialized_{false};
    std::vector<SocketHandle> sockets_;
};
