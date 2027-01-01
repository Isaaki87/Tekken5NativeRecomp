// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// LABORATORY (t5run with T5_ROLLBACK_LAB): a match whose second player's buttons come late, on one console. RBT_LAG=a[-b]: between a and b frames late,
// by chance (0: in time, which is the reference); RBT_MOST: frames it may repeat; RBT_SEED: the buttons of both; RBT_STOP: from that frame nothing
// comes late; RBT_HZ: in real time; RBT_HASH=1: the whole console every 50 frames; RBT_FIND=<frame>: where the packets of the pads are.
//
// Or a whole match between two of these programs, with IronNet's real session: RBT_NET=host:<port> or join:<port> on this computer's own address,
// 127.0.0.1, from the same saved moment; RBT_METHOD=delay, rollback or adaptive (the first fight by delay); RBT_CAP=<frame>,<repeated>,<going back>
// (microseconds): as if this computer were that one.
#include "play/rollback.hpp"
#include "ps2/memory.hpp"
#include "ps2/rewind.hpp"
#include "ps2/system.hpp"
#include "threads.hpp"
#include "ironnet/link/link.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include <immintrin.h>

namespace t5::rollback_lab {
namespace {
using namespace ironnet;
using Clock = std::chrono::steady_clock;
double ms(Clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }
long value(const char *name, long otherwise) { const char *v = std::getenv(name); return v ? std::strtol(v, nullptr, 10) : otherwise; }

struct Lab {
    std::uint64_t first = ps2::frame_count() + 1;
    int low = 0, high = 0;
    const int most = static_cast<int>(value("RBT_MOST", 7));
    const std::uint64_t stop = static_cast<std::uint64_t>(value("RBT_STOP", 1 << 30)), find = static_cast<std::uint64_t>(value("RBT_FIND", 0));
    const double hz = value("RBT_HZ", 0) ? std::atof(std::getenv("RBT_HZ")) : 0;
    const bool whole = value("RBT_HASH", 0);
    std::mt19937 chance{static_cast<unsigned>(value("RBT_SEED", 1)) + 1000}, hand[2]{std::mt19937(static_cast<unsigned>(value("RBT_SEED", 1))), std::mt19937(static_cast<unsigned>(value("RBT_SEED", 1)) + 77)};
    std::vector<Input> in[2];
    std::uint32_t known = 0;
    play::Rewinder machine{first, [this](std::uint32_t f) { return whole && f % 50 == 0 ? ps2::rewind::hash() : 0; }};
    Timeline line{machine, most};
    const Timeline::Source source{[this] { return known; }, [this](std::uint32_t f) { Both b{at(0, f), at(1, f)}; if (f >= known) b[1] = known ? at(1, known - 1) : Input{}; return b; }};
    Clock::time_point tick{};
    std::uint64_t backs = 0, ticks = 0, late = 0, waits = 0;
    std::uint64_t repeated = 0;
    struct Row { double ee; std::uint64_t repeated; std::uint64_t picture; Clock::time_point tick; };
    std::vector<Row> rows;

