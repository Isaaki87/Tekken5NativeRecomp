// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "../video_mode.hpp"
#include <cstring>
#include "ps2/system.hpp"

namespace t5::play {
// Set the console preference before kernel reset. "fill" is presentation only.
inline bool configure_video(ps2::Options &options, VideoMode &mode,
                            const std::string &aspect, const std::string &video) {
    if (aspect != "4:3" && aspect != "16:9" && aspect != "fill") return false;
    if (!mode.choose(video)) return false;
    options.widescreen = aspect == "16:9";
    return true;
}

// The original screen menu commits a flag and two
// projection ratios. The EE ratios are truncated, unlike host float division.
// Refuse an inconsistent layout before writing any live data. Leave the
// serialized card buffer and its checksum alone.
inline int sync_native_aspect(std::uint8_t *ram, std::size_t size, bool wide) {
    constexpr std::size_t descriptor = region::kAspectPointer, option = region::kAspectOption;
    constexpr std::size_t first = region::kAspectFirst, second = region::kAspectSecond;
    constexpr std::uint32_t ratio[] = {0x3FAAAAAA, 0x3FE38E38};
    if (!ram || size < descriptor + 4) return -1;
    auto read = [ram](std::size_t offset) {
        std::uint32_t value;
        std::memcpy(&value, ram + offset, sizeof value);
        return value;
    };
    const auto old = ram[option];
    if (read(descriptor) != option || old > 1 || read(first) != ratio[old] || read(second) != ratio[old]) return -1;
    if (old != wide) {
        std::memcpy(ram + first, &ratio[wide], 4);
        std::memcpy(ram + second, &ratio[wide], 4);
        ram[option] = static_cast<std::uint8_t>(wide);
    }
    return old;
}

// The GS worker can still be draining earlier VBlanks when audio is enabled.
inline bool visible_frame(std::uint64_t frame, std::uint64_t first) {
    return frame >= first;
}
}
