// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironcheats/t5/t5_cheats.hpp"

#include "ps2/cpu.hpp"
#include "ps2/generated.hpp"
#include "ps2/memory.hpp"
#include "ps2/system.hpp"

#include <cstring>

namespace ironcheats::t5 {

std::vector<CheatInfo> cheats() {
    const std::vector<std::int64_t> presets(std::begin(kMultiplierPresets), std::end(kMultiplierPresets));
    return {
        {kP1Damage, "Daño de P1", "Multiplica el daño que hace el jugador 1. Se aplica al golpe siguiente.", Kind::multiplier, Scope::player1, 100, 10000, 1000, presets, true},
        {kP2Damage, "Daño de P2", "Multiplica el daño que hace el jugador 2. Se aplica al golpe siguiente.", Kind::multiplier, Scope::player2, 100, 10000, 1000, presets, true},
        {kP1Infinite, "Vida infinita P1", "El jugador 1 no pierde vida. Los golpes y sus efectos se ven igual.", Kind::toggle, Scope::player1, 0, 1, 0, {}, true},
        {kP2Infinite, "Vida infinita P2", "El jugador 2 no pierde vida. Los golpes y sus efectos se ven igual.", Kind::toggle, Scope::player2, 0, 1, 0, {}, true},
        {kP1OneHit, "KO de un golpe P1", "Cualquier daño que haga el jugador 1 deja al rival sin vida.", Kind::toggle, Scope::player1, 0, 1, 0, {}, true},
        {kP2OneHit, "KO de un golpe P2", "Cualquier daño que haga el jugador 2 deja al rival sin vida.", Kind::toggle, Scope::player2, 0, 1, 0, {}, true},
        {kInfiniteTime, "Tiempo infinito", "El reloj del asalto no avanza. El ritmo del juego no cambia.", Kind::toggle, Scope::game, 0, 1, 0, {}, true},
    };
}

namespace {

// The game's code around each point: a point acts only when every word is there.
struct Site {
    std::uint32_t pc;
    std::uint32_t before, at, after;
};
#ifdef T5_EDITION_US
// SLUS-21059. The same three points; its flags are read through $gp and into v0, and a2 is already added up.
constexpr Site kNoDamageBranch{0x001F59DCu, 0x8F829738u, 0x14400008u, 0x03C0282Du};  // lw v0,-0x68c8(gp); bnez v0; move a1,fp
constexpr Site kDamage{0x001F59F0u, 0x96220228u, 0x00061400u, 0x03C21023u};          // lhu v0,0x228(s1); sll v0,a2,16; subu v0,fp,v0
constexpr Site kTimerBranch{0x0020A224u, 0x8F829744u, 0x14400004u, 0x3C03003Bu};     // lw v0,-0x68bc(gp); bnez v0; lui v1,0x3b
constexpr std::uint32_t kFighter[kPlayers] = {0x003A8AD0u, 0x003A93A0u};
constexpr int kFlag = 2;  // the register each branch tests
#else
constexpr Site kNoDamageBranch{0x001FFD44u, 0x8C43F568u, 0x1460000Au, 0x03C0282Du};  // lw v1,-0xa98(v0); bnez v1; move a1,fp
constexpr Site kDamage{0x001FFD5Cu, 0x02953021u, 0x00061400u, 0x03C21023u};          // addu a2,s4,s5; sll v0,a2,16; subu v0,fp,v0
constexpr Site kTimerBranch{0x002150A8u, 0x8C43F574u, 0x14600007u, 0x3C03003Cu};     // lw v1,-0xa8c(v0); bnez v1; lui v1,0x3c
constexpr std::uint32_t kFighter[kPlayers] = {0x003BCC30u, 0x003BD500u};
constexpr int kFlag = 3;  // the register each branch tests
#endif

std::uint32_t word(std::uint32_t a) {
    std::uint32_t w = 0;
    std::memcpy(&w, ps2::g_ram + (a & (ps2::kRamSize - 4u)), 4);
    return w;
}
bool intact(const Site &s) { return word(s.pc - 4) == s.before && word(s.pc) == s.at && word(s.pc + 4) == s.after; }
void set_reg(ps2::Cpu &c, int r, std::int32_t v) { c.r[r].sd[0] = v; }
std::int32_t reg(const ps2::Cpu &c, int r) { return static_cast<std::int32_t>(c.r[r].w[0]); }
int fighter(std::uint32_t a) {
    a &= 0x1FFFFFFFu;
    return a == kFighter[0] ? 0 : a == kFighter[1] ? 1 : -1;
}
constexpr int kA2 = 6, kS1 = 17, kS4 = 20, kS5 = 21, kFp = 30;

bool handler(ps2::Cpu &c, std::uint32_t pc) { return Runtime::get().on_probe(c, pc); }

}  // namespace

Runtime &Runtime::get() {
    static Runtime r;
    return r;
}

Runtime::Runtime() : values_(cheats()) {}

void Runtime::install() {
    if (installed_.exchange(true)) return;
    ps2::set_probe_handler(handler);
}

Combat Runtime::combat() const {
    Combat c;
    if (!values_.enabled()) return c;
    const auto v = [&](const char *id) { return values_.get(values_.index(id)); };
    c.multiplier[0] = static_cast<std::int32_t>(v(kP1Damage));
    c.multiplier[1] = static_cast<std::int32_t>(v(kP2Damage));
    c.infinite_health[0] = v(kP1Infinite) != 0;
    c.infinite_health[1] = v(kP2Infinite) != 0;
    c.one_hit_ko[0] = v(kP1OneHit) != 0;
    c.one_hit_ko[1] = v(kP2OneHit) != 0;
    c.infinite_time = v(kInfiniteTime) != 0;
    return c;
}

bool Runtime::on_probe(ps2::Cpu &c, std::uint32_t pc) {
    calls_.fetch_add(1, std::memory_order_relaxed);
    if (!values_.enabled()) return true;  // the switch off: the game as it is
    const Combat combat = this->combat();
    switch (pc) {
    case kNoDamageBranch.pc: {
        const int victim = fighter(c.r[kS1].w[0]);
        if (victim < 0 || !skip_damage(combat, victim)) return true;
        if (static_cast<std::int64_t>(reg(c, kS4)) + reg(c, kS5) <= 0) return true;  // nothing to take this frame: the game as it is
        if (!intact(kNoDamageBranch)) { refused_.fetch_add(1, std::memory_order_relaxed); return true; }
        if (reg(c, kFlag) == 0) {  // the game's own no-damage word decides the branch: it takes that path
            set_reg(c, kFlag, 1);
            effects_.fetch_add(1, std::memory_order_relaxed);
            if (trace_) trace_(victim, reg(c, kS4) + reg(c, kS5), -1);
        }
        return true;
    }
    case kDamage.pc: {
        const int victim = fighter(c.r[kS1].w[0]);
        if (victim < 0) return true;
        if (!intact(kDamage)) { refused_.fetch_add(1, std::memory_order_relaxed); return true; }
        const Damage d = decide_damage(combat, victim, reg(c, kS4), reg(c, kS5), reg(c, kFp));
        if (trace_) trace_(victim, reg(c, kS4) + reg(c, kS5), d.a2);
        if (d.changed) {
            set_reg(c, kS4, d.s4);
            set_reg(c, kS5, d.s5);
            set_reg(c, kA2, d.a2);
            effects_.fetch_add(1, std::memory_order_relaxed);
        }
        return true;
    }
    case kTimerBranch.pc:
        if (!freeze_timer(combat)) return true;
        if (!intact(kTimerBranch)) { refused_.fetch_add(1, std::memory_order_relaxed); return true; }
        if (reg(c, kFlag) == 0) {
            set_reg(c, kFlag, 1);
            effects_.fetch_add(1, std::memory_order_relaxed);
        }
        return true;
    default:
        return true;  // a probe of another build: nothing to do, and nothing printed
    }
}

bool Runtime::read_progress(Progress &p) const {
    if (!ps2::active_program().empty()) return false;  // Arcade History or Devil Within: another program in that memory
    p.money = word(kMoneyAt);
    p.unlock_count = word(kUnlockCountAt);
    return true;
}

bool Runtime::write_progress(const Progress &p, bool permanent) {
    if (!ps2::active_program().empty()) return false;
    if (p.money > kMaxMoney || p.unlock_count > 0xFFFFu) return false;  // the game counts on: more than 9 is a real save
    std::memcpy(ps2::g_ram + kMoneyAt, &p.money, 4);
    std::memcpy(ps2::g_ram + kUnlockCountAt, &p.unlock_count, 4);
    if (!permanent) temporary_.fetch_add(1, std::memory_order_relaxed);
    return true;
}

}  // namespace ironcheats::t5
