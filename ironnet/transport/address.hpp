// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Where somebody is, IPv4 or IPv6.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace ironnet {

struct Address {
    std::uint32_t ip = 0;  // IPv4, a.b.c.d is a << 24 | ...; 0: it is an IPv6 one
    std::uint16_t port = 0;
    std::array<std::uint8_t, 16> six{};
    bool operator==(const Address &) const = default;
    bool is_six() const { return !ip && six != std::array<std::uint8_t, 16>{}; }
    // What stands for "whoever is there": an IPv4 address whole; of IPv6 the first 64 bits, because one home has all the rest for itself.
    std::uint64_t network() const {
        if (ip) return ip;
        std::uint64_t v = 0;
        for (std::size_t i = 0; i < 8; ++i) v = v << 8 | six[i];
        return v | 1ull << 63;
    }
};

std::string text(const Address &a);
bool parse_ip(const std::string &text, std::uint32_t &ip);
bool parse_address(const std::string &text, std::uint16_t port, Address &out);  // "1.2.3.4" or "1.2.3.4:5000"
bool is_private(std::uint32_t ip);                            // of a local network or a virtual one
bool is_private(const Address &a);
bool is_loopback(const Address &a);
bool is_public_six(const std::array<std::uint8_t, 16> &a);    // one that exists on the whole Internet: 2000::/3, without the documentation's and the tunnels'


}
