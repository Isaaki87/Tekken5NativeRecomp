// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "threads.hpp"

#include "ps2/system.hpp"

#ifdef T5_PROFILE
#include "profile_win.hpp"
#endif

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <ctime>
#include <pthread.h>
#include <sys/resource.h>
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>

namespace t5 {

namespace {

using Clock = std::chrono::steady_clock;
double ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }

// CPU time of any thread of the process, for the share of the work each one does.
struct ThreadCpu {
#ifdef _WIN32
    HANDLE h = nullptr;
    void attach() { DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &h, 0, FALSE, DUPLICATE_SAME_ACCESS); }
    double now_ms() const {
        FILETIME a, b, k, u;
        if (!h || !GetThreadTimes(h, &a, &b, &k, &u)) return 0;
        return ((static_cast<double>(k.dwHighDateTime) + u.dwHighDateTime) * 4294967296.0 + k.dwLowDateTime + u.dwLowDateTime) / 1e4;
    }
    std::uint64_t cycles() const {
        ULONG64 c = 0;
        return h && QueryThreadCycleTime(h, &c) ? c : 0;
    }
#else
    clockid_t id{};
    bool ok = false;
    void attach() { ok = pthread_getcpuclockid(pthread_self(), &id) == 0; }
    double now_ms() const {
        timespec t{};
        if (!ok || clock_gettime(id, &t)) return 0;
        return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
    }
#endif
};

double process_cpu_ms() {
#ifdef _WIN32
    FILETIME a, b, k, u;
    GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u);
    return ((static_cast<double>(k.dwHighDateTime) + u.dwHighDateTime) * 4294967296.0 + k.dwLowDateTime + u.dwLowDateTime) / 1e4;
#else
    rusage r{};
    getrusage(RUSAGE_SELF, &r);
    return static_cast<double>(r.ru_utime.tv_sec + r.ru_stime.tv_sec) * 1e3 + static_cast<double>(r.ru_utime.tv_usec + r.ru_stime.tv_usec) / 1e3;
#endif
}

enum { kEe, kVu, kGs, kThreads };
constexpr const char *kNames[kThreads] = {"EE", "VU1", "GS"};

struct Snapshot {
    Clock::time_point at;
    double cpu[kThreads] = {}, waited[kThreads] = {}, process = 0, subsystem[static_cast<int>(ps2::Subsystem::count)] = {};
    ps2::QueueStats vu{}, gs{};
    std::uint64_t frame = 0;
};

ThreadCpu g_cpu[kThreads];
Snapshot g_start, g_end;
std::atomic<bool> g_done{false};
constexpr std::size_t kStamps = 64;  // frames under way never come near this many
std::atomic<std::int64_t> g_stamp[kStamps];
// Written by the thread that feeds the GS, read after it ended.
std::vector<float> g_latency, g_frame_ms;
std::uint64_t g_mark = 0;
Clock::time_point g_last_drawn, g_next;
std::uint64_t g_late = 0, g_paced = 0;
double g_worst_late = 0;

void take(Snapshot &s) {
    s.at = Clock::now();
    for (int i = 0; i < kThreads; ++i) s.cpu[i] = g_cpu[i].now_ms(), s.waited[i] = ps2::thread_waited_ms(i);
    s.process = process_cpu_ms();
    for (int i = 0; i < static_cast<int>(ps2::Subsystem::count); ++i) s.subsystem[i] = ps2::subsystem_ms(static_cast<ps2::Subsystem>(i));
    s.vu = ps2::vu_queue_stats(), s.gs = ps2::render_queue_stats();
    s.frame = ps2::frame_count();
}

void enter(int thread, const RunOptions &o) {
    g_cpu[thread].attach();
    if (o.on_thread) o.on_thread(thread);
#ifdef T5_PROFILE
    profile::name_thread(kNames[thread]);
#endif
}

double percentile(std::vector<float> v, double p) {
    if (v.empty()) return 0;
    const auto k = static_cast<std::ptrdiff_t>(p * static_cast<double>(v.size() - 1));
    std::nth_element(v.begin(), v.begin() + k, v.end());
    return v[static_cast<std::size_t>(k)];
}

