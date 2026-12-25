// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "modes.hpp"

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
struct Mode {
    std::uint32_t entry;
    std::uint64_t code;
    const char *name;
};
constexpr Mode kModes[] = {
    {0x00100134u, 0xDAEFFBE9D4DF6D5Dull, "T1.BIN"},
    {0x00100134u, 0x5D8513763B6A06BDull, "T2.BIN"},
    {0x0016F61Cu, 0x20971CE4AE068BD2ull, "T3.BIN"},
    {0x00100904u, 0xA2392B3D256C650Aull, "DW.BIN"},
};
constexpr Mode kStarBlade = {0x0010001Cu, 0xFB8C0DAC0E0B28D9ull, "StarBlade"};  // on the disc, not in this build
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
    ps2::register_alias("SCES_532.02");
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
