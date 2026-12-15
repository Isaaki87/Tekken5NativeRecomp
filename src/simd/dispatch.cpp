// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "simd/kernels.hpp"

#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace t5::simd {

const KernelTable *table_for(Isa isa, const CpuFeatures &cpu) {
    if (!cpu.usable(isa)) return nullptr;
    switch (isa) {
    case Isa::Scalar: return &scalar_table();
#if defined(T5_X86)
    case Isa::Sse41: return &sse41_table();
    case Isa::Avx2: return &avx2_table();
#endif
    default: return nullptr;  // AVX-512 and NEON: detected, not implemented in F1
    }
}

const KernelTable &select(const CpuFeatures &cpu) {
    for (const Isa isa : {Isa::Avx2, Isa::Sse41, Isa::Neon})
        if (const KernelTable *t = table_for(isa, cpu)) return *t;
    return scalar_table();
}

const KernelTable &active() {
    static const KernelTable &chosen = []() -> const KernelTable & {
        const CpuFeatures cpu = detect();
        const char *want = std::getenv("T5_SIMD");
        if (!want || !*want) return select(cpu);
        for (int i = 0; i < kIsaCount; ++i)
            if (std::strcmp(want, name(static_cast<Isa>(i))) == 0)
                if (const KernelTable *t = table_for(static_cast<Isa>(i), cpu)) return *t;
        throw std::runtime_error(std::string("T5_SIMD=") + want + " is unknown, not implemented or not usable on this CPU");
    }();
    return chosen;
}

}
