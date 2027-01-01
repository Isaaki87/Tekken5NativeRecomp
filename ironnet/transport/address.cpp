// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/transport/address.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace ironnet {

std::string text(const Address &a) {
    if (a.is_six()) {
        std::string s = "[";
        char b[8];
        for (std::size_t i = 0; i < 16; i += 2) std::snprintf(b, sizeof b, i ? ":%x" : "%x", a.six[i] << 8 | a.six[i + 1]), s += b;
        return s + "]:" + std::to_string(a.port);
    }
    return std::to_string(a.ip >> 24) + "." + std::to_string(a.ip >> 16 & 255) + "." + std::to_string(a.ip >> 8 & 255) + "." + std::to_string(a.ip & 255) + ":" + std::to_string(a.port);
}

bool parse_ip(const std::string &t, std::uint32_t &ip) {
    ip = 0;
    int parts = 0, digits = 0;
    std::uint32_t v = 0;
    for (std::size_t i = 0; i <= t.size(); ++i) {
        if (i == t.size() || t[i] == '.') {
            if (!digits || v > 255 || ++parts > 4) return false;
            ip = ip << 8 | v, v = 0, digits = 0;
        } else if (t[i] >= '0' && t[i] <= '9' && ++digits <= 3) v = v * 10 + static_cast<std::uint32_t>(t[i] - '0');
        else return false;
    }
    return parts == 4 && ip;
}

bool parse_address(const std::string &t, std::uint16_t port, Address &out) {
    const auto colon = t.find(':');
    out.port = port;
    if (colon != std::string::npos) {
        const std::string p = t.substr(colon + 1);
        if (p.empty() || p.size() > 5 || !std::all_of(p.begin(), p.end(), [](unsigned char c) { return std::isdigit(c); }) || std::stoi(p) < 1 || std::stoi(p) > 65535) return false;
        out.port = static_cast<std::uint16_t>(std::stoi(p));
    }
    return parse_ip(t.substr(0, colon), out.ip);
}

bool is_private(std::uint32_t ip) {
    return ip >> 24 == 10 || ip >> 24 == 127 || ip >> 20 == 0xAC1 || ip >> 16 == 0xC0A8 || ip >> 16 == 0xA9FE || ip >> 22 == (100u << 2 | 1);  // the last: 100.64/10, operators and virtual networks
}
bool is_loopback(const Address &a) {
    static constexpr std::array<std::uint8_t, 16> kOne{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    return a.ip ? a.ip >> 24 == 127 : a.six == kOne;
}
bool is_private(const Address &a) { return a.ip ? is_private(a.ip) : is_loopback(a) || (a.six[0] & 0xFE) == 0xFC || (a.six[0] == 0xFE && (a.six[1] & 0xC0) == 0x80); }
bool is_public_six(const std::array<std::uint8_t, 16> &a) {
    if (a[0] >> 5 != 1) return false;
    const unsigned first = a[0] << 8u | a[1], second = a[2] << 8u | a[3];
    return first != 0x2002 && !(first == 0x2001 && (second == 0 || second == 0xDB8));
}

}