double mean(const std::vector<float> &v) {
    double sum = 0;
    for (const float x : v) sum += x;
    return v.empty() ? 0 : sum / static_cast<double>(v.size());
}

}

void sleep_until(Clock::time_point at) {
#ifdef _WIN32
    static const HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    const auto left = std::chrono::duration_cast<std::chrono::nanoseconds>(at - Clock::now()).count();
    if (left <= 0) return;
    LARGE_INTEGER due;
    due.QuadPart = -(left / 100);
    if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(timer, INFINITE);
    else std::this_thread::sleep_until(at);
#else
    std::this_thread::sleep_until(at);
#endif
}

double Runner::cpu_ms(int thread) {
#if defined(_WIN32) && defined(__x86_64__)
    // The scheduler's own times move in steps of a clock tick, 15.6 ms: too coarse for one frame. Its cycle count is
    // the processor's constant-rate counter, whose speed is measured once here against the system's clock.
    static const double per_ms = [] {
        const auto from = Clock::now();
        const std::uint64_t a = __builtin_ia32_rdtsc();
        while (Clock::now() - from < std::chrono::milliseconds(5)) {}
        const std::uint64_t b = __builtin_ia32_rdtsc();
        return static_cast<double>(b - a) / ms(Clock::now() - from);
    }();
    return static_cast<double>(g_cpu[thread].cycles()) / per_ms;
#else
    return g_cpu[thread].now_ms();
#endif
}

bool parse_threads(const std::string &text, Threads &out) {
    if (text == "1") out = Threads::one;
    else if (text == "ee-gs") out = Threads::ee_gs;
    else if (text == "ee-vu") out = Threads::ee_vu;
    else if (text == "ee-vu-gs") out = Threads::ee_vu_gs;
    else return false;
    return true;
}

void Runner::run() {
    g_mark = o_.mark;
    if (!o_.mark) take(g_start);
    if (o_.threads == Threads::one) {
        enter(kEe, o_);
        ps2::run();
        take(g_end);
        return;
    }
    ps2::start_render_thread();
    const bool vu = o_.threads != Threads::ee_gs;
    if (vu) ps2::start_vu_thread();
    std::thread vu_thread;
    if (o_.threads == Threads::ee_vu_gs)
        vu_thread = std::thread([this] {
            enter(kVu, o_);
            ps2::run_vu_thread();
        });
    std::thread ee([this, vu] {
        enter(kEe, o_);
        ps2::run();
        if (vu) {
            ps2::flush_vu_thread();
            ps2::stop_vu_thread();
        }
        g_done = true;
        ps2::wake_render_thread();
    });
    // The GS stays on the thread that created the renderer.
    if (o_.threads == Threads::ee_vu) {
        enter(kVu, o_);
        ps2::run_vu_thread(true);
    } else {
        enter(kGs, o_);
        for (;;) {
            const bool last = g_done;  // read before the queue: nothing is posted after it
            while (ps2::render_pending(false, nullptr, nullptr, 1000.0) != ps2::Rendered::idle) {}
            if (last) break;
            ps2::wait_render_work(50);
            if (o_.on_gs_idle) o_.on_gs_idle();
        }
    }
    take(g_end);  // the threads still exist: their times can be read
    ee.join();
    if (vu_thread.joinable()) vu_thread.join();
}

void Runner::count_vblank() {
    const std::uint64_t frame = ps2::frame_count();
    if (o_.mark && frame == o_.mark) {
        take(g_start);
        g_next = g_start.at;
    }
    g_stamp[frame % kStamps].store(Clock::now().time_since_epoch().count(), std::memory_order_release);
}

void Runner::vblank() {
    const std::uint64_t frame = ps2::frame_count();
    count_vblank();
    if (o_.threads != Threads::one) ps2::post_present();  // at most two finished frames wait for the GS
    if (o_.pace_hz > 0 && frame >= o_.mark) {
        if (g_next == Clock::time_point{}) g_next = Clock::now();
        g_next += std::chrono::nanoseconds(static_cast<std::int64_t>(1e9 / o_.pace_hz));
        ++g_paced;
        const double late = ms(Clock::now() - g_next);
        if (late > 0) {
            ++g_late;
            g_worst_late = std::max(g_worst_late, late);
            if (late > 100) g_next = Clock::now();  // too far behind to catch up
        } else sleep_until(g_next);
    }
}

