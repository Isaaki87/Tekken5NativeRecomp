// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The translated code is built once per host ISA; which copy runs is decided once, at start-up, per family.
#pragma once

#include "simd/cpu_features.hpp"

#include <string>

namespace t5 {

struct IsaChoice {
    simd::Isa ee = simd::Isa::Scalar, vu1 = simd::Isa::Scalar;  // Scalar: the SSE2 baseline copy
};

// request: auto, sse2, sse41, avx2, or a list by family such as ee=sse41,vu1=avx2 (families left out stay automatic).
// false, with the reason in error: unknown, not built, or not usable on this CPU and OS.
bool choose_isa(const std::string &request, IsaChoice &choice, std::string &error);
// Registers the chosen copies. Nothing of the others is ever entered.
void register_translated(const IsaChoice &choice);
std::string describe(const IsaChoice &choice);

}
