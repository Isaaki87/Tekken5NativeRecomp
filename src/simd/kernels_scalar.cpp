// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "numeric/ps2float.hpp"
#include "simd/kernels.hpp"

#include <cstring>

namespace t5::simd {
namespace {

constexpr unsigned mac_bits(unsigned flags, int lane) {
    return ((flags & 1u) | ((flags & 2u) << 3) | ((flags & 4u) << 6) | ((flags & 8u) << 9)) << (3 - lane);
}

template <num::Result (*Op)(std::uint32_t, std::uint32_t)>
void binary(Vec4 *dst, std::uint16_t *mac, const Vec4 *a, const Vec4 *b, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        unsigned m = 0;
        for (int k = 0; k < 4; ++k) {
            const num::Result r = Op(a[i].w[k], b[i].w[k]);
            dst[i].w[k] = r.bits;
            m |= mac_bits(r.flags, k);
        }
        mac[i] = static_cast<std::uint16_t>(m);
    }
}

void madd(Vec4 *dst, std::uint16_t *mac, const Vec4 *acc, const Vec4 *a, const Vec4 *b, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        unsigned m = 0;
        for (int k = 0; k < 4; ++k) {
            const num::Result r = num::madd(acc[i].w[k], a[i].w[k], b[i].w[k]);
            dst[i].w[k] = r.bits;
            m |= mac_bits(r.flags, k);
        }
        mac[i] = static_cast<std::uint16_t>(m);
    }
}

template <typename T>
void unpack(Vec4 *dst, const std::uint8_t *src, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t k = 0; k < 4; ++k) {
            T v;
            std::memcpy(&v, src + (i * 4 + k) * sizeof v, sizeof v);
            dst[i].w[k] = static_cast<std::uint32_t>(static_cast<std::int32_t>(v));
        }
}

void unpack_v4_5(Vec4 *dst, const std::uint8_t *src, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        std::uint16_t half;
        std::memcpy(&half, src + i * 2, 2);
        const std::uint32_t v = half;
        dst[i] = {{(v & 31u) << 3, ((v >> 5) & 31u) << 3, ((v >> 10) & 31u) << 3, (v >> 15) << 7}};
    }
}

std::int32_t wrap_add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

void mix(std::int32_t *l, std::int32_t *r, const std::int16_t *s, std::int16_t vl, std::int16_t vr, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        l[i] = wrap_add(l[i], (s[i] * vl) >> 15);
        r[i] = wrap_add(r[i], (s[i] * vr) >> 15);
    }
}

std::int16_t sat(std::int32_t v) { return static_cast<std::int16_t>(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }

void saturate(std::int16_t *out, const std::int32_t *l, const std::int32_t *r, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        out[i * 2] = sat(l[i]);
        out[i * 2 + 1] = sat(r[i]);
    }
}

}

const KernelTable &scalar_table() {
    static constexpr KernelTable t{Isa::Scalar, binary<num::add>, binary<num::sub>, binary<num::mul>, madd,
                                   unpack<std::uint32_t>, unpack<std::int16_t>, unpack<std::uint16_t>, unpack<std::int8_t>, unpack<std::uint8_t>, unpack_v4_5,
                                   mix, saturate};
    return t;
}

}
