// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Built with -mavx2 and without FMA: a PS2 multiply-add has two roundings. Linkage rule as in kernels_sse41.cpp.
#include "simd/kernels.hpp"

#include <immintrin.h>

namespace t5::simd {
namespace {

struct Packed {
    __m128i bits, under, over;
};

inline __m128i sign_of(__m128i x) { return _mm_slli_epi32(_mm_srli_epi32(x, 31), 31); }
inline __m128i mag_of(__m128i x) { return _mm_and_si128(x, _mm_set1_epi32(0x7FFFFFFF)); }

// PS2 single -> binary64, exact over the whole range (exponent 255 is an ordinary number, denormals are zero).
inline __m256d widen(__m128i x) {
    const __m256i normal = _mm256_cvtepi32_epi64(_mm_cmpgt_epi32(mag_of(x), _mm_set1_epi32(0x7FFFFF)));
    const __m256i m = _mm256_add_epi64(_mm256_slli_epi64(_mm256_cvtepu32_epi64(mag_of(x)), 29), _mm256_set1_epi64x(896ll << 52));
    const __m256i s = _mm256_slli_epi64(_mm256_cvtepu32_epi64(sign_of(x)), 32);
    return _mm256_castsi256_pd(_mm256_or_si256(_mm256_and_si256(m, normal), s));
}

inline __m128i low32(__m256i v) { return _mm256_castsi256_si128(_mm256_permutevar8x32_epi32(v, _mm256_setr_epi32(0, 2, 4, 6, 0, 0, 0, 0))); }
inline __m128i low32(__m256d v) { return low32(_mm256_castpd_si256(v)); }
inline __m256d pattern(long long bits) { return _mm256_castsi256_pd(_mm256_set1_epi64x(bits)); }

// Exact binary64 -> PS2 single by cutting the bit pattern: independent of MXCSR.
inline Packed narrow(__m256d r, __m128i sign) {
    const __m256d mag = _mm256_and_pd(r, pattern(0x7FFFFFFFFFFFFFFFll));
    const __m128i small = low32(_mm256_cmp_pd(mag, pattern(0x3810000000000000ll), _CMP_LT_OQ));  // < 2^-126
    const __m128i nonzero = low32(_mm256_cmp_pd(mag, _mm256_setzero_pd(), _CMP_NEQ_OQ));
    const __m128i over = low32(_mm256_cmp_pd(mag, pattern(0x4800000000000000ll), _CMP_GE_OQ));   // >= 2^129
    const __m256d clamped = _mm256_min_pd(mag, pattern(0x47FFFFFFE0000000ll));
    const __m256i n = _mm256_sub_epi64(_mm256_srli_epi64(_mm256_castpd_si256(clamped), 29), _mm256_set1_epi64x(0x1C0000000ll));
    return {_mm_or_si128(_mm_andnot_si128(small, low32(n)), sign), _mm_and_si128(small, nonzero), over};
}

inline std::uint16_t mac(const Packed &p) {
    const __m128i zero = _mm_cmpeq_epi32(mag_of(p.bits), _mm_setzero_si128());
    const __m128i zs = _mm_packs_epi32(zero, _mm_srai_epi32(p.bits, 31)), uo = _mm_packs_epi32(p.under, p.over);
    const __m128i order = _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
    return static_cast<std::uint16_t>(_mm_movemask_epi8(_mm_shuffle_epi8(_mm_packs_epi16(zs, uo), order)));
}

inline Packed mul4(__m128i a, __m128i b) { return narrow(_mm256_mul_pd(widen(a), widen(b)), sign_of(_mm_xor_si128(a, b))); }

inline Packed add4(__m128i a, __m128i b) {
    const __m128i swap = _mm_cmpgt_epi32(mag_of(b), mag_of(a));
    const __m128i big = _mm_blendv_epi8(a, b, swap), little = _mm_blendv_epi8(b, a, swap);
    const __m128i d = _mm_sub_epi32(_mm_srli_epi32(mag_of(big), 23), _mm_srli_epi32(mag_of(little), 23));
    const __m128i count = _mm_max_epi32(_mm_sub_epi32(d, _mm_set1_epi32(1)), _mm_setzero_si128());
    const __m128i keep = _mm_and_si128(_mm_sllv_epi32(_mm_set1_epi32(-1), count), _mm_cmpgt_epi32(_mm_set1_epi32(25), d));
    const __m128i aligned = _mm_or_si128(_mm_and_si128(little, keep), sign_of(little));
    const __m256d r = _mm256_add_pd(widen(big), widen(aligned));
    const __m128i zero = low32(_mm256_cmp_pd(r, _mm256_setzero_pd(), _CMP_EQ_OQ));
    return narrow(r, sign_of(_mm_blendv_epi8(big, _mm_and_si128(a, b), zero)));
}

#include "simd/vu_loops.inl"

// Two quadwords per iteration; an odd last one goes through the scalar reference.
template <typename F>
inline void pairs(Vec4 *d, const std::uint8_t *s, std::size_t n, std::size_t bytes, VifUnpack tail, F f) {
    std::size_t i = 0;
    for (; i + 2 <= n; i += 2) _mm256_storeu_si256(reinterpret_cast<__m256i *>(d + i), f(s + i * bytes));
    if (i < n) tail(d + i, s + i * bytes, 1);
}

void v4_32(Vec4 *d, const std::uint8_t *s, std::size_t n) {
    pairs(d, s, n, 16, scalar_table().unpack_v4_32, [](const std::uint8_t *p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)); });
}
void v4_16s(Vec4 *d, const std::uint8_t *s, std::size_t n) {
    pairs(d, s, n, 8, scalar_table().unpack_v4_16s, [](const std::uint8_t *p) { return _mm256_cvtepi16_epi32(loadu(p)); });
}
void v4_16u(Vec4 *d, const std::uint8_t *s, std::size_t n) {
    pairs(d, s, n, 8, scalar_table().unpack_v4_16u, [](const std::uint8_t *p) { return _mm256_cvtepu16_epi32(loadu(p)); });
}
void v4_8s(Vec4 *d, const std::uint8_t *s, std::size_t n) {
    pairs(d, s, n, 4, scalar_table().unpack_v4_8s, [](const std::uint8_t *p) { return _mm256_cvtepi8_epi32(load8(p)); });
}
void v4_8u(Vec4 *d, const std::uint8_t *s, std::size_t n) {
    pairs(d, s, n, 4, scalar_table().unpack_v4_8u, [](const std::uint8_t *p) { return _mm256_cvtepu8_epi32(load8(p)); });
}
void v4_5(Vec4 *d, const std::uint8_t *s, std::size_t n) {
    pairs(d, s, n, 2, scalar_table().unpack_v4_5, [](const std::uint8_t *p) {
        std::uint16_t v[2];
        __builtin_memcpy(v, p, 4);
        const __m256i x = _mm256_setr_epi32(v[0], v[0], v[0], v[0], v[1], v[1], v[1], v[1]);
        const __m256i y = _mm256_sllv_epi32(x, _mm256_setr_epi32(11, 6, 1, 0, 11, 6, 1, 0));
        return _mm256_srli_epi32(_mm256_and_si256(y, _mm256_setr_epi32(0xF800, 0xF800, 0xF800, 0x8000, 0xF800, 0xF800, 0xF800, 0x8000)), 8);
    });
}

