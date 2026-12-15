// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Built with -msse4.1. Everything but the table accessor has internal linkage: no inline function of this file
// may become a COMDAT shared with the base path (tools/isa_gate.py checks it).
#include "simd/kernels.hpp"

#include <smmintrin.h>

namespace t5::simd {
namespace {

struct Wide {
    __m128d lo, hi;
};
struct Packed {
    __m128i bits, under, over;
};

inline __m128i sign_of(__m128i x) { return _mm_slli_epi32(_mm_srli_epi32(x, 31), 31); }
inline __m128i mag_of(__m128i x) { return _mm_and_si128(x, _mm_set1_epi32(0x7FFFFFFF)); }

inline __m128d widen2(__m128i mag, __m128i sign, __m128i bias) {
    const __m128i m = _mm_slli_epi64(_mm_cvtepu32_epi64(mag), 29);
    const __m128i b = _mm_slli_epi64(_mm_cvtepu32_epi64(bias), 52);
    const __m128i s = _mm_slli_epi64(_mm_cvtepu32_epi64(sign), 32);
    return _mm_castsi128_pd(_mm_or_si128(_mm_add_epi64(m, b), s));
}

// PS2 single -> binary64, exact over the whole range (exponent 255 is an ordinary number, denormals are zero).
inline Wide widen(__m128i x) {
    const __m128i normal = _mm_cmpgt_epi32(mag_of(x), _mm_set1_epi32(0x7FFFFF));
    const __m128i mag = _mm_and_si128(mag_of(x), normal), sign = sign_of(x);
    const __m128i bias = _mm_and_si128(normal, _mm_set1_epi32(896));
    return {widen2(mag, sign, bias), widen2(_mm_srli_si128(mag, 8), _mm_srli_si128(sign, 8), _mm_srli_si128(bias, 8))};
}

inline __m128i join(__m128d lo, __m128d hi) {
    return _mm_castps_si128(_mm_shuffle_ps(_mm_castpd_ps(lo), _mm_castpd_ps(hi), _MM_SHUFFLE(2, 0, 2, 0)));
}

inline __m128d narrow2(__m128d mag) {
    return _mm_castsi128_pd(_mm_sub_epi64(_mm_srli_epi64(_mm_castpd_si128(mag), 29), _mm_set1_epi64x(0x1C0000000ll)));
}

// Exact binary64 -> PS2 single by cutting the bit pattern: independent of MXCSR.
inline Packed narrow(Wide r, __m128i sign) {
    const __m128d abs = _mm_castsi128_pd(_mm_set1_epi64x(0x7FFFFFFFFFFFFFFFll));
    const __m128d tiny = _mm_castsi128_pd(_mm_set1_epi64x(0x3810000000000000ll));  // 2^-126
    const __m128d huge = _mm_castsi128_pd(_mm_set1_epi64x(0x4800000000000000ll));  // 2^129
    const __m128d top = _mm_castsi128_pd(_mm_set1_epi64x(0x47FFFFFFE0000000ll));   // 0x7FFFFFFF as a PS2 number
    const __m128d lo = _mm_and_pd(r.lo, abs), hi = _mm_and_pd(r.hi, abs), zero = _mm_setzero_pd();
    const __m128i small = join(_mm_cmplt_pd(lo, tiny), _mm_cmplt_pd(hi, tiny));
    const __m128i nonzero = join(_mm_cmpneq_pd(lo, zero), _mm_cmpneq_pd(hi, zero));
    const __m128i over = join(_mm_cmpge_pd(lo, huge), _mm_cmpge_pd(hi, huge));
    const __m128i mag = join(narrow2(_mm_min_pd(lo, top)), narrow2(_mm_min_pd(hi, top)));
    return {_mm_or_si128(_mm_andnot_si128(small, mag), sign), _mm_and_si128(small, nonzero), over};
}

inline std::uint16_t mac(const Packed &p) {
    const __m128i zero = _mm_cmpeq_epi32(mag_of(p.bits), _mm_setzero_si128());
    const __m128i zs = _mm_packs_epi32(zero, _mm_srai_epi32(p.bits, 31)), uo = _mm_packs_epi32(p.under, p.over);
    const __m128i order = _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
    return static_cast<std::uint16_t>(_mm_movemask_epi8(_mm_shuffle_epi8(_mm_packs_epi16(zs, uo), order)));
}

inline Packed mul4(__m128i a, __m128i b) {
    const Wide x = widen(a), y = widen(b);
    return narrow({_mm_mul_pd(x.lo, y.lo), _mm_mul_pd(x.hi, y.hi)}, sign_of(_mm_xor_si128(a, b)));
}

inline Packed add4(__m128i a, __m128i b) {
    const __m128i swap = _mm_cmpgt_epi32(mag_of(b), mag_of(a));
    const __m128i big = _mm_blendv_epi8(a, b, swap), little = _mm_blendv_epi8(b, a, swap);
    const __m128i d = _mm_sub_epi32(_mm_srli_epi32(mag_of(big), 23), _mm_srli_epi32(mag_of(little), 23));
    // Clear the d-1 low bits. 1 << (d-1) is built as a float exponent: SSE has no per-lane shift.
    const __m128i one = _mm_set1_epi32(1);
    const __m128i count = _mm_min_epi32(_mm_max_epi32(_mm_sub_epi32(d, one), _mm_setzero_si128()), _mm_set1_epi32(24));
    const __m128i unit = _mm_cvttps_epi32(_mm_castsi128_ps(_mm_slli_epi32(_mm_add_epi32(count, _mm_set1_epi32(127)), 23)));
    const __m128i keep = _mm_and_si128(_mm_sub_epi32(_mm_setzero_si128(), unit), _mm_cmplt_epi32(d, _mm_set1_epi32(25)));
    const __m128i aligned = _mm_or_si128(_mm_and_si128(little, keep), sign_of(little));
    const Wide x = widen(big), y = widen(aligned);
    const Wide r{_mm_add_pd(x.lo, y.lo), _mm_add_pd(x.hi, y.hi)};
    // Sign: the larger operand's; a zero result is negative only for (-0) + (-0), whatever the host rounding mode.
    const __m128i zero = join(_mm_cmpeq_pd(r.lo, _mm_setzero_pd()), _mm_cmpeq_pd(r.hi, _mm_setzero_pd()));
    return narrow(r, sign_of(_mm_blendv_epi8(big, _mm_and_si128(a, b), zero)));
}

#include "simd/vu_loops.inl"

inline __m128i load4(const std::uint8_t *p) {
    int v;
    __builtin_memcpy(&v, p, 4);
    return _mm_cvtsi32_si128(v);
}

template <typename F>
inline void each(Vec4 *d, const std::uint8_t *s, std::size_t n, std::size_t bytes, F f) {
    for (std::size_t i = 0; i < n; ++i) put(d + i, f(s + i * bytes));
}

void v4_32(Vec4 *d, const std::uint8_t *s, std::size_t n) { each(d, s, n, 16, [](const std::uint8_t *p) { return loadu(p); }); }
void v4_16s(Vec4 *d, const std::uint8_t *s, std::size_t n) { each(d, s, n, 8, [](const std::uint8_t *p) { return _mm_cvtepi16_epi32(load8(p)); }); }
void v4_16u(Vec4 *d, const std::uint8_t *s, std::size_t n) { each(d, s, n, 8, [](const std::uint8_t *p) { return _mm_cvtepu16_epi32(load8(p)); }); }
void v4_8s(Vec4 *d, const std::uint8_t *s, std::size_t n) { each(d, s, n, 4, [](const std::uint8_t *p) { return _mm_cvtepi8_epi32(load4(p)); }); }
void v4_8u(Vec4 *d, const std::uint8_t *s, std::size_t n) { each(d, s, n, 4, [](const std::uint8_t *p) { return _mm_cvtepu8_epi32(load4(p)); }); }

// The multiply moves each field to the top of bits 8..15 of its lane; the mask and the shift finish it.
void v4_5(Vec4 *d, const std::uint8_t *s, std::size_t n) {
    each(d, s, n, 2, [](const std::uint8_t *p) {
        std::uint16_t v;
        __builtin_memcpy(&v, p, 2);
        const __m128i x = _mm_mullo_epi32(_mm_set1_epi32(v), _mm_setr_epi32(1 << 11, 1 << 6, 1 << 1, 1));
        return _mm_srli_epi32(_mm_and_si128(x, _mm_setr_epi32(0xF800, 0xF800, 0xF800, 0x8000)), 8);
    });
}

inline void accumulate(std::int32_t *p, __m128i low, __m128i high) {
    __m128i *q = reinterpret_cast<__m128i *>(p);
    _mm_storeu_si128(q, _mm_add_epi32(_mm_loadu_si128(q), _mm_srai_epi32(_mm_unpacklo_epi16(low, high), 15)));
    _mm_storeu_si128(q + 1, _mm_add_epi32(_mm_loadu_si128(q + 1), _mm_srai_epi32(_mm_unpackhi_epi16(low, high), 15)));
}

void mix(std::int32_t *l, std::int32_t *r, const std::int16_t *s, std::int16_t vl, std::int16_t vr, std::size_t n) {
    const __m128i a = _mm_set1_epi16(vl), b = _mm_set1_epi16(vr);
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        const __m128i x = _mm_loadu_si128(reinterpret_cast<const __m128i *>(s + i));
        accumulate(l + i, _mm_mullo_epi16(x, a), _mm_mulhi_epi16(x, a));
        accumulate(r + i, _mm_mullo_epi16(x, b), _mm_mulhi_epi16(x, b));
    }
    if (i < n) scalar_table().spu_mix(l + i, r + i, s + i, vl, vr, n - i);
}

void saturate(std::int16_t *out, const std::int32_t *l, const std::int32_t *r, std::size_t n) {
    std::size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i *>(l + i)), b = _mm_loadu_si128(reinterpret_cast<const __m128i *>(r + i));
        _mm_storeu_si128(reinterpret_cast<__m128i *>(out + i * 2), _mm_packs_epi32(_mm_unpacklo_epi32(a, b), _mm_unpackhi_epi32(a, b)));
    }
    if (i < n) scalar_table().spu_saturate(out + i * 2, l + i, r + i, n - i);
}

}

const KernelTable &sse41_table() {
    static constexpr KernelTable t{Isa::Sse41, vu_add, vu_sub, vu_mul, vu_madd, v4_32, v4_16s, v4_16u, v4_8s, v4_8u, v4_5, mix, saturate};
    return t;
}

}
