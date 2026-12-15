// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Multi-SIMD kernel families. One table per ISA, chosen once at start-up (never per guest instruction).
#pragma once
#include "simd/cpu_features.hpp"

#include <cstddef>
#include <cstdint>

namespace t5::simd {

struct alignas(16) Vec4 {
    std::uint32_t w[4];
};

// mac: PS2 MAC layout, x in the high bit of each group: Z 3..0, S 7..4, U 11..8, O 15..12.
using VuBinary = void (*)(Vec4 *dst, std::uint16_t *mac, const Vec4 *a, const Vec4 *b, std::size_t n);
using VuTernary = void (*)(Vec4 *dst, std::uint16_t *mac, const Vec4 *acc, const Vec4 *a, const Vec4 *b, std::size_t n);
using VifUnpack = void (*)(Vec4 *dst, const std::uint8_t *src, std::size_t n);
using SpuMix = void (*)(std::int32_t *left, std::int32_t *right, const std::int16_t *samples, std::int16_t vol_left, std::int16_t vol_right, std::size_t n);
using SpuSaturate = void (*)(std::int16_t *stereo, const std::int32_t *left, const std::int32_t *right, std::size_t n);

struct KernelTable {
    Isa isa;
    VuBinary vu_add, vu_sub, vu_mul;
    VuTernary vu_madd;
    VifUnpack unpack_v4_32, unpack_v4_16s, unpack_v4_16u, unpack_v4_8s, unpack_v4_8u, unpack_v4_5;
    SpuMix spu_mix;
    SpuSaturate spu_saturate;
};

const KernelTable &scalar_table();
#if defined(T5_X86)
const KernelTable &sse41_table();
const KernelTable &avx2_table();
#endif

// nullptr when the ISA is not implemented here or the CPU/OS cannot run it.
const KernelTable *table_for(Isa isa, const CpuFeatures &cpu);
// Best implemented table the CPU can run. AVX-512 is detected but never chosen.
const KernelTable &select(const CpuFeatures &cpu);
// The process-wide choice, resolved once. T5_SIMD=scalar|sse41|avx2 forces one; an unusable request is an error.
const KernelTable &active();

}
