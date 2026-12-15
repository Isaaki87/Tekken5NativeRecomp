// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#pragma once
#include <cstdint>
#include <string>

namespace t5::simd {

enum class Isa : std::uint8_t { Scalar, Sse41, Avx2, Avx512, Neon };
inline constexpr int kIsaCount = 5;
const char *name(Isa isa);

struct CpuFeatures {
    std::string vendor, brand;
    bool sse41{}, avx{}, avx2{}, fma{}, bmi2{}, avx512f{}, avx512bw{}, avx512dq{}, avx512vl{}, neon{};
    bool os_ymm{}, os_zmm{};
    std::uint32_t l3_kib{};
    unsigned logical_cpus{};

    bool usable(Isa isa) const;
};

CpuFeatures detect();

// The decision from raw register values, apart from the instructions, so a test can present any CPU.
struct RawCpuid {
    std::uint32_t max_leaf, leaf1_ecx, leaf7_ebx;
    std::uint64_t xcr0;
};
void decode(const RawCpuid &raw, CpuFeatures &out);

}
