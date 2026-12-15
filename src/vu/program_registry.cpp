// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "vu/program_registry.hpp"

#include <cstring>
#include <stdexcept>

namespace t5::vu {

std::uint64_t content_hash(std::span<const std::uint8_t> code) {
    std::uint64_t h = 0xCBF29CE484222325ull ^ code.size();
    for (const std::uint8_t b : code) h = (h ^ b) * 0x100000001B3ull;
    return h;
}

ProgramRegistry::ProgramRegistry(std::span<const ProgramDesc> programs, simd::Isa isa) {
    constexpr int scalar = static_cast<int>(simd::Isa::Scalar);
    for (const ProgramDesc &p : programs) {
        if (!p.variant[scalar]) throw std::invalid_argument("VU program without a scalar reference variant");
        ProgramFn fn = p.variant[static_cast<int>(isa)];
        // x86 variants are ordered: fall back to the next lower one. NEON falls back to scalar only.
        if (isa != simd::Isa::Neon)
            for (int i = static_cast<int>(isa); !fn; --i) fn = p.variant[i];
        if (!fn) fn = p.variant[scalar];
        by_hash_[p.hash].push_back({p.code, fn});
    }
}

ProgramFn ProgramRegistry::resolve(std::span<const std::uint8_t> code) const {
    const auto it = by_hash_.find(content_hash(code));
    if (it == by_hash_.end()) return nullptr;
    for (const Entry &e : it->second)
        if (e.code.size() == code.size() && std::memcmp(e.code.data(), code.data(), code.size()) == 0) return e.fn;
    return nullptr;
}

}
