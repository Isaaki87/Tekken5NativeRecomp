// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "invite.hpp"

#include <algorithm>
#include <cctype>

namespace t5::net {
namespace {
constexpr char kLetters[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
}

Block Invite::psk() const {
    Bytes b;
    for (const char c : std::string("Tekken 5 Native Recomp IronNet room key 2")) b.push_back(static_cast<std::uint8_t>(c));
    b.insert(b.end(), secret.begin(), secret.end());
    return sha256(b);
}

std::string write(const Invite &v) {
    Bytes b{static_cast<std::uint8_t>(0x20 | static_cast<std::uint8_t>(v.way)), static_cast<std::uint8_t>(v.edition << 4 | v.at.size())};
    for (const Address &a : v.at) {
        for (int s = 24; s >= 0; s -= 8) b.push_back(static_cast<std::uint8_t>(a.ip >> s));
        b.push_back(static_cast<std::uint8_t>(a.port >> 8)), b.push_back(static_cast<std::uint8_t>(a.port));
    }
    b.insert(b.end(), v.secret.begin(), v.secret.end());
    const Block h = sha256(b);
    b.insert(b.end(), {h[0], h[1]});
    std::string s;
    std::uint32_t bits = 0;
    int n = 0, letters = 0;
    const auto put = [&](std::uint32_t x) {
        if (letters && letters % 5 == 0) s += '-';
        s += kLetters[x & 31], ++letters;
    };
    for (const std::uint8_t x : b) for (bits = bits << 8 | x, n += 8; n >= 5; n -= 5) put(bits >> (n - 5));
    if (n) put(bits << (5 - n));
    return s;
}

bool read(const std::string &text, Invite &out, std::string &problem) {
    Bytes b;
    std::uint32_t bits = 0;
    int n = 0;
    for (char c : text) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (c == '-' || std::isspace(static_cast<unsigned char>(c))) continue;
        if (c == 'O') c = '0';
        if (c == 'I' || c == 'L') c = '1';
        const char *at = std::find(kLetters, kLetters + 32, c);
        if (at == kLetters + 32 || b.size() > 64) return problem = "code", false;
        bits = bits << 5 | static_cast<std::uint32_t>(at - kLetters), n += 5;
        if (n >= 8) b.push_back(static_cast<std::uint8_t>(bits >> (n - 8))), n -= 8;
    }
    if (b.size() < 26 || (bits & ((1u << n) - 1))) return problem = "code", false;
    const Block h = sha256(View(b).first(b.size() - 2));
    if (h[0] != b[b.size() - 2] || h[1] != b.back()) return problem = "code", false;
    if (b[0] != (0x20 | static_cast<std::uint8_t>(Way::direct))) return problem = "version", false;  // written by another version: the check is right
    Invite v;
    v.edition = b[1] >> 4;
    const std::size_t count = b[1] & 15;
    if (v.edition < 1 || v.edition > 2 || count < 1 || count > kMaxAddresses || b.size() != 2 + 6 * count + 18) return problem = "code", false;
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint8_t *p = b.data() + 2 + 6 * i;
        const Address a{static_cast<std::uint32_t>(p[0]) << 24 | static_cast<std::uint32_t>(p[1]) << 16 | static_cast<std::uint32_t>(p[2]) << 8 | p[3], static_cast<std::uint16_t>(p[4] << 8 | p[5])};
        if (!a.port || !a.ip || (a.ip >> 28) >= 14) return problem = "code", false;  // nobody is at a multicast or broadcast address
        v.at.push_back(a);
    }
    std::copy_n(b.end() - 18, 16, v.secret.begin());
    out = v;
    return true;
}

std::string text(const Address &a) {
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

}
