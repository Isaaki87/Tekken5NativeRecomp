// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "video_mode.hpp"

#include "ps2/memory.hpp"
#include "ps2/system.hpp"

#include <cstdio>
#include <cstring>

namespace t5 {

namespace {

// SCES_532.02. The screen object as 0x2F05A8 (change mode) and 0x2F0768 (apply it, from the main loop) use it.
constexpr std::uint32_t kScreen = 0x3F7E2C;   // its address, then the number it must carry
constexpr std::uint32_t kSystem = 0x403B78;   // address of the menu's value: 0 is 50 Hz, 1 is 60 Hz, 2 is progressive
constexpr std::uint32_t kNumber = 0x0C, kFlags = 0x50, kWidth = 0x54, kHeight = 0x58, kMode = 0x5C;
constexpr std::uint32_t kPal50 = 0x16, kPal60 = 6;
constexpr std::uint64_t kGiveUp = 6000;

std::uint32_t word(std::uint32_t a) {
    std::uint32_t v = 0;
    if (a <= ps2::kRamSize - 4) std::memcpy(&v, ps2::g_ram + a, 4);
    return v;
}

void put(std::uint32_t a, std::uint32_t v) { std::memcpy(ps2::g_ram + a, &v, 4); }

}

bool VideoMode::choose(const std::string &name) {
    if (name != "pal50" && name != "pal60" && name != "525p") return false;
    name_ = name;
    pending_ = name == "pal60";
    return true;
}

// "pal" only keeps the first loading picture as it is without arguments.
std::vector<std::string> VideoMode::arguments() const { return name_ == "525p" ? std::vector<std::string>{"vga", "pal"} : std::vector<std::string>{}; }

void VideoMode::step(std::uint64_t frame) {
    if (!pending_) return;
    if (frame > kGiveUp) {
        pending_ = false;
        std::fprintf(stderr, "[video] the game's screen was never as expected: it stays at 50 Hz\n");
        return;
    }
    const std::uint32_t screen = word(kScreen), value = word(kSystem);
    if (!screen || screen & 3 || screen > ps2::kRamSize - 0x100 || !value || value >= ps2::kRamSize) return;
    if (word(screen + kNumber) != word(kScreen + 4) || word(screen + kWidth) != 640 || word(screen + kHeight) != 448) return;
    if (word(screen + kMode) != kPal50 || word(screen + kFlags) & 1 || ps2::g_ram[value] != 0) return;
    ps2::g_ram[value] = 1;
    put(screen + kMode, kPal60);
    put(screen + kFlags, word(screen + kFlags) | 1);
    pending_ = false;
    std::fprintf(stderr, "[video] 60 Hz asked of the game at frame %llu\n", static_cast<unsigned long long>(frame));
}

}
