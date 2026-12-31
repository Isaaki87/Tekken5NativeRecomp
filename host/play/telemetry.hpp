// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Measurements of the playable host: one line per VBlank and one per second. Only what was measured is written: a
// sensor this machine does not have is reported as missing, never estimated.
#pragma once

#include "sound.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace t5::play {

using Clock = std::chrono::steady_clock;

struct FrameSample {
    std::uint32_t frame = 0;
    float release_ms = 0;  // from the previous VBlank's release to this one's: what the player's inputs and sound see
    float work_ms = 0;     // emulation thread, from the previous release to this VBlank
    float late_ms = 0;     // how long after its due time the VBlank was released, 0 when on time
    float mhz = 0;         // real clock of the emulation thread's core, measured there
    float audio_ms = 0;    // sound waiting to be played
    std::array<float, 3> cpu{};  // EE, VU1 and GS threads, CPU time since the previous VBlank
    float iop_ms = 0, spu2_ms = 0;
};

struct DrawSample {
    std::uint32_t frame = 0;
    float interval_ms = 0;  // between two finished presents
    float latency_ms = 0;   // from the VBlank's release to the end of its present
    float present_ms = 0;   // inside present()
};

struct SystemSample {
    double second = 0, process_cores = 0, clock_percent = -1, power_w = -1, battery_w = -1, memory_mb = -1, resident_mb = -1, free_mb = -1;  // memory: asked for, in RAM, free in the machine
};

// The last whole second, for the monitor and for the journal of problems.
struct Second {
    std::uint32_t frame = 0;  // the last one
    int vblanks = 0, late = 0, presents = 0;
    float span_ms = 0;        // sum of the intervals
    float interval_max = 0, late_max = 0, work = 0, work_max = 0, present_interval_max = 0, latency = 0, latency_max = 0, mhz = 0, audio_ms = 0;
    std::array<float, 3> cpu{}, cpu_max{};  // EE, VU1, GS
    std::uint32_t worst_frame = 0;          // the latest VBlank of the second
    double fps() const { return span_ms > 0 ? vblanks * 1000.0 / span_ms : 0; }
};

struct Percentiles {
    double mean = 0, p50 = 0, p95 = 0, p99 = 0, p999 = 0, max = 0;
    std::size_t count = 0;
};
Percentiles percentiles(std::vector<float> v);

// Clock of the core that runs this, in MHz: about 20 us of multiplications that each wait for the one before.
float core_mhz();

class Telemetry {
public:
    ~Telemetry() { stop(); }
    void start(bool keep_frames);
    void stop();
    void frame(const FrameSample &s);  // emulation thread
    void draw(const DrawSample &s);    // the thread that presents
    double fps() const { return fps_.load(); }          // VBlanks released in the last second
    double slowest_ms() const { return slowest_.load(); }  // longest of them
    // frames.csv, seconds.csv and summary.json in dir. info: lines already in JSON for the summary.
    bool write(const std::filesystem::path &dir, const std::string &info, const SoundStats &sound, const std::vector<float> &input_ms, std::string &text) const;
    std::uint64_t late() const { return late_; }
    bool take_second(Second &s);  // any thread; false: no new one since the last call

private:
    void sample_system();
    bool keep_ = false;
    std::vector<FrameSample> frames_;
    std::vector<DrawSample> draws_;
    std::vector<SystemSample> seconds_;
    std::uint64_t late_ = 0;
    float window_ms_ = 0, window_max_ = 0;
    int window_n_ = 0;
    std::atomic<double> fps_{0}, slowest_{0};
    std::mutex second_lock_;
    Second filling_, whole_;
    bool fresh_ = false;
    std::thread thread_;
    std::atomic<bool> stop_{false};
    std::string sensors_;
};

}
