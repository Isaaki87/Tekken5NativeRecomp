// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "watch.hpp"

#include "ps2/cpu.hpp"
#include "ps2/generated.hpp"
#include "ps2/memory.hpp"
#include "ps2/system.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

namespace t5::watch {
namespace {

std::vector<std::uint32_t> g_watched;
std::map<std::uint32_t, unsigned> g_seen;  // per instruction: lines written
unsigned g_limit = 40;

std::uint32_t code_word(std::uint32_t pc) {
    std::uint32_t w = 0;
    std::memcpy(&w, ps2::g_ram + (pc & (ps2::kRamSize - 1)), 4);
    return w;
}

unsigned store_size(std::uint32_t w) {
    switch (w >> 26) {
    case 0x28: return 1;   // sb
    case 0x29: return 2;   // sh
    case 0x2B: return 4;   // sw
    case 0x39: return 4;   // swc1
    case 0x3F: return 8;   // sd
    case 0x1F: return 16;  // sq
    default: return 0;
    }
}

bool on_probe(ps2::Cpu &c, std::uint32_t pc) {
    for (const std::uint32_t at : {pc, pc + 4u}) {
        const std::uint32_t w = code_word(at);
        const unsigned size = store_size(w);
        if (!size) continue;
        std::uint32_t ea = c.r[(w >> 21) & 31u].w[0] + static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(w & 0xFFFFu)));
        if (size == 16) ea &= ~15u;
        const std::uint32_t phys = ea & 0x1FFFFFFFu;
        for (const std::uint32_t a : g_watched) {
            if (a + 2 <= phys || phys + size <= a) continue;
            unsigned &n = g_seen[at];
            if (n++ < g_limit) {
                const std::uint32_t rt = (w >> 16) & 31u;
                std::fprintf(stderr, "[watch] frame %llu pc %08X -> %08X size %u value %08X%08X ra %08X sp %08X\n",
                             static_cast<unsigned long long>(ps2::frame_count()), at, phys, size, c.r[rt].w[1], c.r[rt].w[0],
                             c.r[31].w[0], c.r[29].w[0]);
            }
            break;
        }
        break;
    }
    return true;
}

}  // namespace

// T5_POKE=<file>: lines "<hex address> <hex word>" written into guest RAM before the run (after --load-state).
void poke_from_env() {
    const char *file = std::getenv("T5_POKE");
    if (!file || !*file) return;
    std::FILE *f = std::fopen(file, "r");
    if (!f) return;
    unsigned a = 0, v = 0, n = 0;
    while (std::fscanf(f, "%x %x", &a, &v) == 2) {
        std::memcpy(ps2::g_ram + (a & (ps2::kRamSize - 4u)), &v, 4);
        ++n;
    }
    std::fclose(f);
    std::fprintf(stderr, "[watch] %u words poked\n", n);
}

void install_from_env() {
    poke_from_env();
    const char *list = std::getenv("T5_WATCH");
    if (!list || !*list) return;
    for (const char *p = list; *p;) {
        char *end = nullptr;
        const unsigned long v = std::strtoul(p, &end, 16);
        if (end == p) break;
        g_watched.push_back(static_cast<std::uint32_t>(v) & 0x1FFFFFFFu);
        p = *end == ',' ? end + 1 : end;
    }
    if (const char *l = std::getenv("T5_WATCH_LIMIT")) g_limit = static_cast<unsigned>(std::strtoul(l, nullptr, 10));
    ps2::set_probe_handler(on_probe);
    std::fprintf(stderr, "[watch] %zu addresses\n", g_watched.size());
}

}  // namespace t5::watch
