// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/directory/invite.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace ironnet {
namespace {
constexpr char kLetters[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
}

Block Invite::psk() const {
    Bytes b;
    for (const char c : std::string("IronNet room key 3")) b.push_back(static_cast<std::uint8_t>(c));
    b.insert(b.end(), secret.begin(), secret.end());
    return sha256(b);
}

std::uint64_t room_of(const Secret &secret) {
    Bytes b;
    for (const char c : std::string("IronNet room name 3")) b.push_back(static_cast<std::uint8_t>(c));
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
    Bytes b{static_cast<std::uint8_t>(0x30 | static_cast<std::uint8_t>(v.way)), v.title, static_cast<std::uint8_t>(v.edition << 4 | v.at.size())};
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
    if (b[0] < 0x31 || b[0] > 0x33) return problem = "version", false;  // written by another version: the check is right
    Invite v;
    v.way = static_cast<Way>(b[0] & 15);
    v.title = b[1], v.edition = b[2] >> 4;
    const std::size_t count = b[2] & 15;
    if (!v.title || !v.edition) return problem = "code", false;
    if (v.way != Way::direct) {
        if (count || b.size() != (v.way == Way::meeting ? 25u : 17u)) return problem = "code", false;
        for (int i = 3; i < 7; ++i) v.server = v.server << 8 | b[static_cast<std::size_t>(i)];
        if (v.way == Way::meeting) std::copy_n(b.begin() + 7, 16, v.secret.begin()), v.room = room_of(v.secret);
        else for (std::size_t i = 7; i < 15; ++i) v.room = v.room << 8 | b[i];
        if (!v.room) return problem = "code", false;
        out = v;
        return true;
    }
    if (count < 1 || count > kMaxAddresses || b.size() != 3 + 6 * count + 18) return problem = "code", false;
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint8_t *p = b.data() + 3 + 6 * i;
        const Address a{static_cast<std::uint32_t>(p[0]) << 24 | static_cast<std::uint32_t>(p[1]) << 16 | static_cast<std::uint32_t>(p[2]) << 8 | p[3], static_cast<std::uint16_t>(p[4] << 8 | p[5])};
        if (!a.port || !a.ip || (a.ip >> 28) >= 14) return problem = "code", false;  // nobody is at a multicast or broadcast address
        v.at.push_back(a);
    }
    std::copy_n(b.end() - 18, 16, v.secret.begin());
    out = v;
    return true;
}

}
