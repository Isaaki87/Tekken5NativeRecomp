// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The NTSC-U edition's own values (built with T5_EDITION_US), and that PAL's are still those of v0.2.0.
#include "disc/disc.hpp"
#include "play/runtime_video.hpp"
#include "play/settings.hpp"
#include "ps2/memory.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

#ifndef T5_EDITION_US
#error this test is of the NTSC-U edition
#endif
namespace ps2 { std::uint8_t g_ram[kRamSize]{}; }

using namespace t5;
static_assert(!region::kPal);
static_assert(region::kPalDisc.main_address == 0x1F9F80 && region::kPalDisc.second_address == 0x4A8200);
static_assert(region::kPalDisc.main_code_end == 0x38A890 && region::kPalDisc.second_code_end == 0x536CB0);

int main(int argc, char **argv) {
    if (std::string(region::kPalDisc.boot) != "SCES_532.02" || std::string(region::kDisc.boot) != "SLUS_210.59") return 1;
    ps2::Options options;
    VideoMode mode;
    if (mode.pending() || !mode.arguments().empty()) return 2;
    if (!play::configure_video(options, mode, "4:3", "ntsc") || mode.pending() || !mode.arguments().empty()) return 3;
    if (!play::configure_video(options, mode, "16:9", "525p") || mode.arguments().size() != 2 || !options.widescreen) return 4;
    if (play::configure_video(options, mode, "4:3", "pal50") || play::configure_video(options, mode, "4:3", "pal60")) return 5;
    const auto put = [](std::uint32_t a, std::uint32_t v) { std::memcpy(ps2::g_ram + a, &v, 4); };
    // PAL's places mean nothing here.
    put(0x403A7C, 0x3F8ADB), put(0x15B7F4, 0x3FAAAAAA), put(0x15BA10, 0x3FAAAAAA);
    if (play::sync_native_aspect(ps2::g_ram, ps2::kRamSize, true) != -1 || ps2::g_ram[0x3F8ADB]) return 6;
    put(0x3EF4DC, 0x3E453B), put(0x15D11C, 0x3FAAAAAA), put(0x15D330, 0x3FAAAAAA);
    if (play::sync_native_aspect(ps2::g_ram, ps2::kRamSize, true) != 0 || ps2::g_ram[0x3E453B] != 1) return 7;
    if (play::sync_native_aspect(ps2::g_ram, ps2::kRamSize, false) != 1 || ps2::g_ram[0x3E453B] != 0) return 8;
    // Settings: a PAL video mode is refused and the edition's own stays.
    if (argc > 1) {
        const std::filesystem::path dir = argv[1];
        std::filesystem::create_directories(dir);
        std::ofstream(dir / "t.ini") << "video = pal50\n";
        play::Settings s;
        const auto report = play::load(dir / "t.ini", s);
        if (s.video != "ntsc" || report.problems.size() != 1) return 9;
    }
    std::puts("edition us: ok");
    return 0;
}
