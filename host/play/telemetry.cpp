// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "telemetry.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <powerbase.h>
#include <psapi.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace t5::play {

Percentiles percentiles(std::vector<float> v) {
    Percentiles p;
    p.count = v.size();
    if (v.empty()) return p;
    std::sort(v.begin(), v.end());
    const auto at = [&v](double q) { return static_cast<double>(v[static_cast<std::size_t>(std::ceil(q * static_cast<double>(v.size()))) - 1]); };
    double sum = 0;
    for (const float x : v) sum += x;
    p.mean = sum / static_cast<double>(v.size());
    p.p50 = at(.5), p.p95 = at(.95), p.p99 = at(.99), p.p999 = at(.999), p.max = v.back();
    return p;
}

float core_mhz() {
#if defined(__x86_64__)
    constexpr int kBlocks = 200, kCyclesPerBlock = 64 * 3;  // imul: three cycles on every x86-64 core of interest
    std::uint64_t x = 1;
    float best = 0;
    for (int attempt = 0; attempt < 2; ++attempt) {  // the better of two: an interrupt only ever makes it look slower
        const auto from = Clock::now();
        int n = kBlocks;
        __asm__ volatile("1:\n\t.rept 64\n\timul %0, %0\n\t.endr\n\tdec %1\n\tjnz 1b" : "+r"(x), "+r"(n) : : "cc");
        const double us = std::chrono::duration<double, std::micro>(Clock::now() - from).count();
        if (us > 0) best = std::max(best, static_cast<float>(kBlocks * kCyclesPerBlock / us));
    }
    return best;
#else
    return 0;
#endif
}

void Telemetry::start(bool keep_frames) {
    keep_ = keep_frames;
    if (!keep_) return;
    frames_.reserve(1u << 18);  // 87 minutes of PAL without moving
    draws_.reserve(1u << 18);
    thread_ = std::thread([this] { sample_system(); });
}

void Telemetry::stop() {
    if (!thread_.joinable()) return;
    stop_ = true;
    thread_.join();
}

void Telemetry::frame(const FrameSample &s) {
    if (s.late_ms > 0) ++late_;
    window_ms_ += s.release_ms;
    window_max_ = std::max(window_max_, s.release_ms);
    ++window_n_;
    if (window_ms_ >= 1000) {
        fps_ = window_n_ * 1000.0 / window_ms_;
        slowest_ = window_max_;
        window_ms_ = window_max_ = 0, window_n_ = 0;
    }
    if (keep_) frames_.push_back(s);

    const std::lock_guard lock(second_lock_);
    Second &w = filling_;
    w.frame = s.frame, ++w.vblanks, w.span_ms += s.release_ms, w.work += s.work_ms;
    w.interval_max = std::max(w.interval_max, s.release_ms), w.work_max = std::max(w.work_max, s.work_ms);
    if (s.late_ms > 0) ++w.late;
    if (s.late_ms > w.late_max) w.late_max = s.late_ms, w.worst_frame = s.frame;
    for (std::size_t i = 0; i < 3; ++i) w.cpu[i] += s.cpu[i], w.cpu_max[i] = std::max(w.cpu_max[i], s.cpu[i]);
    if (s.mhz > 0) w.mhz = s.mhz;
    w.audio_ms = s.audio_ms;
    if (w.span_ms < 1000) return;
    const auto n = static_cast<float>(w.vblanks);
    w.work /= n;
    for (float &c : w.cpu) c /= n;
    if (w.presents) w.latency /= static_cast<float>(w.presents);
    whole_ = w, fresh_ = true;
    w = {};
}

bool Telemetry::take_second(Second &s) {
    const std::lock_guard lock(second_lock_);
    if (!fresh_) return false;
    s = whole_, fresh_ = false;
    return true;
}

void Telemetry::draw(const DrawSample &s) {
    if (keep_) draws_.push_back(s);
    const std::lock_guard lock(second_lock_);
    Second &w = filling_;
    ++w.presents, w.latency += s.latency_ms;
    w.latency_max = std::max(w.latency_max, s.latency_ms), w.present_interval_max = std::max(w.present_interval_max, s.interval_ms);
}

