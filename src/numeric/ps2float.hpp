// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Scalar reference of the PS2 single-precision arithmetic (docs/ESPECIFICACION_NUMERICA.md).
// Integer arithmetic only: the host's rounding mode, FMA contraction and denormal modes cannot change it.
#pragma once
#include <bit>
#include <cstdint>

namespace t5::num {

inline constexpr std::uint32_t kSign = 0x80000000u, kMag = 0x7FFFFFFFu;

enum : unsigned { kZero = 1u, kNegative = 2u, kUnderflow = 4u, kOverflow = 8u };

struct Result {
    std::uint32_t bits;
    unsigned flags;
};

constexpr int exponent(std::uint32_t x) { return static_cast<int>((x >> 23) & 255u); }
constexpr std::uint32_t significand(std::uint32_t x) { return exponent(x) ? (x & 0x7FFFFFu) | 0x800000u : 0u; }

// |value| = magnitude * 2^(scale - 150); anything below the 24 leading bits is discarded (truncation).
constexpr Result round_to_ps2(bool negative, std::uint64_t magnitude, int scale) {
    const std::uint32_t sign = negative ? kSign : 0u;
    const unsigned s = negative ? kNegative : 0u;
    if (!magnitude) return {sign, s | kZero};
    const int top = 63 - std::countl_zero(magnitude);
    const int e = scale + top - 23;
    if (e > 255) return {sign | kMag, s | kOverflow};
    if (e < 1) return {sign, s | kZero | kUnderflow};
    const std::uint64_t m = top >= 23 ? magnitude >> (top - 23) : magnitude << (23 - top);
    return {sign | (static_cast<std::uint32_t>(e) << 23) | (static_cast<std::uint32_t>(m) & 0x7FFFFFu), s};
}

// The adder keeps ONE guard bit when it aligns the smaller operand: with an exponent distance d, the d-1 low
// bits of its significand are lost before the sum. This is not IEEE round-toward-zero.
constexpr Result add(std::uint32_t a, std::uint32_t b) {
    if ((a & kMag) < (b & kMag)) {
        const std::uint32_t t = a;
        a = b;
        b = t;
    }
    const std::uint64_t ma = significand(a);
    std::uint64_t mb = significand(b);
    if (!ma) return round_to_ps2((a & b & kSign) != 0, 0, 0);
    if (!mb) return round_to_ps2((a & kSign) != 0, ma, exponent(a));
    const int d = exponent(a) - exponent(b);
    if (d > 24) return round_to_ps2((a & kSign) != 0, ma, exponent(a));
    if (d > 1) mb &= ~((std::uint64_t{1} << (d - 1)) - 1);
    const std::uint64_t wide = ma << d;
    const std::uint64_t m = ((a ^ b) & kSign) ? wide - mb : wide + mb;
    return round_to_ps2(m != 0 && (a & kSign) != 0, m, exponent(b));
}

constexpr Result sub(std::uint32_t a, std::uint32_t b) { return add(a, b ^ kSign); }

constexpr Result mul(std::uint32_t a, std::uint32_t b) {
    return round_to_ps2(((a ^ b) & kSign) != 0, std::uint64_t{significand(a)} * significand(b), exponent(a) + exponent(b) - 150);
}

// Two roundings, never fused: the product is truncated and saturated before the sum.
constexpr Result madd(std::uint32_t acc, std::uint32_t a, std::uint32_t b) { return add(acc, mul(a, b).bits); }

}
