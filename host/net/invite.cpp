// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "invite.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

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

std::uint64_t room_of(const Secret &secret) {
    Bytes b;
    for (const char c : std::string("Tekken 5 Native Recomp IronNet room name")) b.push_back(static_cast<std::uint8_t>(c));
    b.insert(b.end(), secret.begin(), secret.end());
    const Block h = sha256(b);
    std::uint64_t v;
    std::memcpy(&v, h.data(), 8);
    return v ? v : 1;
}

std::string letters(View b) {
    std::string s;
    std::uint32_t bits = 0;
    int n = 0;
    for (const std::uint8_t x : b) for (bits = bits << 8 | x, n += 8; n >= 5; n -= 5) s += kLetters[bits >> (n - 5) & 31];
    if (n) s += kLetters[bits << (5 - n) & 31];
    return s;
}

bool from_letters(const std::string &text, std::size_t most, Bytes &b) {
    b.clear();
    std::uint32_t bits = 0;
    int n = 0;
    for (char c : text) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (c == '-' || std::isspace(static_cast<unsigned char>(c))) continue;
        if (c == 'O') c = '0';
        if (c == 'I' || c == 'L') c = '1';
        const char *at = std::find(kLetters, kLetters + 32, c);
        if (at == kLetters + 32 || b.size() > most) return false;
        bits = bits << 5 | static_cast<std::uint32_t>(at - kLetters), n += 5;
        if (n >= 8) b.push_back(static_cast<std::uint8_t>(bits >> (n - 8))), n -= 8;
    }
    return b.size() <= most && !(bits & ((1u << n) - 1));
}

std::string write(const Invite &v) {
    Bytes b{static_cast<std::uint8_t>(0x20 | static_cast<std::uint8_t>(v.way)), static_cast<std::uint8_t>(v.edition << 4 | v.at.size())};
    if (v.way != Way::direct) for (int s = 24; s >= 0; s -= 8) b.push_back(static_cast<std::uint8_t>(v.server >> s));
    if (v.way == Way::listed) for (int s = 56; s >= 0; s -= 8) b.push_back(static_cast<std::uint8_t>(v.room >> s));
    for (const Address &a : v.at) {
        for (int s = 24; s >= 0; s -= 8) b.push_back(static_cast<std::uint8_t>(a.ip >> s));
        b.push_back(static_cast<std::uint8_t>(a.port >> 8)), b.push_back(static_cast<std::uint8_t>(a.port));
    }
    if (v.way != Way::listed) b.insert(b.end(), v.secret.begin(), v.secret.end());
    const Block h = sha256(b);
    b.insert(b.end(), {h[0], h[1]});
    std::string s;
    for (const char c : letters(b)) {
        if (s.size() % 6 == 5) s += '-';
        s += c;
    }
    return s;
}

bool read(const std::string &text, Invite &out, std::string &problem) {
    Bytes b;
    if (!from_letters(text, 64, b) || b.size() < 16) return problem = "code", false;
    const Block h = sha256(View(b).first(b.size() - 2));
    if (h[0] != b[b.size() - 2] || h[1] != b.back()) return problem = "code", false;
    if (b[0] < 0x21 || b[0] > 0x23) return problem = "version", false;  // written by another version: the check is right
    Invite v;
    v.way = static_cast<Way>(b[0] & 15);
    v.edition = b[1] >> 4;
    const std::size_t count = b[1] & 15;
    if (v.way != Way::direct) {
        if (v.edition < 1 || v.edition > 2 || count || b.size() != (v.way == Way::meeting ? 24u : 16u)) return problem = "code", false;
        for (int i = 2; i < 6; ++i) v.server = v.server << 8 | b[static_cast<std::size_t>(i)];
        if (v.way == Way::meeting) std::copy_n(b.begin() + 6, 16, v.secret.begin()), v.room = room_of(v.secret);
        else for (std::size_t i = 6; i < 14; ++i) v.room = v.room << 8 | b[i];
        if (!v.room) return problem = "code", false;
        out = v;
        return true;
    }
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
