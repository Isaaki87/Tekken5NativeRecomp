// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Included inside the anonymous namespace of each x86 kernel file, after its Packed, mac, add4 and mul4.

inline __m128i get(const Vec4 *p) { return _mm_load_si128(reinterpret_cast<const __m128i *>(p)); }
inline void put(Vec4 *p, __m128i v) { _mm_store_si128(reinterpret_cast<__m128i *>(p), v); }
inline __m128i loadu(const std::uint8_t *p) { return _mm_loadu_si128(reinterpret_cast<const __m128i *>(p)); }
inline __m128i load8(const std::uint8_t *p) { return _mm_loadl_epi64(reinterpret_cast<const __m128i *>(p)); }

void vu_add(Vec4 *d, std::uint16_t *m, const Vec4 *a, const Vec4 *b, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        const Packed p = add4(get(a + i), get(b + i));
        put(d + i, p.bits);
        m[i] = mac(p);
    }
}

void vu_sub(Vec4 *d, std::uint16_t *m, const Vec4 *a, const Vec4 *b, std::size_t n) {
    const __m128i sign = _mm_slli_epi32(_mm_set1_epi32(1), 31);
    for (std::size_t i = 0; i < n; ++i) {
        const Packed p = add4(get(a + i), _mm_xor_si128(get(b + i), sign));
        put(d + i, p.bits);
        m[i] = mac(p);
    }
}

void vu_mul(Vec4 *d, std::uint16_t *m, const Vec4 *a, const Vec4 *b, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        const Packed p = mul4(get(a + i), get(b + i));
        put(d + i, p.bits);
        m[i] = mac(p);
    }
}

void vu_madd(Vec4 *d, std::uint16_t *m, const Vec4 *acc, const Vec4 *a, const Vec4 *b, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        const Packed p = add4(get(acc + i), mul4(get(a + i), get(b + i)).bits);
        put(d + i, p.bits);
        m[i] = mac(p);
    }
}
