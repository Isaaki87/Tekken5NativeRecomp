// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Differential test: every usable ISA against the scalar reference, bit by bit, results and MAC flags, under the
// host's four rounding modes; and the reference against an independent implementation (ps2-web-recomp, MIT).
// This proves INTERNAL exactness. Nothing here was measured on a PS2.
//   --inject          one wrong bit in one result: the test must fail
//   --quick           fewer rounds, for an emulator
//   --active <isa>    the process-wide choice must be <isa>
#include "numeric/ps2float.hpp"
#include "simd/kernels.hpp"
#if defined(T5_HAVE_PS2WR)
#include "ps2/fpu.hpp"
#endif

#include <cfenv>
#include <cstdio>
#include <cstring>
#include <exception>
#include <vector>

using namespace t5;
using namespace t5::simd;

namespace {

constexpr std::size_t kBatch = 4096;
std::uint64_t failures = 0, compared = 0;
bool inject = false;

struct Random {
    std::uint64_t s = 0x9E3779B97F4A7C15ull;
    std::uint64_t next() {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        return s;
    }
};

// A third each: uniform bits, exponents near one another (alignment, cancellation), corner values.
std::uint32_t number(Random &r, std::uint32_t near) {
    static constexpr std::uint32_t corners[] = {0u, 1u, 0x7FFFFFu, 0x800000u, 0x800001u, 0xFFFFFFu, 0x3F800000u, 0x3F7FFFFFu, 0x3F800001u, 0x7F7FFFFFu, 0x7F800000u, 0x7F800001u, 0x7FC00000u, 0x7FFFFFFEu, 0x7FFFFFFFu, 0x4B800000u};
    const std::uint64_t v = r.next();
    const auto bits = static_cast<std::uint32_t>(v >> 32);
    switch (v % 3) {
    case 0: return bits;
    case 1: return (bits & 0x807FFFFFu) | ((((near >> 23) + static_cast<std::uint32_t>(v >> 8) % 60u - 30u) & 255u) << 23);
    default: return corners[(v >> 8) % 16] | (bits & 0x80000000u);
    }
}

void fail(const char *isa, const char *what, std::size_t i) {
    if (++failures <= 20) std::printf("FAIL %s %s item %zu\n", isa, what, i);
}

void compare_vu(const KernelTable &t, const char *what, const std::vector<Vec4> &d, const std::vector<std::uint16_t> &m, const std::vector<Vec4> &rd, const std::vector<std::uint16_t> &rm) {
    for (std::size_t i = 0; i < kBatch; ++i) {
        compared += 4;
        if (std::memcmp(&d[i], &rd[i], 16) != 0 || m[i] != rm[i]) fail(name(t.isa), what, i);
    }
}

void vu(const KernelTable &t, int rounds) {
    const KernelTable &ref = scalar_table();
    Random r;
    std::vector<Vec4> a(kBatch), b(kBatch), c(kBatch), d(kBatch), rd(kBatch);
    std::vector<std::uint16_t> m(kBatch), rm(kBatch);
    for (int round = 0; round < rounds; ++round) {
        for (std::size_t i = 0; i < kBatch; ++i)
            for (int k = 0; k < 4; ++k) {
                a[i].w[k] = number(r, 0x3F800000u);
                b[i].w[k] = number(r, a[i].w[k]);
                c[i].w[k] = number(r, num::mul(a[i].w[k], b[i].w[k]).bits);
            }
        static constexpr int modes[] = {FE_TONEAREST, FE_TOWARDZERO, FE_UPWARD, FE_DOWNWARD};
        std::fesetround(modes[round % 4]);
        const std::pair<const char *, VuBinary KernelTable::*> ops[] = {{"add", &KernelTable::vu_add}, {"sub", &KernelTable::vu_sub}, {"mul", &KernelTable::vu_mul}};
        for (const auto &[what, op] : ops) {
            (ref.*op)(rd.data(), rm.data(), a.data(), b.data(), kBatch);
            (t.*op)(d.data(), m.data(), a.data(), b.data(), kBatch);
            if (inject && round == 1) d[17].w[2] ^= 1u;
            compare_vu(t, what, d, m, rd, rm);
        }
        ref.vu_madd(rd.data(), rm.data(), c.data(), a.data(), b.data(), kBatch);
        t.vu_madd(d.data(), m.data(), c.data(), a.data(), b.data(), kBatch);
        compare_vu(t, "madd", d, m, rd, rm);
        std::fesetround(FE_TONEAREST);
    }
}

// Every 16-bit input, every count around the vector width, guard bytes after the output, misaligned sources.
void unpack(const KernelTable &t) {
    const KernelTable &ref = scalar_table();
    std::vector<std::uint8_t> src(65536 * 2 + 64);
    for (std::size_t i = 0; i < src.size(); ++i) src[i] = static_cast<std::uint8_t>(i & 1 ? i >> 9 : i >> 1);
    const struct {
        const char *what;
        VifUnpack KernelTable::*fn;
        std::size_t bytes;
    } formats[] = {{"v4-32", &KernelTable::unpack_v4_32, 16}, {"v4-16s", &KernelTable::unpack_v4_16s, 8}, {"v4-16u", &KernelTable::unpack_v4_16u, 8},
                   {"v4-8s", &KernelTable::unpack_v4_8s, 4},   {"v4-8u", &KernelTable::unpack_v4_8u, 4},   {"v4-5", &KernelTable::unpack_v4_5, 2}};
    for (const auto &f : formats)
        for (const std::size_t shift : {std::size_t{0}, std::size_t{1}, std::size_t{2}})
            for (const std::size_t n : {std::size_t{0}, std::size_t{1}, std::size_t{2}, std::size_t{3}, std::size_t{5}, std::size_t{255}, 131072 / f.bytes}) {
                // exact-size source copy, so an over-read is visible to a sanitizer
                const std::vector<std::uint8_t> exact(src.begin() + static_cast<std::ptrdiff_t>(shift), src.begin() + static_cast<std::ptrdiff_t>(shift + n * f.bytes));
                std::vector<Vec4> d(n + 2, Vec4{{1, 2, 3, 4}}), rd(d);
                (ref.*f.fn)(rd.data(), exact.data(), n);
                (t.*f.fn)(d.data(), exact.data(), n);
                compared += n * 4;
                if (std::memcmp(d.data(), rd.data(), d.size() * 16) != 0) fail(name(t.isa), f.what, n);
            }
}

void spu(const KernelTable &t) {
    const KernelTable &ref = scalar_table();
    Random r;
    std::vector<std::int16_t> s(65536);
    for (std::size_t i = 0; i < s.size(); ++i) s[i] = static_cast<std::int16_t>(i);
    const std::int16_t volumes[] = {-32768, -32767, -1, 0, 1, 2, 12345, 32767};
    for (const std::int16_t vl : volumes)
        for (const std::int16_t vr : volumes)
            for (const std::size_t n : {std::size_t{1}, std::size_t{7}, std::size_t{8}, std::size_t{9}, std::size_t{31}, s.size()}) {
                std::vector<std::int32_t> l(n + 1), rr(n + 1);
                for (std::size_t i = 0; i <= n; ++i) {
                    l[i] = static_cast<std::int32_t>(r.next() >> (32 + i % 17));
                    rr[i] = static_cast<std::int32_t>(r.next());
                }
                std::vector<std::int32_t> l2(l), r2(rr);
                std::vector<std::int16_t> o(n * 2 + 1, 7), o2(o);
                ref.spu_mix(l.data(), rr.data(), s.data(), vl, vr, n);
                t.spu_mix(l2.data(), r2.data(), s.data(), vl, vr, n);
                ref.spu_saturate(o.data(), l.data(), rr.data(), n);
                t.spu_saturate(o2.data(), l2.data(), r2.data(), n);
                compared += n * 4;
                if (l != l2 || rr != r2 || o != o2) fail(name(t.isa), "spu", n);
            }
}

void known_values() {
    const auto expect = [](bool ok, const char *what) {
        ++compared;
        if (!ok) fail("reference", what, 0);
    };
    using namespace num;
    expect(add(0x3F800000u, 0x3F800000u).bits == 0x40000000u, "1 + 1");
    expect(add(0x7F800000u, 0x7F800000u).bits == 0x7FFFFFFFu && add(0x7F800000u, 0x7F800000u).flags == kOverflow, "2^128 + 2^128 saturates");
    expect(sub(0x7F800000u, 0x7F000000u).bits == 0x7F000000u, "exponent 255 is an ordinary number");
    expect(add(1u, 0x3F800000u).bits == 0x3F800000u, "a denormal is zero");
    expect(mul(0x00800000u, 0x3F000000u).flags == (kZero | kUnderflow), "2^-126 / 2 underflows to zero");
    expect(mul(0x80800000u, 0x3F000000u).bits == 0x80000000u, "an underflow keeps the sign");
    expect(sub(0x3F800000u, 0x3F800000u).bits == 0u && add(0x80000000u, 0x80000000u).bits == 0x80000000u, "signs of zero");
    expect(mul(0x3F800001u, 0x3F800001u).bits == 0x3F800002u && mul(0x3FFFFFFFu, 0x3FFFFFFFu).bits == 0x407FFFFEu, "products truncate");
    // 1 - (2^-24 + 2^-47): exact truncation gives 0x3F7FFFFE, the one-guard-bit adder 0x3F7FFFFF.
    expect(sub(0x3F800000u, 0x33800001u).bits == 0x3F7FFFFFu, "the adder drops the alignment bits (not IEEE truncation)");
}

void independent_reference([[maybe_unused]] int count) {
#if defined(T5_HAVE_PS2WR)
    Random r;
    for (int i = 0; i < count; ++i) {
        const std::uint32_t a = number(r, 0x3F800000u), b = number(r, a);
        compared += 3;
        if (num::add(a, b).bits != ps2::fp::add(a, b)) fail("ps2-web-recomp", "add", a);
        if (num::sub(a, b).bits != ps2::fp::sub(a, b)) fail("ps2-web-recomp", "sub", a);
        if (num::mul(a, b).bits != ps2::fp::mul(a, b)) fail("ps2-web-recomp", "mul", a);
    }
    // MAX and MINI move integer constants in VU microcode (Tekken 5 builds GIF tags so): every bit survives, also of
    // a denormal. Expected value: the sign-magnitude numbers compared as integers.
    const std::uint32_t edge[] = {0u, 0x80000000u, 1u, 0x80000001u, 0x412u, 0x80000412u, 0x7FFFFFu, 0x800000u, 0x3F800000u, 0xBF800000u, 0x7FFFFFFFu, 0xFFFFFFFFu};
    const auto magnitude = [](std::uint32_t x) {
        const auto m = static_cast<std::int64_t>(x & 0x7FFFFFFFu);
        return (x >> 31) != 0u ? -m : m;
    };
    for (const std::uint32_t a : edge)
        for (const std::uint32_t b : edge) {
            if (magnitude(a) == magnitude(b) && a != b) continue;  // +0 against -0: not known from hardware
            compared += 2;
            if (ps2::fp::max(a, b) != (magnitude(a) >= magnitude(b) ? a : b)) fail("ps2-web-recomp", "max", a);
            if (ps2::fp::min(a, b) != (magnitude(a) <= magnitude(b) ? a : b)) fail("ps2-web-recomp", "min", a);
        }
    std::printf("reference compared with ps2-web-recomp fpu.hpp\n");
#else
    std::printf("SKIPPED: ps2-web-recomp not fetched\n");
#endif
}

}

