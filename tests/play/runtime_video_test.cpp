// SPDX-License-Identifier: Apache-2.0
#include "play/runtime_video.hpp"
#include "ps2/memory.hpp"
#include <cstring>
namespace ps2 { std::uint8_t g_ram[kRamSize]{}; }
int main() {
    using namespace t5::play;
    ps2::Options options;
    t5::VideoMode mode;
    for (std::string aspect : {"16:9", "4:3", "fill"})
        for (std::string video : {"pal50", "pal60", "525p"}) {
            options.widescreen = aspect != "16:9";
            if (!configure_video(options, mode, aspect, video)) return 1;
            if (options.widescreen != (aspect == "16:9") || !options.pal) return 2;
            if (mode.pending() != (video == "pal60")) return 3;
            const std::vector<std::string> expected = video == "525p" ?
                std::vector<std::string>{"vga", "pal"} : std::vector<std::string>{};
            if (mode.arguments() != expected) return 4;
        }
    if (configure_video(options, mode, "16:9", "576p") ||
        configure_video(options, mode, "21:9", "pal60") || options.widescreen) return 5;
    if (visible_frame(9,10) || !visible_frame(10,10) || !visible_frame(0,0)) return 6;
    if (!configure_video(options, mode, "4:3", "pal60")) return 7;
    mode.step(1);
    if (!mode.pending()) return 8;
    // Synthetic screen descriptor for the existing PAL60 adapter.
    auto put = [](unsigned a, unsigned v){ std::memcpy(ps2::g_ram+a, &v, 4); };
    put(0x3F7E2C, 0x1000);
    put(0x403B78, 0x2000);
    put(0x1054, 640);
    put(0x1058, 448);
    put(0x105C, 0x16);
    mode.step(2);
    if (mode.pending() || ps2::g_ram[0x2000]!=1 || ps2::g_ram[0x105C]!=6 || ps2::g_ram[0x1050]!=1) return 9;
    constexpr auto count = ps2::kRamSize;
    auto *ram = ps2::g_ram;
    if (sync_native_aspect(ram, count, true) != -1 || sync_native_aspect(ram, 1, true) != -1) return 10;
    put(0x403A7C, 0x3F8ADB);
    put(0x15B7F4, 0x3FAAAAAA);
    put(0x15BA10, 0x3FE38E38);
    if (sync_native_aspect(ram, count, true) != -1 || ram[0x3F8ADB] || ram[0x15B7F4] != 0xAA) return 11;
    put(0x15BA10, 0x3FAAAAAA);
    ram[0x3FE26B] = 77;
    if (sync_native_aspect(ram, count, true) != 0 || ram[0x3F8ADB] != 1) return 12;
    if (sync_native_aspect(ram, count, true) != 1 || sync_native_aspect(ram, count, false) != 1) return 13;
    if (sync_native_aspect(ram, count, false) != 0 || ram[0x3FE26B] != 77) return 14;
    if (visible_frame(0, UINT64_MAX) || visible_frame(314, UINT64_MAX)) return 15;
    return 0;
}
