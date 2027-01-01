// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "rollback.hpp"

#include "ps2/rewind.hpp"

namespace t5::play {
namespace {
// Where the packets of each pad are, in each edition. Found by looking for known buttons in the whole memory (rollback_lab.cpp, RBT_FIND).
constexpr ps2::rewind::Places kPads[2] = {
#ifdef T5_EDITION_US
    {0x10C020, 0x15D400, {0x36342, 0x3648B, 0x371EB, 0x376AB}}, {0x10C020, 0x15D500, {0x36A52, 0x36B9B, 0x3738B, 0x376B4}},
#else
    {0x31D3B8, 0x15BB00, {0x36342, 0x3648B, 0x371EB, 0x376AB}}, {0x31D3B8, 0x15BC00, {0x36A52, 0x36B9B, 0x3738B, 0x376B4}},
#endif
};
ps2::rewind::Buttons of(const ironnet::Input &i) { return {i.buttons, i.axes}; }
bool same(const ironnet::Input &a, const ironnet::Input &b) { return a.buttons == b.buttons && a.axes == b.axes; }
}

bool Rewinder::known_places() { return kPads[0].game && kPads[1].game; }
bool Rewinder::possible() { return ps2::rewind::possible(); }
// One more when the game had looked at the buttons in their own frame.
void Rewinder::begin(int most) {
    ps2::rewind::begin(static_cast<std::uint32_t>(most) + 1);
    for (int p = 0; p < 2; ++p) if (kPads[p].game) ps2::rewind::watch(p, kPads[p]);
}
void Rewinder::give(std::uint32_t, const ironnet::Both &in) { for (int p = 0; p < 2; ++p) ps2::rewind::give(p, of(in[static_cast<std::size_t>(p)])); }
bool Rewinder::unread(std::uint32_t) { return ps2::rewind::unread(0) && ps2::rewind::unread(1); }
void Rewinder::amend(std::uint32_t, const ironnet::Both &was, const ironnet::Both &now) {
    for (std::size_t p = 0; p < 2; ++p) if (!same(was[p], now[p])) ps2::rewind::amend(static_cast<int>(p), of(now[p]));
}
void Rewinder::keep(std::uint32_t) { ps2::rewind::keep(); }
void Rewinder::back(std::uint32_t frame) { ps2::rewind::back(first_ + frame); }

}
