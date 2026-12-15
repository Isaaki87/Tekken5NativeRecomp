// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The same generated EE code built for SSE2, SSE4.1 and AVX2 in one program, chosen once by CPUID, must leave the
// same registers and memory. The program is synthetic (make_program.py). --inject: one wrong bit, must fail.
#include "ps2/generated.hpp"
#include "simd/cpu_features.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

void register_generated_code_sse2();
void register_generated_code_sse41();
void register_generated_code_avx2();

namespace {
const ps2::UnitInfo *g_units;
bool g_finished, g_bad;
constexpr std::uint32_t kEntry = 0x00100000, kData = 0x00200000, kDataSize = 4096;
}

// The part of the runtime that one self-contained unit needs.
namespace ps2 {
std::uint8_t g_ram[kRamSize + 16];
std::uint8_t g_spr[kScratchpadSize + 16];
bool g_watch_on = false;
std::uint32_t g_watch_base = 0, g_watch_end = 0;
void watch_hit(std::uint32_t, std::uint32_t, const char *) {}
void register_units(const UnitInfo *units, std::uint32_t) { g_units = units; }
void register_program(const char *, const UnitInfo *, std::uint32_t) {}
void bad_entry(Cpu &, std::uint32_t) { g_bad = true; }
bool preempt(Cpu &c) {
    c.budget = 1 << 20;
    return false;
}
void syscall(Cpu &c, std::uint32_t) {
    g_finished = true;
    c.pc = 0;
}
std::uint32_t slow_ld32(std::uint32_t) { g_bad = true; return 0; }
std::uint64_t slow_ld64(std::uint32_t) { g_bad = true; return 0; }
void slow_ld128(std::uint32_t, Reg128 &) { g_bad = true; }
void slow_st32(std::uint32_t, std::uint32_t) { g_bad = true; }
void slow_st64(std::uint32_t, std::uint64_t) { g_bad = true; }
void slow_st128(std::uint32_t, const Reg128 &) { g_bad = true; }
}

int main(int argc, char **argv) {
    using t5::simd::Isa;
    const bool inject = argc > 2 && !std::strcmp(argv[2], "--inject");
    std::vector<std::uint8_t> data(kDataSize);
    std::FILE *f = argc > 1 ? std::fopen(argv[1], "rb") : nullptr;
    if (!f || std::fseek(f, -static_cast<long>(kDataSize), SEEK_END) || std::fread(data.data(), 1, kDataSize, f) != kDataSize) {
        std::printf("usage: ee_variants_test <program.elf> [--inject]\n");
        return 2;
    }
    std::fclose(f);

    const struct {
        const char *what;
        Isa isa;
        void (*install)();
    } variants[] = {{"sse2", Isa::Scalar, register_generated_code_sse2}, {"sse41", Isa::Sse41, register_generated_code_sse41}, {"avx2", Isa::Avx2, register_generated_code_avx2}};
    const t5::simd::CpuFeatures cpu = t5::simd::detect();
    std::vector<std::uint8_t> reference;
    int failures = 0, ran = 0;
    for (const auto &v : variants) {
        if (!cpu.usable(v.isa)) {
            std::printf("%s: not usable on this CPU\n", v.what);
            continue;
        }
        v.install();
        double best = 1e9;
        std::vector<std::uint8_t> state(sizeof(ps2::Cpu) + kDataSize);
        for (int run = 0; run < 20; ++run) {
            std::memset(ps2::g_ram, 0, kData + kDataSize);
            std::memcpy(ps2::g_ram + kData, data.data(), kDataSize);
            const auto c = std::make_unique<ps2::Cpu>();
            std::memset(static_cast<void *>(c.get()), 0, sizeof(ps2::Cpu));
            for (std::size_t i = 0; i < 32; ++i) {
                std::memcpy(&c->vu0.vf[i], data.data() + i * 16, 16);
                std::memcpy(&c->f[i], data.data() + 1024 + i * 4, 4);
                if (i) std::memcpy(&c->r[i], data.data() + 2048 + i * 16, 16);
            }
            c->vu0.vf[0] = ps2::Reg128{};
            c->vu0.vf[0].w[3] = 0x3F800000u;
            c->budget = 1 << 20;
            c->pc = kEntry;
            g_finished = g_bad = false;
            const auto start = std::chrono::steady_clock::now();
            g_units[0].function(*c, g_units[0].entries[0], 0);
            best = std::min(best, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count());
            std::memcpy(state.data(), c.get(), sizeof(ps2::Cpu));
            std::memcpy(state.data() + sizeof(ps2::Cpu), ps2::g_ram + kData, kDataSize);
        }
        if (inject && v.isa == Isa::Avx2) state[100] ^= 1;
        if (reference.empty()) reference = state;
        const bool ok = g_finished && !g_bad && state == reference;
        failures += !ok;
        ++ran;
        std::printf("%s %-5s finished %d bad %d  %.1f us\n", ok ? "ok  " : "FAIL", v.what, g_finished, g_bad, best);
    }
    const bool changed = std::memcmp(reference.data() + sizeof(ps2::Cpu), data.data(), kDataSize) != 0;
    if (!changed) std::printf("FAIL the program changed nothing\n");
    std::printf("%d variants, %d failures\n", ran, failures);
    return failures || !changed ? 1 : 0;
}