    Lab() {
        if (const char *v = std::getenv("RBT_LAG")) { low = high = std::atoi(v); if (const char *d = std::strchr(v, '-')) high = std::atoi(d + 1); }
        machine.begin(most);
        std::fprintf(stderr, "[rbt] from frame %llu, %d to %d late, at most %d repeated\n", static_cast<unsigned long long>(first), low, high, most);
    }
    // Somebody who plays: a direction and an attack held for a few frames each, never START or SELECT.
    const Input &at(std::size_t p, std::uint32_t f) {
        while (in[p].size() <= f) {
            std::mt19937 &r = hand[p];
            static constexpr std::uint16_t kWays[] = {0, 0x10, 0x20, 0x40, 0x80, 0x30, 0x60, 0xC0, 0x90}, kHits[] = {0, 0, 0x1000, 0x2000, 0x4000, 0x8000, 0xC000, 0x3000};
            Input i;
            i.buttons = static_cast<std::uint16_t>(kWays[r() % 9] | kHits[r() % 8]);
            if (find) i.axes = p ? std::array<std::uint8_t, 4>{0x71, 0x8E, 0x77, 0x89} : std::array<std::uint8_t, 4>{0x73, 0x8C, 0x79, 0x87};
            for (std::uint32_t n = 2 + r() % 14; n--;) in[p].push_back(i);
        }
        return in[p][f];
    }
    void look() {
        for (std::size_t p = 0; p < 2; ++p) {
            const Input &last = at(p, line.frame() - 1);
            std::fprintf(stderr, "[find] pad %zu, buttons %04X:", p, last.buttons);
            const std::uint8_t *base = ps2::g_ram;  // the IOP's comes right after
            for (std::size_t i = 2; i + 4 <= 36u << 20; ++i)
                if (!std::memcmp(base + i, last.axes.data(), 4)) std::fprintf(stderr, " %zX=%02X%02X/%02X", i - 2, base[i - 2], base[i - 1], base[i - 3]);
            std::fputc('\n', stderr);
        }
    }
    void frame() {
        if (!line.repeating()) {
            const auto now = Clock::now();
            if (line.frame()) rows.push_back({ms(now - tick), line.counters().repeated - repeated, ps2::frame_count(), tick});
            repeated = line.counters().repeated;
            if (find && ps2::frame_count() == find) look();
            if (hz > 0) {
                const auto next = tick + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1 / hz));
                if (now > next) { if (ticks) ++late; }
                else { while (ms(next - Clock::now()) > 2) std::this_thread::sleep_for(std::chrono::milliseconds(1)); while (Clock::now() < next) _mm_pause(); }
            }
            tick = Clock::now(), ++ticks;
            const std::uint32_t f = line.frame(), lag = ps2::frame_count() >= stop || !high ? 0 : static_cast<std::uint32_t>(low + static_cast<int>(chance() % static_cast<unsigned>(high - low + 1)));
            known = lag ? std::max(known, f + 1 > lag ? f + 1 - lag : 0) : f + 1;
        }
        while (!line.step(source)) ++known, ++waits;
        std::uint32_t f; std::uint64_t h;
        if (whole && line.settled(source, f, h) && h) std::fprintf(stderr, "[rbt] frame %u console %016llx\n", f, static_cast<unsigned long long>(h));
    }
    static void print(const char *name, std::vector<double> v) {
        if (v.empty()) return;
        std::sort(v.begin(), v.end());
        const auto at = [&](double p) { return v[static_cast<std::size_t>(p * static_cast<double>(v.size() - 1))]; };
        std::fprintf(stderr, "[rbt] %-34s n %5zu  p50 %7.2f  p95 %7.2f  p99 %7.2f  max %7.2f\n", name, v.size(), at(.5), at(.95), at(.99), v.back());
    }
    ~Lab() {
        const auto &c = line.counters();
        std::fprintf(stderr, "[rbt] ticks %llu late %llu; waits %llu; put right without repeating %llu, seen in their frame %llu; backs %llu, repeated %llu, kept %llu; deep",
                     (unsigned long long)ticks, (unsigned long long)late, (unsigned long long)waits, (unsigned long long)c.amended, (unsigned long long)c.looked, (unsigned long long)c.backs, (unsigned long long)c.repeated, (unsigned long long)c.kept);
        for (std::size_t d = 1; d < c.depth.size(); ++d) if (c.depth[d]) std::fprintf(stderr, " %zu:%llu", d, (unsigned long long)c.depth[d]);
        std::fputc('\n', stderr);
        for (std::uint64_t n = 0; n < 9; ++n) {
            std::vector<double> ee, done;
            for (const Row &r : rows) if (r.repeated == n) { ee.push_back(r.ee); if (const std::int64_t t = Runner::drawn_at(r.picture)) done.push_back(ms(Clock::duration(t) - r.tick.time_since_epoch())); }
            print(("repeating " + std::to_string(n) + ": game").c_str(), ee);
            print(("repeating " + std::to_string(n) + ": picture done").c_str(), done);
        }
    }
};
// Where the game says that a fight is on: see play/online.cpp.
#ifdef T5_EDITION_US
constexpr std::uint32_t kFightAt = 0x00155100, kRoundAt = 0x0015512C, kHealth[] = {0x003A916C, 0x003A9A3C};
#else
constexpr std::uint32_t kFightAt = 0x001537A0, kRoundAt = 0x00153B34, kHealth[] = {0x003BD2CC, 0x003BDB9C};
#endif
std::uint32_t word(std::uint32_t at) { std::uint32_t v; std::memcpy(&v, ps2::g_ram + at, 4); return v; }