#ifdef T5_ROLLBACK_LAB
std::atomic<std::int64_t> g_drawn_at[1u << 16];
std::int64_t Runner::drawn_at(std::uint64_t frame) { return g_drawn_at[frame & 0xFFFFu]; }
#endif

void Runner::drawn(std::uint64_t frame) {
    const auto now = Clock::now();
#ifdef T5_ROLLBACK_LAB
    g_drawn_at[frame & 0xFFFFu] = now.time_since_epoch().count();
#endif
    if (frame > g_mark) {
        g_latency.push_back(static_cast<float>(ms(now.time_since_epoch() - Clock::duration(g_stamp[frame % kStamps].load(std::memory_order_acquire)))));
        if (g_last_drawn != Clock::time_point{}) g_frame_ms.push_back(static_cast<float>(ms(now - g_last_drawn)));
    }
    if (frame >= g_mark) g_last_drawn = now;
}

void Runner::report() const {
    const double wall = ms(g_end.at - g_start.at), frames = static_cast<double>(g_end.frame - g_start.frame);
    if (frames <= 0) return;
    const auto per = [frames](double a, double b) { return (b - a) / frames; };
    std::fprintf(stderr, "[perf] frames %llu..%llu: %.3f ms/frame wall, process CPU %.3f ms/frame, %.2f cores busy\n", static_cast<unsigned long long>(g_start.frame),
                 static_cast<unsigned long long>(g_end.frame), wall / frames, per(g_start.process, g_end.process), (g_end.process - g_start.process) / wall);
    for (int i = 0; i < kThreads; ++i)
        if (g_end.cpu[i] > 0)
            std::fprintf(stderr, "[perf] thread %s: CPU %.3f ms/frame (%.0f%%), queue waits %.3f ms/frame\n",
                         i == kVu && o_.threads == Threads::ee_vu ? "VU1+GS" : kNames[i], per(g_start.cpu[i], g_end.cpu[i]),
                         100.0 * (g_end.cpu[i] - g_start.cpu[i]) / wall, per(g_start.waited[i], g_end.waited[i]));
    std::fprintf(stderr, "[perf] inside, ms/frame: IOP %.3f (SPU2 %.3f), VU0 micro %.3f, VU1 %.3f\n", per(g_start.subsystem[0], g_end.subsystem[0]), per(g_start.subsystem[1], g_end.subsystem[1]),
                 per(g_start.subsystem[2], g_end.subsystem[2]), per(g_start.subsystem[3], g_end.subsystem[3]));
    for (const auto &[name, a, b] : {std::tuple{"VU1", g_start.vu, g_end.vu}, std::tuple{"GS", g_start.gs, g_end.gs}})
        if (b.messages)
            std::fprintf(stderr, "[perf] queue %s: %.0f messages/frame, %.0f KiB/frame, peak depth %.0f KiB\n", name, static_cast<double>(b.messages - a.messages) / frames,
                         static_cast<double>(b.bytes - a.bytes) / 1024 / frames, static_cast<double>(b.peak_bytes) / 1024);
    if (!g_frame_ms.empty())
        std::fprintf(stderr, "[perf] drawn frames: mean %.3f p50 %.3f p95 %.3f p99 %.3f max %.3f ms; VBlank to drawn: mean %.3f p95 %.3f max %.3f ms\n", mean(g_frame_ms),
                     percentile(g_frame_ms, .5), percentile(g_frame_ms, .95), percentile(g_frame_ms, .99), percentile(g_frame_ms, 1), mean(g_latency), percentile(g_latency, .95), percentile(g_latency, 1));
    if (g_paced)
        std::fprintf(stderr, "[perf] pace %.2f Hz: %llu VBlanks, %llu late, worst %.2f ms late\n", o_.pace_hz, static_cast<unsigned long long>(g_paced), static_cast<unsigned long long>(g_late), g_worst_late);
}

}
