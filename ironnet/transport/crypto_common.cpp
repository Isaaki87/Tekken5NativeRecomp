// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The part of crypto.hpp that is the same in Windows and in Linux.
#include "ironnet/transport/crypto.hpp"

#include <cstring>

namespace ironnet {

void hkdf3(const Block &chain, View material, Block &a, Block &b, Block &c) {
    const Block t = hmac(chain, material);
    std::uint8_t m[33] = {1};
    a = hmac(t, {m, 1});
    std::memcpy(m, a.data(), 32); m[32] = 2;
    b = hmac(t, m);
    std::memcpy(m, b.data(), 32); m[32] = 3;
    c = hmac(t, m);
}
std::pair<Block, Block> hkdf2(const Block &chain, View material) {
    Block a, b, c;
    hkdf3(chain, material, a, b, c);
    return {a, b};
}

std::string hex(View v) {
    // Without a table of digits: next to another text it can look like the one of the game's own printf, which no package may contain.
    const auto digit = [](int x) { return static_cast<char>(x < 10 ? '0' + x : 'a' + x - 10); };
    std::string s;
    for (const std::uint8_t b : v) s += digit(b >> 4), s += digit(b & 15);
    return s;
}

}
