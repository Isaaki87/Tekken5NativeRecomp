// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "modes.hpp"

#include "region/edition.hpp"

#include "ps2/generated.hpp"
#include "ps2/memory.hpp"
#include "ps2/system.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace t5 {

namespace {

// A program is what its first 32 KiB from its entry say it is: the translation of another must never run on it.
using region::Mode, region::kModes;
using region::kStarBlade;  // on the disc, not in this build
bool g_starblade = false;
constexpr std::uint32_t kWords = 4096;

std::uint64_t code_at(std::uint32_t entry) {
    std::uint64_t h = 1469598103934665603ull;
    for (std::uint32_t i = 0; i < kWords; ++i) {
        std::uint64_t word;
        std::memcpy(&word, ps2::g_ram + entry + 8 * i, sizeof word);
        h = (h ^ word) * 1099511628211ull;
    }
    return h;
}

}

void install_modes() {
    ps2::register_alias(region::kDisc.boot);
    ps2::g_options.loaded_program = [](std::uint32_t entry) -> std::string {
        entry &= 0x1FFFFFFFu;
        if (entry + 8 * kWords > 0x02000000u) return "";
        const std::uint64_t code = code_at(entry);
        for (const Mode &m : kModes)
            if (m.entry == entry && m.code == code) return m.name;
        if (kStarBlade.entry == entry && kStarBlade.code == code) {
            g_starblade = true;
            std::fprintf(stderr, "[modes] StarBlade was chosen: it is not in this version\n");
            return "";
        }
        std::fprintf(stderr, "[modes] unknown program in memory: entry 0x%08X, code %016llX\n", entry, static_cast<unsigned long long>(code));
        return "";
    };
}

bool starblade_chosen() { return g_starblade; }

const char *mode_running() { return ps2::active_program().c_str(); }

}