struct Match {
    std::uint64_t first = ps2::frame_count() + 1;
    Link link;
    bool host = false, adaptive = false, fixed_cap = false, done = false;
    const double hz = value("RBT_HZ", 0) ? std::atof(std::getenv("RBT_HZ")) : 0;
    const bool whole = value("RBT_HASH", 0);
    std::mt19937 hand;
    Input held;
    std::uint32_t hold_until = 0, calm = 0, sure = 0;
    std::array<bool, 64> fight_at{};   // of each frame, as its console says; written again when it is repeated
    std::array<std::uint64_t, 64> whole_at{};
    play::Rewinder machine{first, [this](std::uint32_t f) { return look(f); }};
    Timeline line{machine, 0};
    Session *s = nullptr;  // while held
    const Timeline::Source source{[this] { return s->known(); }, [this](std::uint32_t f) { return s->guess(f); }};
    Capability cap;
    Clock::time_point tick{}, mark{};
    bool fighting = false;
    int fights = 0;
    std::uint64_t chain = 0, late = 0, ticks = 0, waits = 0;
    double waited = 0, longest = 0, repeated_ms = 0, plain_ms = 0;
    std::uint64_t repeated_n = 0, backs_seen = 0;
    std::vector<double> plain, went_back, recent;
    struct Share { std::uint64_t frames = 0, late = 0, repeated = 0, back = 0; double wait = 0; };
    std::map<std::string, Share> shares;
    std::uint64_t repeated_seen = 0;

    // RBT_HURT=<n>: every n frames both fighters are left with almost no health, so that several fights fit in a minute. In both consoles and in the
    // same frame, again when it is repeated.
    const std::uint32_t hurt = static_cast<std::uint32_t>(value("RBT_HURT", 0));
    const std::uint32_t broken = static_cast<std::uint32_t>(value("RBT_BREAK", 0));  // a console that goes wrong in that frame: the session has to notice
    std::uint64_t look(std::uint32_t f) {
        if (hurt && f % hurt == hurt - 1 && word(kFightAt) && word(kRoundAt) == 5) for (const std::uint32_t at : kHealth) { const std::uint32_t v = 0x00010000; std::memcpy(ps2::g_ram + at, &v, 4); }
        if (broken && f == broken) ps2::g_ram[0x01F00000] ^= 1;
        fight_at[f % 64] = word(kFightAt) != 0;
        whole_at[f % 64] = whole && f % 300 == 0 ? ps2::rewind::hash() : 0;
        constexpr std::size_t kPiece = ps2::kRamSize / 64;
        std::uint64_t h = 0x49524F4Eull, k = 0;
        const auto mix = [&](const std::uint8_t *p, std::size_t n) { for (std::size_t i = 0; i + 8 <= n; i += 8) { std::memcpy(&k, p + i, 8); h = (h ^ k) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; } };
        mix(reinterpret_cast<const std::uint8_t *>(ps2::g_cpu.r), sizeof ps2::g_cpu.r);
        mix(ps2::g_spr, ps2::kScratchpadSize);
        mix(ps2::g_ram + (f % 64) * kPiece, kPiece);
        return h;
    }
    static std::string text(const Decision &d) { return (d.method == Method::rollback ? "rollback " : "delay ") + std::to_string(d.delay) + "+" + std::to_string(d.rollback); }

