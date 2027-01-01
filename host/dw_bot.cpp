// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Laboratory only (t5run): T5_BOT=<first frame> walks through Devil Within on its own. It reads where Jin
// stands, prefers the ground he has trodden least and fights what stops him. The pad is all it drives.
#include "dw_bot.hpp"

#include "region/edition.hpp"

#include "iop/sio2.hpp"
#include "ps2/memory.hpp"
#include "ps2/system.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <utility>

namespace t5::dw_bot {
namespace {

constexpr double kPi = 3.14159265358979, kCell = 1500.0;
constexpr std::uint16_t kSquare = 0x8000, kCross = 0x4000, kTriangle = 0x1000;

template <class T> bool read(std::uint32_t address, T &out) {
    if (address < 0x100000u || address >= 0x01FFFFF0u) return false;
    std::memcpy(&out, ps2::g_ram + address, sizeof out);
    return true;
}

constexpr std::uint32_t kJin = region::kPal ? 0x2ACB70u : 0x2AAB70u;

bool jin(double &x, double &z) {  // where he stands; false while no level is on
    std::uint32_t p = 0, q = 0;
    float at[4];
    static const bool aimed = std::getenv("T5_BOT_AIM") != nullptr;  // (a boss room has no map)
    if (!read(region::kPal ? 0x41DCB8u : 0x41CDD0u, p) || !read(p + 0x168u, q) || (!q && !aimed) || !read(kJin, at) || at[3] != 1.0f) return false;
    x = at[0], z = at[2];
    return true;
}

double camera() {  // the angle that turns a tilt of the stick into a direction on the ground, from the view matrix
    float right[4], back[4];
    if (!read(kJin + 0x2170u, right) || !read(kJin + 0x2190u, back)) return 0;
    return std::atan2(-back[2], -right[2]) + kPi / 2;
}

using Cell = std::pair<int, int>;
Cell cell(double x, double z) { return {static_cast<int>(std::floor(x / kCell)), static_cast<int>(std::floor(z / kCell))}; }
constexpr int kStep[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

std::map<Cell, int> g_visits;
std::map<std::pair<Cell, int>, int> g_walls;  // a side of a cell that did not let him through, and how often
double g_x = 0, g_z = 0;
std::map<std::pair<Cell, int>, int> g_time;
int g_side = 0, g_fight = 0, g_rounds = 0;
Cell g_from;

// The side to leave `here` by: the first step to the nearest side nobody has gone through and no wall closes.
int plan(Cell here) {
    std::map<Cell, int> first;
    std::deque<Cell> queue{here};
    first[here] = -1;
    while (!queue.empty()) {
        const Cell c = queue.front();
        queue.pop_front();
        for (int k = 0; k < 4; ++k) {
            const int side = (k + g_side) % 4;
            if (const auto w = g_walls.find({c, side}); w != g_walls.end() && w->second > g_rounds) continue;
            const Cell to{c.first + kStep[side][0], c.second + kStep[side][1]};
            const int leave = first[c] < 0 ? side : first[c];
            if (!g_visits.count(to)) return leave;
            if (first.emplace(to, leave).second) queue.push_back(to);
        }
    }
    return -1;
}

}

void vblank() {
    static const char *spec = std::getenv("T5_BOT");
    if (!spec) return;
    static const std::uint64_t from = std::strtoull(spec, nullptr, 10);
    const std::uint64_t f = ps2::frame_count();
    if (f < from) return;
    double x, z;
    std::uint16_t pad = 0;
    if (!jin(x, z)) {  // no level: texts and menus, where cross goes on
        ps2::iop::sio2::set_axis(0, 2, 0x80);
        ps2::iop::sio2::set_axis(0, 3, 0x80);
        ps2::iop::sio2::set_buttons(0, f % 60 < 4 ? kCross : 0);
        return;
    }
    // T5_BOT_AIM=<address of x, y, z>: a boss; he is walked to and hit.
    static const char *aim = std::getenv("T5_BOT_AIM");
    static const std::uint32_t target = aim ? static_cast<std::uint32_t>(std::strtoul(aim, nullptr, 16)) : 0u;
    if (float at[4]; target && read(target, at) && std::isfinite(at[0]) && std::isfinite(at[2])) {
        const double dx = at[0] - x, dz = at[2] - z, turn = std::atan2(dz, dx) - camera(), push = std::hypot(dx, dz) < 900 ? 40 : 127;
        const std::uint64_t t = f % 24;
        pad = std::hypot(dx, dz) > 2500 ? 0 : t < 4 || (t >= 8 && t < 12) ? kSquare : t >= 16 && t < 20 ? kTriangle : 0;
        ps2::iop::sio2::set_buttons(0, pad);
        ps2::iop::sio2::set_axis(0, 2, static_cast<std::uint8_t>(128 + std::lround(std::cos(turn) * push)));
        ps2::iop::sio2::set_axis(0, 3, static_cast<std::uint8_t>(128 + std::lround(std::sin(turn) * push)));
        if ((f - from) % 300 == 0) std::fprintf(stderr, "[bot] frame %llu at %.0f %.0f, target %.0f %.0f\n", static_cast<unsigned long long>(f), x, z, at[0], at[2]);
        return;
    }
    const Cell here = cell(x, z);
    if (std::hypot(x - g_x, z - g_z) > 6000) g_visits.clear(), g_walls.clear(), g_time.clear(), g_rounds = 0, g_from = here;
    if ((f - from) % 600 == 0) std::fprintf(stderr, "[bot] frame %llu at %.0f %.0f, %zu cells, round %d\n", static_cast<unsigned long long>(f), x, z, g_visits.size(), g_rounds);
    g_x = x, g_z = z;
    if (!g_visits.count(here) || here != g_from) {
        ++g_visits[here];
        if (here == Cell{g_from.first + kStep[g_side][0], g_from.second + kStep[g_side][1]}) g_walls.erase({g_from, g_side}), g_time.erase({g_from, g_side});
        g_from = here, g_fight = 0;
        if (const int side = plan(here); side >= 0) g_side = side;
        else ++g_rounds;  // all walls: doors may have opened since, so every side is tried once more
    } else if (const int tries = ++g_time[{here, g_side}]; tries % 60 == 0) {  // a second at the same side, in one go or not
        if (tries % 120 == 0) {
            ++g_walls[{here, g_side}];
            if (const int side = plan(here); side >= 0) g_side = side;
            else ++g_rounds;
        } else g_fight = 60;
    }
    if (g_fight) --g_fight;
    const double tx = (here.first + 0.5 + kStep[g_side][0]) * kCell, tz = (here.second + 0.5 + kStep[g_side][1]) * kCell;
    const double g_stick = std::atan2(tz - z, tx - x) - camera();
    const std::uint64_t t = f % 24;
    if (g_fight) pad = t < 4 ? kSquare : t >= 8 && t < 12 ? kSquare : t >= 16 && t < 20 ? kTriangle : 0;
    ps2::iop::sio2::set_buttons(0, pad);
    // The stick's angle: 0 is right, a quarter turn is up (0x00).
    ps2::iop::sio2::set_axis(0, 2, static_cast<std::uint8_t>(128 + std::lround(std::cos(g_stick) * 127)));
    ps2::iop::sio2::set_axis(0, 3, static_cast<std::uint8_t>(128 + std::lround(std::sin(g_stick) * 127)));
}

}
