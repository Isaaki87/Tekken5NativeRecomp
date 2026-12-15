// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "simd/cpu_features.hpp"

#include <cstring>
#include <thread>
#if defined(T5_X86)
#include <cpuid.h>
#endif

namespace t5::simd {

const char *name(Isa isa) {
    static constexpr const char *names[] = {"scalar", "sse41", "avx2", "avx512", "neon"};
    return names[static_cast<int>(isa)];
}

bool CpuFeatures::usable(Isa isa) const {
    switch (isa) {
    case Isa::Scalar: return true;
    case Isa::Sse41: return sse41;
    case Isa::Avx2: return avx2 && os_ymm;
    case Isa::Avx512: return avx512f && avx512bw && avx512dq && avx512vl && os_zmm;
    case Isa::Neon: return neon;
    }
    return false;
}

void decode(const RawCpuid &r, CpuFeatures &f) {
    const auto c = [&](int bit) { return ((r.leaf1_ecx >> bit) & 1u) != 0; };
    const auto b = [&](int bit) { return r.max_leaf >= 7 && ((r.leaf7_ebx >> bit) & 1u) != 0; };
    f.fma = c(12);
    f.sse41 = c(19);
    f.avx = c(28);
    f.avx2 = b(5) && f.avx;
    f.bmi2 = b(8);
    f.avx512f = b(16);
    f.avx512dq = b(17);
    f.avx512bw = b(30);
    f.avx512vl = b(31);
    const bool osxsave = c(27);
    f.os_ymm = osxsave && (r.xcr0 & 0x6u) == 0x6u;
    f.os_zmm = osxsave && (r.xcr0 & 0xE6u) == 0xE6u;
}

CpuFeatures detect() {
    CpuFeatures f;
    f.logical_cpus = std::thread::hardware_concurrency();
#if defined(T5_X86)
    unsigned a = 0, b = 0, c = 0, d = 0;
    RawCpuid raw{};
    char text[49] = {};
    __cpuid(0, a, b, c, d);
    raw.max_leaf = a;
    std::memcpy(text, &b, 4);
    std::memcpy(text + 4, &d, 4);
    std::memcpy(text + 8, &c, 4);
    f.vendor = text;
    __cpuid(1, a, b, c, d);
    raw.leaf1_ecx = c;
    if (raw.max_leaf >= 7) {
        __cpuid_count(7, 0, a, b, c, d);
        raw.leaf7_ebx = b;
    }
    if ((raw.leaf1_ecx >> 27) & 1u) {
        std::uint32_t lo = 0, hi = 0;
        __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
        raw.xcr0 = (std::uint64_t{hi} << 32) | lo;
    }
    decode(raw, f);

    __cpuid(0x80000000u, a, b, c, d);
    const unsigned ext = a;
    if (ext >= 0x80000004u) {
        for (unsigned i = 0; i < 3; ++i) {
            unsigned v[4];
            __cpuid(0x80000002u + i, v[0], v[1], v[2], v[3]);
            std::memcpy(text + i * 16, v, 16);
        }
        f.brand = text;
        while (!f.brand.empty() && f.brand.back() == ' ') f.brand.pop_back();
    }
    const bool amd = f.vendor == "AuthenticAMD";
    const unsigned leaf = amd ? 0x8000001Du : 4u;
    if (amd ? ext >= leaf : raw.max_leaf >= leaf)
        for (unsigned i = 0; i < 8; ++i) {
            __cpuid_count(leaf, i, a, b, c, d);
            if (!(a & 31u)) break;
            if (((a >> 5) & 7u) != 3u) continue;
            const std::uint64_t ways = (b >> 22) + 1u, parts = ((b >> 12) & 1023u) + 1u, line = (b & 4095u) + 1u, sets = std::uint64_t{c} + 1u;
            f.l3_kib = static_cast<std::uint32_t>(ways * parts * line * sets / 1024u);
        }
#elif defined(__aarch64__) || defined(_M_ARM64)
    f.neon = true;
#endif
    return f;
}

}
