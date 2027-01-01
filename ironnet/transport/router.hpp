// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#pragma once

#include <cstdint>

namespace ironnet {

// What a router understands of this (UPnP): asks it to send a port here, and for its public address. Only when the player wants it.
struct RouterPort {
    bool ok = false;
    std::uint32_t public_ip = 0;
    std::uint16_t port = 0;
    void close();
};
RouterPort open_router_port(std::uint32_t local_ip, std::uint16_t port);

}
