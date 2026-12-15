// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Precompiled VU microprograms, found by content. The ISA variant is fixed when the registry is built and the
// program is resolved when microcode is uploaded; a start (MSCAL, VCALLMS) is one indirect call, with no test.
#pragma once
#include "simd/cpu_features.hpp"

#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace t5::vu {

struct State;  // registers and data memory: defined by the VU runtime
using ProgramFn = void (*)(State &, std::uint32_t entry);

struct ProgramDesc {
    std::uint64_t hash;                  // content_hash(code)
    std::span<const std::uint8_t> code;  // compared in full: a hash collision never runs the wrong program
    ProgramFn variant[simd::kIsaCount];  // nullptr: not built for that ISA. Scalar is mandatory.
};

std::uint64_t content_hash(std::span<const std::uint8_t> code);

class ProgramRegistry {
public:
    // Keeps, for each program, the best variant that a CPU whose best ISA is `isa` can run.
    ProgramRegistry(std::span<const ProgramDesc> programs, simd::Isa isa);

    // On upload. nullptr: unknown microcode; the caller interprets and records it, never guesses.
    ProgramFn resolve(std::span<const std::uint8_t> code) const;

private:
    struct Entry {
        std::span<const std::uint8_t> code;
        ProgramFn fn;
    };
    std::unordered_map<std::uint64_t, std::vector<Entry>> by_hash_;
};

}