    bool begin(const std::string &how) {
        host = how.rfind("host", 0) == 0;
        const auto port = static_cast<std::uint16_t>(std::atoi(how.c_str() + how.find(':') + 1));
        hand.seed(static_cast<unsigned>(value("RBT_SEED", 1)) * 2 + host);
        const std::string method = std::getenv("RBT_METHOD") ? std::getenv("RBT_METHOD") : "adaptive";
        Settings set;
        set.host = host, set.id.title = kTekken5, set.id.edition = 1, set.id.engine = set.id.game = 1, set.name = host ? "Lab A" : "Lab B";
        set.wish = method == "delay" ? Wish::delay : method == "rollback" ? Wish::rollback : Wish::adaptive, set.grace = play::Rewinder::known_places(), set.least_delay = 1;
        adaptive = method == "adaptive";
        if (const char *c = std::getenv("RBT_CAP")) { int f = 0, r = 0, b = 0; fixed_cap = std::sscanf(c, "%d,%d,%d", &f, &r, &b) == 3; cap = {static_cast<std::uint16_t>(f), static_cast<std::uint16_t>(r), static_cast<std::uint16_t>(b), 1000, 0, 0}; }
        if (method == "rollback" && !fixed_cap) cap = {6500, 5000, 900, 1000, 0, 0}, fixed_cap = true;
        if (!adaptive || fixed_cap) set.cap = cap;
        if (adaptive) set.cap = {};
        Invite room;
        room.title = kTekken5, room.edition = 1, room.at = {{0x7F000001, port}}, room.secret.fill(0x5A);
        std::string why;
        if (!(host ? link.host(room, set, 0x7F000001, port, why) : link.join(room, set, 0x7F000001, why))) { std::fprintf(stderr, "[rbt] %s\n", why.c_str()); return false; }
        const auto t0 = Clock::now();
        for (;;) {
            auto h = link.hold();
            if (host) h->start();
            if (h->phase() == Phase::playing) { std::fprintf(stderr, "[rbt] match: %s; line %.1f ms, jitter %.1f\n", text(h->decision()).c_str(), h->line().rtt_ms, h->line().jitter_ms); line.allow(h->decision().rollback); break; }
            if (h->phase() == Phase::closed || ms(Clock::now() - t0) > 20000) { std::fprintf(stderr, "[rbt] no match: %s\n", name(h->refusal())); return false; }
            h.wait(5);
        }
        machine.begin(7);
        return true;
    }
    Input press(std::uint32_t f) {
        static constexpr std::uint16_t kWays[] = {0, 0x10, 0x20, 0x40, 0x80, 0x30, 0x60, 0xC0, 0x90}, kHits[] = {0, 0, 0x1000, 0x2000, 0x4000, 0x8000, 0xC000, 0x3000};
        if (f >= hold_until) held.buttons = static_cast<std::uint16_t>(kWays[hand() % 9] | kHits[hand() % 8]), hold_until = f + 2 + hand() % 14;
        return held;
    }
    // What the frames of this computer cost, by the last ones of a fight and by the drills.
    void measure(double took, bool was_repeat, bool back) {
        if (was_repeat) { repeated_ms += took, ++repeated_n; return; }
        if (back) return;
        plain_ms += took;
        recent.push_back(took);
        if (fixed_cap || recent.size() < 300) return;
        std::vector<double> v = recent;
        recent.clear();
        std::sort(v.begin(), v.end());
        if (!repeated_n) return;
        const auto us = [](double x) { return static_cast<std::uint16_t>(std::clamp(x * 1000, 1.0, 60000.0)); };
        cap = {us(v[v.size() * 95 / 100]), us(std::max(repeated_ms / static_cast<double>(repeated_n), v[v.size() / 2] * .9)), 1000, 1000, 0, 0};  // as if it were never noticed: here the changes between methods are what is tried
    }
    void frame() {
        if (done) return;
        const auto t0 = Clock::now();
        const bool repeat_ran = repeating_last;
        if (line.frame()) measure(ms(t0 - mark), repeat_ran, line.counters().repeated != repeated_seen);
        if (!line.repeating()) {
            if (line.frame()) (line.counters().backs != backs_seen ? went_back : plain).push_back(ms(t0 - tick));
            backs_seen = line.counters().backs, repeated_seen = line.counters().repeated;
            auto h = link.hold();
            s = &*h;
            if (hz > 0) {
                const double ahead = std::clamp(h->lead(now_ms(), line.frame()) * 0.5, 0.0, 0.5);
                auto next = tick + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1 / hz + ahead / 1000));
                if (Clock::now() > next) { if (ticks) ++late, ++shares[text(h->decision())].late; }
                else { while (ms(next - Clock::now()) > 1.5) h.wait(1); while (Clock::now() < next) _mm_pause(); }
            }
            tick = Clock::now(), ++ticks;
            const std::uint32_t f = line.frame();
            // Only with sure buttons: both consoles were or were not in a fight in that frame.
            std::uint32_t k = 0; std::uint64_t v = 0;
            if (line.settled(source, k, v)) {
                h->state_hash(k, v);
                if (whole_at[k % 64]) std::fprintf(stderr, "[rbt] frame %u console %016llx\n", k, static_cast<unsigned long long>(whole_at[k % 64]));
                const bool on = fight_at[k % 64];
                if (on != fighting) fighting = on, fights += on, calm = k, std::fprintf(stderr, "[rbt] frame %u: fight %d %s\n", k, fights, on ? "begins" : "ends");
                const Decision was = h->decision();
                if (h->settle(k, !on && adaptive)) line.allow(h->decision().rollback), std::fprintf(stderr, "[rbt] frame %u: %s, was %s\n", f, text(h->decision()).c_str(), text(was).c_str());
                if (adaptive && host && !on && f % 60 == 0) if (const auto d = h->better()) h->order(*d);
            }
            if (adaptive) { if (cap.resim_us || !fixed_cap) h->set_capability(cap); if (!fixed_cap && f % 40 == 20 && f < 600) line.drill(); }
            h->put(now_ms(), f, press(f));
            const auto w0 = Clock::now();
            while (h->phase() == Phase::playing && !((h->decision().method == Method::rollback || h->ready(f)) && line.step(source))) h.wait(1), ++waits;
            const double w = ms(Clock::now() - w0);
            waited += w, longest = std::max(longest, w);
            Share &x = shares[text(h->decision())];
            ++x.frames, x.wait += w, x.back += line.counters().backs - backs_seen, x.repeated += line.counters().repeated - repeated_seen;
            if (h->phase() != Phase::playing) { done = true; std::fprintf(stderr, "[rbt] end at %u: %s\n", f, h->bye() == Bye::desync ? "DESYNC" : h->bye() == Bye::left ? "left" : "lost"); }
            s = nullptr;
        } else {
            auto h = link.hold();
            s = &*h;
            while (h->phase() == Phase::playing && !line.step(source)) h.wait(1), ++waits;
            if (h->phase() != Phase::playing) done = true, std::fprintf(stderr, "[rbt] end, going back: %s\n", h->bye() == Bye::desync ? "DESYNC" : h->bye() == Bye::left ? "left" : "lost");
            s = nullptr;
        }
        repeating_last = line.repeating();
        mark = Clock::now();
    }
    bool repeating_last = false;
    ~Match() {
        const auto &c = line.counters();
        std::fprintf(stderr, "[rbt] ticks %llu late %llu; waited %.1f ms in all, %.1f at most; put right without repeating %llu, seen in their frame %llu; backs %llu, repeated %llu, kept %llu, drills %llu; computer %u %u\n",
                     (unsigned long long)ticks, (unsigned long long)late, waited, longest, (unsigned long long)c.amended, (unsigned long long)c.looked, (unsigned long long)c.backs, (unsigned long long)c.repeated, (unsigned long long)c.kept, (unsigned long long)c.drills, cap.frame_us, cap.resim_us);
        for (const auto &[n, x] : shares) std::fprintf(stderr, "[rbt] %-14s frames %llu late %llu wait %.2f ms each, went back %llu times, %llu frames\n", n.c_str(), (unsigned long long)x.frames, (unsigned long long)x.late, x.wait / static_cast<double>(std::max<std::uint64_t>(1, x.frames)), (unsigned long long)x.back, (unsigned long long)x.repeated);
        Lab::print("frames going on", plain);
        Lab::print("frames that went back", went_back);
        link.hold()->leave(now_ms());
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        link.stop();
    }
};
std::unique_ptr<Match> match;
std::unique_ptr<Lab> lab;
}

void install() {
    if (const char *how = std::getenv("RBT_NET")) {
        ps2::set_pad_connected(1, true);
        match = std::make_unique<Match>();
        if (!match->begin(how)) std::exit(4);
        ps2::rewind::at_frame = [] { match->frame(); };
        return;
    }
    if (!std::getenv("RBT_LAG")) return;
    ps2::set_pad_connected(1, true);
    lab = std::make_unique<Lab>();
    ps2::rewind::at_frame = [] { lab->frame(); };
}
void report() { ps2::rewind::at_frame = nullptr; lab.reset(); match.reset(); }

}
