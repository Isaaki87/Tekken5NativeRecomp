// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// COP2: the vector arithmetic against the plain reference, bit for bit (result, MAC, STATUS), over special values
// crossed with each other and random ones. cop2_diff [millions] [--inject]. Also times both.
#include "ps2/vu.hpp"

#include <cfenv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace ps2;

namespace {

std::uint64_t g_state = 0x9E3779B97F4A7C15ull;
std::uint32_t next() {
    g_state ^= g_state << 13;
    g_state ^= g_state >> 7;
    g_state ^= g_state << 17;
    return static_cast<std::uint32_t>(g_state >> 16);
}
std::uint32_t value() {
    static constexpr std::uint32_t kSpecial[] = {0, 1, 0x7FFFFF, 0x800000, 0x800001, 0x3F800000, 0x3F7FFFFF, 0x3F800001, 0x40000000, 0x7F7FFFFF, 0x7F800000, 0x7F800001, 0x7FFFFFFF, 0x7F000000, 0x4B800000, 0x4B7FFFFF, 0x33800000};
    const std::uint32_t r = next();
    switch (r & 7u) {
    case 0: return kSpecial[next() % (sizeof kSpecial / 4)] | (next() & 0x80000000u);
    case 1: return next();
    default: return (next() & 0x807FFFFFu) | ((96u + next() % 64u) << 23);  // exponents that interact
    }
}
Reg128 four() {
    Reg128 r;
    for (auto &w : r.w) w = value();
    return r;
}

std::uint64_t g_cases, g_bad;
bool g_inject;

template <vu::Op op>
void one(const Reg128 &old, const Reg128 &acc, const Reg128 &s, const Reg128 &t, unsigned dest, std::uint32_t status) {
    Vu0Regs a{}, b{};
    a.status = b.status = status;
    const Reg128 r = vu::reference<op>(old, acc, s, t, dest);
    vu::macro_flags(a, r, dest);
    Reg128 f = vu::vector<op>(old, acc, s, t, dest);
    if (g_inject && g_cases == 1000) f.w[2] ^= 1u;
    vu::vector_flags(b, f, dest);
    ++g_cases;
    if (std::memcmp(&r, &f, 16) || a.mac != b.mac || a.status != b.status) {
        if (++g_bad <= 5)
            std::printf("MISMATCH op %u dest %X: acc %08X s %08X t %08X -> %08X, reference %08X; mac %04X/%04X status %03X/%03X\n", static_cast<unsigned>(op), dest, acc.w[0], s.w[0], t.w[0], f.w[0], r.w[0], b.mac,
                        a.mac, b.status, a.status);
    }
}
void all(const Reg128 &old, const Reg128 &acc, const Reg128 &s, const Reg128 &t, unsigned dest, std::uint32_t status) {
    one<vu::Op::Add>(old, acc, s, t, dest, status);
    one<vu::Op::Sub>(old, acc, s, t, dest, status);
    one<vu::Op::Mul>(old, acc, s, t, dest, status);
    one<vu::Op::Madd>(old, acc, s, t, dest, status);
    one<vu::Op::Msub>(old, acc, s, t, dest, status);
}

template <vu::Op op, bool fast>
double nanoseconds() {
    Reg128 in[64];
    for (auto &r : in)
        for (auto &w : r.w) w = (next() & 0x807FFFFFu) | ((120u + next() % 12u) << 23);
    Vu0Regs v{};
    v.acc = in[0];
    const auto t0 = std::chrono::steady_clock::now();
    constexpr int kTurns = 4000000;
    for (int i = 0; i < kTurns; ++i) {
        const Reg128 r = fast ? vu::vector<op>(v.vf[1], in[(i + 7) & 63], in[i & 63], in[(i * 5 + 1) & 63], 15) : vu::reference<op>(v.vf[1], in[(i + 7) & 63], in[i & 63], in[(i * 5 + 1) & 63], 15);
        if (fast) vu::vector_flags(v, r, 15);
        else vu::macro_flags(v, r, 15);
        v.vf[1] = r;
        asm volatile("" : : "r"(&v) : "memory");
    }
    return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / kTurns;
}

}

int main(int argc, char **argv) {
    const double millions = argc > 1 ? std::atof(argv[1]) : 20;
    g_inject = argc > 2 && !std::strcmp(argv[2], "--inject");
    // Every exponent distance with every sign, around the carries.
    for (std::uint32_t ea = 0; ea < 256; ++ea)
        for (std::uint32_t eb = 0; eb < 256; ++eb) {
            Reg128 s, t;
            static constexpr std::uint32_t kS[4] = {0x000000, 0x7FFFFF, 0x80000000, 0x807FFFFF}, kT[4] = {0x7FFFFF, 0x80000001, 0x000001, 0x80000000};
            for (int i = 0; i < 4; ++i) {
                s.w[i] = kS[i] | (ea << 23);
                t.w[i] = kT[i] | (eb << 23);
            }
            all(s, t, s, t, 15, 0);
            all(s, s, t, s, 15, 0xFFF);
        }
    for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        std::fesetround(mode);  // the result must not depend on it
        for (std::uint64_t n = 0; n < static_cast<std::uint64_t>(millions * 250000); ++n) all(four(), four(), four(), four(), next() & 15u, next() & 0xFFFu);
    }
    std::fesetround(FE_TONEAREST);
    std::printf("%llu quadword cases, %llu mismatches\n", static_cast<unsigned long long>(g_cases), static_cast<unsigned long long>(g_bad));
    std::printf("ns/op reference|vector: add %.2f|%.2f mul %.2f|%.2f madd %.2f|%.2f\n", nanoseconds<vu::Op::Add, false>(), nanoseconds<vu::Op::Add, true>(), nanoseconds<vu::Op::Mul, false>(), nanoseconds<vu::Op::Mul, true>(),
                nanoseconds<vu::Op::Madd, false>(), nanoseconds<vu::Op::Madd, true>());
    return g_bad ? 1 : 0;
}
