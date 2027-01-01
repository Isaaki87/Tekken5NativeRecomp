// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Runs the machine on one to three threads and measures what each of them does. The guest never sees the difference:
// the emulation thread keeps the whole guest timeline, VU1 and the GS only receive work in guest order.
#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>

namespace t5 {

enum class Threads {
    one,       // everything on one thread, the F2 reference
    ee_gs,     // EE+VU1 | GS
    ee_vu,     // EE | VU1+GS
    ee_vu_gs,  // EE | VU1 | GS
};
bool parse_threads(const std::string &text, Threads &out);

struct RunOptions {
    Threads threads = Threads::one;
    std::uint64_t mark = 0;  // measure from this frame to the end (0: from the start)
    double pace_hz = 0;      // hold this many VBlanks per second (0: as fast as possible)
    std::function<void(int thread)> on_thread;  // first thing on each thread used; 0 EE, 1 VU1, 2 GS
    std::function<void()> on_gs_idle;           // the GS thread between two waits for work (Android: lends the window while the game is stopped)
};

class Runner {
public:
    explicit Runner(const RunOptions &options) : o_(options) {}
    void run();               // ps2::run() on the chosen threads; returns when all of them are done
    void vblank();            // emulation thread, once per VBlank, last thing in the host's hook
    void count_vblank();      // the measuring part of vblank() alone, for a host with a clock of its own
    static void drawn(std::uint64_t frame);  // the thread that feeds the GS, after that frame's VBlank
    void report() const;
#ifdef T5_ROLLBACK_LAB
    static std::int64_t drawn_at(std::uint64_t frame);  // the last time it was, of the last 65536; 0: never
#endif
    static double cpu_ms(int thread);  // CPU time of a thread of run(), 0 when it has none of its own

private:
    RunOptions o_;
};

// Precise to a fraction of a millisecond without keeping a core awake.
void sleep_until(std::chrono::steady_clock::time_point at);

}