void mix(std::int32_t *l, std::int32_t *r, const std::int16_t *s, std::int16_t vl, std::int16_t vr, std::size_t n) {
    const __m256i a = _mm256_set1_epi32(vl), b = _mm256_set1_epi32(vr);
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        // Zero-extended samples: PMADDWD multiplies the signed low halves and adds zero, the exact product.
        const __m256i x = _mm256_cvtepu16_epi32(_mm_loadu_si128(reinterpret_cast<const __m128i *>(s + i)));
        __m256i *pl = reinterpret_cast<__m256i *>(l + i), *pr = reinterpret_cast<__m256i *>(r + i);
        _mm256_storeu_si256(pl, _mm256_add_epi32(_mm256_loadu_si256(pl), _mm256_srai_epi32(_mm256_madd_epi16(x, a), 15)));
        _mm256_storeu_si256(pr, _mm256_add_epi32(_mm256_loadu_si256(pr), _mm256_srai_epi32(_mm256_madd_epi16(x, b), 15)));
    }
    if (i < n) scalar_table().spu_mix(l + i, r + i, s + i, vl, vr, n - i);
}

void saturate(std::int16_t *out, const std::int32_t *l, const std::int32_t *r, std::size_t n) {
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        const __m256i a = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(l + i)), b = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(r + i));
        _mm256_storeu_si256(reinterpret_cast<__m256i *>(out + i * 2), _mm256_packs_epi32(_mm256_unpacklo_epi32(a, b), _mm256_unpackhi_epi32(a, b)));
    }
    if (i < n) scalar_table().spu_saturate(out + i * 2, l + i, r + i, n - i);
}

}

const KernelTable &avx2_table() {
    static constexpr KernelTable t{Isa::Avx2, vu_add, vu_sub, vu_mul, vu_madd, v4_32, v4_16s, v4_16u, v4_8s, v4_8u, v4_5, mix, saturate};
    return t;
}

}
