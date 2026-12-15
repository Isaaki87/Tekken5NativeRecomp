// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Guest cycles, simulation, audio and presentation: four clocks that never drive one another
// (docs/ARQUITECTURA.md). Guest time is an integer count of EE cycles and the only source of simulation
// events; host time never enters this header.
#pragma once
#include <cstdint>

namespace t5 {

inline constexpr std::uint64_t kEeHz = 294'912'000;
inline constexpr std::uint64_t kAudioHz = 48'000;
inline constexpr std::uint64_t kEeCyclesPerSample = kEeHz / kAudioHz;
static_assert(kEeHz % kAudioHz == 0);

// Field rate as an exact ratio: field k starts at floor(k * kEeHz * den / num), so no error accumulates.
// The nominal rates; the exact console line timing is a runtime (F2) matter.
struct FieldRate {
    std::uint64_t num, den;
};
inline constexpr FieldRate kPal{50, 1};
inline constexpr FieldRate kNtsc{60'000, 1'001};

constexpr std::uint64_t field_cycle(FieldRate r, std::uint64_t k) {
    return k / r.num * kEeHz * r.den + k % r.num * kEeHz * r.den / r.num;
}

// Simulation and audio production, both derived from guest cycles only.
class GuestTimeline {
public:
    explicit GuestTimeline(FieldRate rate) : rate_(rate) {}

    std::uint64_t cycles() const { return cycles_; }
    std::uint64_t fields() const { return fields_; }
    std::uint64_t samples() const { return cycles_ / kEeCyclesPerSample; }
    std::uint64_t next_field() const { return field_cycle(rate_, fields_ + 1); }

    // Runs up to target; on_field(k) at each field, in order, at its exact cycle.
    template <typename F>
    void advance_to(std::uint64_t target, F &&on_field) {
        while (next_field() <= target) {
            cycles_ = next_field();
            on_field(++fields_);
        }
        if (target > cycles_) cycles_ = target;
    }

private:
    FieldRate rate_;
    std::uint64_t cycles_{}, fields_{};
};

// Host side: which guest field to show. It only reads; it can repeat or skip fields, never delay them.
class PresentationClock {
public:
    std::uint64_t present(std::uint64_t latest_field) {
        if (latest_field == shown_) ++repeated_;
        else if (latest_field > shown_ + 1) skipped_ += latest_field - shown_ - 1;
        return shown_ = latest_field;
    }
    std::uint64_t repeated() const { return repeated_; }
    std::uint64_t skipped() const { return skipped_; }

private:
    std::uint64_t shown_{}, repeated_{}, skipped_{};
};

}