int main(int argc, char **argv) {
    if (argc == 3 && !std::strcmp(argv[1], "--active")) {
        try {
            std::printf("active: %s\n", name(active().isa));
            return std::strcmp(name(active().isa), argv[2]) ? 1 : 0;
        } catch (const std::exception &e) {
            std::printf("%s\n", e.what());
            return 1;
        }
    }
    inject = argc == 2 && !std::strcmp(argv[1], "--inject");
    const bool quick = argc == 2 && !std::strcmp(argv[1], "--quick");
    const CpuFeatures cpu = detect();
    std::printf("cpu: %s | %u logical | L3 %u KiB | sse4.1 %d avx2 %d fma %d avx512 %d neon %d | default %s\n", cpu.brand.c_str(), cpu.logical_cpus, cpu.l3_kib, cpu.usable(Isa::Sse41),
                cpu.usable(Isa::Avx2), cpu.fma, cpu.usable(Isa::Avx512), cpu.neon, name(active().isa));
    known_values();
    if (!inject) independent_reference(quick ? 200'000 : 20'000'000);
    for (int i = 0; i < kIsaCount; ++i) {
        const KernelTable *t = table_for(static_cast<Isa>(i), cpu);
        if (!t) {
            std::printf("%s: not available here\n", name(static_cast<Isa>(i)));
            continue;
        }
        const std::uint64_t before = compared;
        vu(*t, inject ? 2 : quick ? 20 : 2000);
        unpack(*t);
        spu(*t);
        std::printf("%s: %llu values compared\n", name(t->isa), static_cast<unsigned long long>(compared - before));
    }
    std::printf("%llu values, %llu failures\n", static_cast<unsigned long long>(compared), static_cast<unsigned long long>(failures));
    return failures ? 1 : 0;
}
