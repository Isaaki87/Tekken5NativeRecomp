// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The timeline of a rollback against a console of paper, which like the real one receives the buttons during a frame and looks at them at the
// beginning of the next, but now and then in the same one. Whatever comes late, and however late, it has to end like the one that had everything in time.
#include "ironnet/sync/meter.hpp"
#include "ironnet/sync/plan.hpp"
#include "ironnet/sync/timeline.hpp"

#include <algorithm>
#include <cstdio>
#include <map>
#include <random>
#include <vector>

using namespace ironnet;
namespace {
int failures = 0, checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

struct Console {
    std::uint64_t state = 1;
    Both packet{}, pad{};
    bool operator==(const Console &) const = default;
    static std::uint64_t mix(std::uint64_t s, const Both &b) { for (const Input &i : b) s = (s ^ i.buttons ^ static_cast<std::uint64_t>(i.axes[2]) << 20) * 0x9E3779B97F4A7C15ull, s ^= s >> 31; return s; }
    bool run(int every) {  // true: it looked at the new packet
        const bool now = every && state % static_cast<unsigned>(every) == 0;
        if (now) packet = pad, state = mix(state, packet);
        else state = mix(state, packet), packet = pad;
        return now;
    }
};
struct Paper : Machine {
    Console c;
    std::map<std::uint32_t, Console> kept;
    bool looked = false;
    std::uint32_t given = 0, runs = 0;
    bool wrong_call = false;
    void give(std::uint32_t f, const Both &in) override { given = f, c.pad = in; }
    bool unread(std::uint32_t f) override { wrong_call |= f != given; return !looked; }
    void amend(std::uint32_t, const Both &was, const Both &now) override { wrong_call |= !(c.packet == was); c.packet = now; }
    void keep(std::uint32_t f) override { kept[f] = c; }
    void back(std::uint32_t f) override { const auto i = kept.find(f); if (i == kept.end()) { wrong_call = true; return; } c = i->second; kept.erase(std::next(i), kept.end()); }
    std::uint64_t hash(std::uint32_t) override { return c.state; }
};
}

int main() {
    std::uint64_t repeated = 0, amended = 0, looked = 0;
    for (unsigned seed = 1; seed <= 400; ++seed) {
        std::mt19937 r(seed);
        const int most = static_cast<int>(seed % 8), every = seed % 3 ? static_cast<int>(seed % 50) : 0;
        constexpr std::uint32_t kFrames = 3000;
        std::vector<Both> in(kFrames + 1);
        for (int p = 0; p < 2; ++p)
            for (std::uint32_t f = 0; f < kFrames;) {
                Input i;
                i.buttons = static_cast<std::uint16_t>(r()), i.axes[2] = static_cast<std::uint8_t>(r());
                for (std::uint32_t n = 1 + r() % 20; n-- && f < kFrames; ++f) in[f][static_cast<std::size_t>(p)] = i;
            }
        Console right;
        std::vector<std::uint64_t> hashes;
        for (std::uint32_t f = 0; f < kFrames; ++f) { hashes.push_back(right.state); right.pad = in[f]; right.run(every); }

        Paper m;
        Timeline t(m, most);
        std::uint32_t known = 0;
        const Timeline::Source s{[&] { return known; }, [&](std::uint32_t f) { Both b = in[f]; if (f >= known) b[1] = known ? in[known - 1][1] : Input{}; return b; }};
        std::uint32_t told = 0;
        bool good = true;
        while (t.frame() < kFrames || known < kFrames || t.repeating()) {
            if (!t.repeating()) known = std::min(kFrames, std::max<std::uint32_t>(known, t.frame() > 12 ? t.frame() - r() % 12 : r() % 2)), known = t.frame() >= kFrames - 1 ? kFrames : known;
            if (t.frame() >= kFrames && !t.repeating()) break;
            if (!t.repeating() && r() % 100 == 0) t.drill();
            if (!t.step(s)) { known = std::min(kFrames, known + 1); continue; }
            m.looked = m.c.run(every), ++m.runs;
            std::uint32_t f; std::uint64_t h;
            if (t.settled(s, f, h)) good &= f >= told && h == hashes[f], told = f + 1;
        }
        CHECK(good && told + 40 > kFrames);
        CHECK(!m.wrong_call);
        CHECK(m.c == right);
        for (std::size_t d = static_cast<std::size_t>(most) + 2; d < 16; ++d) CHECK(!t.counters().depth[d]);
        if (!every) CHECK(!t.counters().depth[static_cast<std::size_t>(most) + 1] && !t.counters().looked);
        CHECK(m.runs == kFrames + t.counters().repeated + t.counters().drills && t.counters().drills > 5);
        repeated += t.counters().repeated, amended += t.counters().amended, looked += t.counters().looked;
    }
    {   // what a computer says of itself: nothing until it knows, and the whole way to the picture when it does
        const auto one = [](double work, double card, double later, int soon, int late, bool drills = true) {
            Meter m;
            for (int i = 0; i < 1000; ++i) {
                m.frame(work + (i % 25 ? 0 : 1)), m.asked(i % 1000 < soon);
                const bool again = drills && i % 100 == 50;
                if (again) m.repeated(work - 1), m.back(.8);
                m.picture(again ? 12 + later : 12, again, i % 1000 < late ? 34 : 16.7, true, true);
            }
            m.card(card);
            return m.get();
        };
        CHECK(!Meter().get().known() && !one(5, 2, 7, 0, 0, false).known());
        const Capability c = one(5, 2, 9, 30, 0);
        CHECK(c.known() && c.frame_us == 5000 && c.resim_us == 5000 && c.restore_us == 800 && c.picture_us == 11000 && !c.late_pm && c.looked_pm == 30);
        CHECK(one(5, 2, 0, 0, 0).picture_us == 7800);  // a picture cannot come sooner than what was repeated for it
        CHECK(one(5, 2, 9, 0, 40).late_pm >= 39);
        CHECK(one(5, 9, 9, 0, 0).picture_us == 18000);  // a slow graphics card counts, with the same processor
        const Allowed a{Wish::adaptive, 1};
        const LinkStats far{100, 8, 0, 40};
        CHECK(decide(far, one(1.5, .4, 2.4, 30, 0), one(1.5, .4, 2.4, 30, 0), 1, a)->method == Method::rollback);
        CHECK(decide(far, one(1.5, .4, 2.4, 30, 0), one(1.5, 6, 2.4, 30, 0), 1, a)->method == Method::delay);  // the slower of the two
    }
    std::printf("repeated %llu, amended %llu, looked at in their frame %llu\n%d checks, %d failed\n", static_cast<unsigned long long>(repeated), static_cast<unsigned long long>(amended), static_cast<unsigned long long>(looked), checks, failures);
    return failures != 0;
}
