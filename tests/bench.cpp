// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Pilot kernels in isolation, data in L1: best and median of 15 runs. These are not game frame rates.
#include "simd/kernels.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

using namespace t5::simd;

namespace {

constexpr std::size_t kN = 256;

template <typename F>
void measure(const char *isa, const char *what, F f) {
    std::vector<double> ns;
    for (int run = 0; run < 15; ++run) {
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 4000; ++i) f();
        ns.push_back(std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count() / (4000.0 * kN));
    }
    std::sort(ns.begin(), ns.end());
    std::printf("%-7s %-12s best %7.3f  median %7.3f ns/item\n", isa, what, ns[0], ns[7]);
}

}

int main() {
    const CpuFeatures cpu = detect();
    std::printf("%s\n", cpu.brand.c_str());
    std::vector<Vec4> a(kN), b(kN), c(kN), d(kN);
    std::vector<std::uint16_t> m(kN);
    std::vector<std::int16_t> s(kN), o(kN * 2);
    std::vector<std::int32_t> l(kN), r(kN);
    std::uint32_t x = 12345;
    for (std::size_t i = 0; i < kN; ++i)
        for (int k = 0; k < 4; ++k) {
            const auto value = [&] { x = x * 1664525u + 1013904223u; return (x & 0x807FFFFFu) | ((120u + (x >> 8) % 16u) << 23); };
            a[i].w[k] = value();
            b[i].w[k] = value();
            c[i].w[k] = value();
            s[i] = static_cast<std::int16_t>(x >> 16);
        }
    const auto *bytes = reinterpret_cast<const std::uint8_t *>(a.data());
    for (int i = 0; i < kIsaCount; ++i) {
        const KernelTable *t = table_for(static_cast<Isa>(i), cpu);
        if (!t) continue;
        const char *isa = name(t->isa);
        measure(isa, "vu_add", [&] { t->vu_add(d.data(), m.data(), a.data(), b.data(), kN); });
        measure(isa, "vu_mul", [&] { t->vu_mul(d.data(), m.data(), a.data(), b.data(), kN); });
        measure(isa, "vu_madd", [&] { t->vu_madd(d.data(), m.data(), c.data(), a.data(), b.data(), kN); });
        measure(isa, "unpack_v4_16", [&] { t->unpack_v4_16s(d.data(), bytes, kN); });
        measure(isa, "unpack_v4_8", [&] { t->unpack_v4_8u(d.data(), bytes, kN); });
        measure(isa, "unpack_v4_5", [&] { t->unpack_v4_5(d.data(), bytes, kN); });
        measure(isa, "spu_mix", [&] { t->spu_mix(l.data(), r.data(), s.data(), 12345, -23456, kN); });
        measure(isa, "spu_sat", [&] { t->spu_saturate(o.data(), l.data(), r.data(), kN); });
    }
    return 0;
}
