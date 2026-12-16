// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Audits a run of the translated game: the code in memory is the code that was translated, what the guest calls and
// uploads, and one line of state hashes per frame, the reference that two runs are compared by.
#pragma once

#include "ps2/diagnostics.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace t5 {

struct AuditOptions {
    std::string image;       // the composed ELF the C++ was generated from
    std::string out;         // folder for the logs
    std::uint64_t corrupt_frame = 0, perturb_frame = 0;  // negative controls: 0 = off
    std::uint64_t dump_ram_frame = 0;
    bool vu_thread = false;  // VU1 reports from a thread of its own
};

// Frame, cycles and the hashes of the whole guest state as one line; the emulation thread's, or after the run.
std::string state_line();

class Audit final : public ps2::Diagnostics {
public:
    bool open(const AuditOptions &options);
    void vblank();
    void report();

    bool enter(std::uint32_t pc) override;
    void write(std::uint32_t address, std::uint32_t bytes, std::uint32_t value, const char *via) override;
    void syscall(std::uint32_t number, const char *name, std::uint32_t pc) override;
    void vu_upload(int unit, std::uint32_t address, const std::uint32_t *data, std::uint32_t count) override;
    void vu_start(int unit, std::uint32_t address) override;
    void vu_end(int unit) override;
    void vu_deferred() override;

private:
    static constexpr std::uint32_t kBlock = 64;
    struct Segment {
        std::uint32_t base;
        std::vector<std::uint8_t> bytes;
        std::vector<std::uint8_t> verified;  // per block: equal to memory since its last write
        std::vector<std::uint8_t> reported;  // per block: a difference was already logged
        bool loaded = false;
        std::uint64_t writes = 0;
    };
    struct Upload {
        std::uint32_t address, bytes;
        std::uint64_t count = 0, first_frame = 0;
    };
    struct Program {
        std::uint64_t starts = 0, first_frame = 0, last_frame = 0, ns = 0, max_ns = 0;
    };
    Segment *segment_of(std::uint32_t address);
    void event(std::uint64_t kind, std::uint64_t value);
    void vu_event(int unit, std::uint64_t kind, std::uint64_t value);
    void mix(std::uint64_t value);
    void merge();
    void compare_segments();

    AuditOptions o_;
    std::vector<Segment> segments_;
    std::FILE *frames_ = nullptr, *events_ = nullptr;
    std::uint64_t events_hash_ = 0xCBF29CE484222325ull, events_count_ = 0, dispatches_ = 0;
    // With VU1 on its own thread: the events of the frame with a place kept for each of VU1's, filled in at the VBlank,
    // so that the hash is the one of a single-threaded run.
    static constexpr std::uint64_t kDeferred = ~0ull;
    bool deferring_ = false;
    std::vector<std::uint64_t> pending_, vu_pending_;
    std::uint64_t stale_ = 0;
    std::map<std::uint32_t, std::uint64_t> targets_;
    std::map<std::pair<std::uint32_t, std::string>, std::uint64_t> syscalls_;
    std::map<std::tuple<int, std::uint64_t>, Upload> uploads_;
    std::map<std::tuple<int, std::uint64_t, std::uint32_t>, Program> programs_;
    std::array<std::uint64_t, 2> code_hash_{};
    std::array<bool, 2> code_dirty_{true, true};
    Program *running_[2] = {};
    std::int64_t started_[2] = {};
};

}
