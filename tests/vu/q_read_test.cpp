// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// How a read of Q is classified must not turn from the new result to the old one because of a branch that another
// program left elsewhere in VU memory. The shape is the one found in a Survival fight.
#include "ps2/vu_ops.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace ps2::vu;

namespace {

constexpr std::uint32_t kMask = 16383, kNopUpper = 0x000002FF, kNopLower = 0x8000033C, kDiv = 0x81EA03BC, kMulQ = 0x01C0521C;
std::vector<std::uint8_t> g_code(16384);

void put(std::uint32_t pc, std::uint32_t lo, std::uint32_t hi) {
    std::memcpy(&g_code[pc], &lo, 4);
    std::memcpy(&g_code[pc + 4], &hi, 4);
}

}

int main() {
    for (std::uint32_t pc = 0; pc < 16384; pc += 8) put(pc, kNopLower, kNopUpper);
    put(0x1000, kDiv, kNopUpper);
    put(0x1038, kNopLower, kMulQ);  // seven instructions after the division: its result is ready
    const QRead alone = q_read_kind(g_code.data(), kMask, 0x1038);
    // Never run: a division two instructions before a branch into the reader (its result would still be pending).
    put(0x2000, kDiv, kNopUpper);
    const std::uint32_t offset = ((0x1038u - 0x2010u) / 8u) & 0x7FFu;
    put(0x2008, (0x20u << 25) | offset, kNopUpper);
    const QRead with_leftover = q_read_kind(g_code.data(), kMask, 0x1038);
    std::printf("alone %d, with a leftover branch %d\n", alone, with_leftover);
    return alone == kQNew && with_leftover == kQDynamic ? 0 : 1;
}