void Telemetry::sample_system() {
    const auto start = Clock::now();
    auto last = start;
#ifdef _WIN32
    PDH_HQUERY query = nullptr;
    PDH_HCOUNTER clock = nullptr, power = nullptr;
    PdhOpenQueryW(nullptr, 0, &query);
    if (PdhAddEnglishCounterW(query, L"\\Processor Information(_Total)\\% Processor Performance", 0, &clock) != ERROR_SUCCESS) clock = nullptr;
    if (PdhAddEnglishCounterW(query, L"\\Energy Meter(_Total)\\Power", 0, &power) != ERROR_SUCCESS) power = nullptr;
    PdhCollectQueryData(query);
    SYSTEM_BATTERY_STATE battery{};
    const bool has_battery = CallNtPowerInformation(SystemBatteryState, nullptr, 0, &battery, sizeof battery) == 0 && battery.BatteryPresent;
    sensors_ = std::string(", \"sensor_battery\": ") + (has_battery ? "true" : "false");
    const auto cpu_ms = [] {
        FILETIME a, b, k, u;
        GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u);
        return ((static_cast<double>(k.dwHighDateTime) + u.dwHighDateTime) * 4294967296.0 + k.dwLowDateTime + u.dwLowDateTime) / 1e4;
    };
    double cpu = cpu_ms();
#endif
    while (!stop_) {
        for (int i = 0; i < 10 && !stop_; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        const auto now = Clock::now();
        SystemSample s;
        s.second = std::chrono::duration<double>(now - start).count();
#ifdef _WIN32
        const double c = cpu_ms();
        s.process_cores = (c - cpu) / std::chrono::duration<double, std::milli>(now - last).count();
        cpu = c;
        PdhCollectQueryData(query);
        PDH_FMT_COUNTERVALUE v{};
        if (clock && PdhGetFormattedCounterValue(clock, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, nullptr, &v) == ERROR_SUCCESS) s.clock_percent = v.doubleValue;
        if (power && PdhGetFormattedCounterValue(power, PDH_FMT_DOUBLE, nullptr, &v) == ERROR_SUCCESS && v.doubleValue > 0) s.power_w = v.doubleValue / 1000;  // some machines have the counter and nothing behind it
        if (has_battery && CallNtPowerInformation(SystemBatteryState, nullptr, 0, &battery, sizeof battery) == 0 && battery.Discharging)
            s.battery_w = -static_cast<double>(static_cast<LONG>(battery.Rate)) / 1000;
        PROCESS_MEMORY_COUNTERS_EX memory{};
        if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&memory), sizeof memory))
            s.memory_mb = static_cast<double>(memory.PrivateUsage) / 1048576, s.resident_mb = static_cast<double>(memory.WorkingSetSize) / 1048576;
        MEMORYSTATUSEX machine{};
        machine.dwLength = sizeof machine;
        if (GlobalMemoryStatusEx(&machine)) s.free_mb = static_cast<double>(machine.ullAvailPhys) / 1048576;
#endif
        last = now;
        seconds_.push_back(s);
    }
    const bool measured = std::any_of(seconds_.begin(), seconds_.end(), [](const SystemSample &x) { return x.power_w > 0; });
    sensors_ = std::string("\"sensor_package_power\": ") + (measured ? "true" : "false") + sensors_;
#ifdef _WIN32
    PdhCloseQuery(query);
#endif
}

bool Telemetry::write(const std::filesystem::path &dir, const std::string &info, const SoundStats &sound, const std::vector<float> &input_ms, std::string &text) const {
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    std::ofstream f(dir / "frames.csv"), d(dir / "presents.csv"), s(dir / "seconds.csv"), j(dir / "summary.json", std::ios::binary);
    f << "frame,release_ms,work_ms,late_ms,core_mhz,audio_ms,ee_cpu_ms,vu1_cpu_ms,gs_cpu_ms,iop_ms,spu2_ms\n";
    std::vector<float> release, work, late, mhz, audio, interval, latency, present;
    std::array<std::vector<float>, 5> part;
    for (const FrameSample &x : frames_) {
        f << x.frame << ',' << x.release_ms << ',' << x.work_ms << ',' << x.late_ms << ',' << x.mhz << ',' << x.audio_ms << ',' << x.cpu[0] << ',' << x.cpu[1] << ',' << x.cpu[2] << ',' << x.iop_ms << ',' << x.spu2_ms << '\n';
        release.push_back(x.release_ms), work.push_back(x.work_ms), audio.push_back(x.audio_ms);
        if (x.late_ms > 0) late.push_back(x.late_ms);
        if (x.mhz > 0) mhz.push_back(x.mhz);
        for (std::size_t i = 0; i < 3; ++i) part[i].push_back(x.cpu[i]);
        part[3].push_back(x.iop_ms), part[4].push_back(x.spu2_ms);
    }
    d << "frame,interval_ms,latency_ms,present_ms\n";
    for (const DrawSample &x : draws_) {
        d << x.frame << ',' << x.interval_ms << ',' << x.latency_ms << ',' << x.present_ms << '\n';
        interval.push_back(x.interval_ms), latency.push_back(x.latency_ms), present.push_back(x.present_ms);
    }
    s << "second,process_cores,clock_percent,package_w,battery_w,memory_mb,resident_mb,machine_free_mb\n";
    std::vector<float> cores, clock, power, battery, memory, resident, left;
    for (const SystemSample &x : seconds_) {
        s << x.second << ',' << x.process_cores << ',' << x.clock_percent << ',' << x.power_w << ',' << x.battery_w << ',' << x.memory_mb << ',' << x.resident_mb << ',' << x.free_mb << '\n';
        cores.push_back(static_cast<float>(x.process_cores));
        if (x.clock_percent >= 0) clock.push_back(static_cast<float>(x.clock_percent));
        if (x.power_w >= 0) power.push_back(static_cast<float>(x.power_w));
        if (x.battery_w >= 0) battery.push_back(static_cast<float>(x.battery_w));
        if (x.memory_mb >= 0) memory.push_back(static_cast<float>(x.memory_mb)), resident.push_back(static_cast<float>(x.resident_mb));
        if (x.free_mb >= 0) left.push_back(static_cast<float>(x.free_mb));
    }
    std::ostringstream o;
    const auto line = [&o](const char *name, const std::vector<float> &v) {
        if (v.empty()) return;
        const Percentiles p = percentiles(v);
        char b[256];
        std::snprintf(b, sizeof b, "  \"%s\": {\"count\": %zu, \"mean\": %.3f, \"p50\": %.3f, \"p95\": %.3f, \"p99\": %.3f, \"p99_9\": %.3f, \"max\": %.3f},\n", name, p.count, p.mean, p.p50, p.p95, p.p99, p.p999, p.max);
        o << b;
    };
    double total = 0;
    for (const float x : release) total += x;
    o << "{\n" << info << "  \"vblanks\": " << release.size() << ",\n  \"fps\": " << (total > 0 ? static_cast<double>(release.size()) * 1000.0 / total : 0) << ",\n  \"late_vblanks\": " << late.size() << ",\n";
    line("vblank_interval_ms", release);
    line("late_ms", late);
    line("emulation_work_ms", work);
    line("present_interval_ms", interval);
    line("vblank_to_presented_ms", latency);
    line("present_call_ms", present);
    line("input_wait_ms", input_ms);
    line("ee_cpu_ms", part[0]);
    line("vu1_cpu_ms", part[1]);
    line("gs_cpu_ms", part[2]);
    line("iop_ms", part[3]);
    line("spu2_ms", part[4]);
    line("ee_core_mhz", mhz);
    line("process_cores_busy", cores);
    line("clock_percent_of_base", clock);
    line("package_power_w", power);
    line("battery_discharge_w", battery);
    line("memory_mb", memory);
    line("resident_memory_mb", resident);
    line("machine_free_memory_mb", left);
    line("audio_waiting_ms", audio);
    o << "  \"audio\": {\"produced\": " << sound.produced << ", \"played\": " << sound.played << ", \"underruns\": " << sound.underruns << ", \"overruns\": " << sound.overruns << ", \"silence_frames\": " << sound.silence
      << ", \"queue_min_ms\": " << sound.queue_min_ms << ", \"queue_max_ms\": " << sound.queue_max_ms << ", \"device_ms\": " << sound.device_ms << ", \"ratio_min\": " << sound.ratio_min << ", \"ratio_max\": " << sound.ratio_max << "},\n  "
      << (sensors_.empty() ? "\"sensor_package_power\": false" : sensors_) << "\n}\n";
    text = o.str();
    j << text;
    f.close(), d.close(), s.close(), j.close();
    return f && d && s && j;
}

}
