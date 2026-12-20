// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronCheats for Tekken 5 PAL (SCES-53202): what each cheat decides at the game's own points, as plain functions of the
// values the game has there. No emulation here, so the rules are tested alone (tests/ironcheats).
//
// The game's damage routine (0x001FF9D0) adds up what the fighter it is called for (the victim) takes this frame:
// s5 the hits of its list of two, s4 the throw and hold damage, a2 = s4 + s5. Then, unless one of the game's own
// "no damage" words (0x003BF568, 0x003BF578) is set, health (16.16 at fighter + 0x69C) loses a2 << 16 and is kept
// between 0 and the maximum; health 0 from a non-zero health is the game's KO. The cheats change only those values.
//
// Priority when cheats disagree (documented in docs/IRONCHEATS.md):
//   1. infinite health of the victim: the game takes its own no-damage path; nothing else applies;
//   2. one-hit KO of the attacker: the damage covers the victim's whole health;
//   3. the attacker's damage multiplier.
#pragma once

#include <cstdint>

namespace ironcheats::t5 {

inline constexpr int kPlayers = 2;

struct Combat {
    std::int32_t multiplier[kPlayers] = {1000, 1000};  // damage dealt by player n, thousandths
    bool infinite_health[kPlayers] = {false, false};
    bool one_hit_ko[kPlayers] = {false, false};
    bool infinite_time = false;
};

struct Damage {
    std::int32_t s4, s5, a2;  // the routine's registers after the cheats
    bool changed;
};

// One part of the damage times the multiplier: what was positive stays positive (at least 1), so a hit that the game
// counts keeps being counted; zero and negative parts (no damage, recovery) are never touched. The result fits the
// game's 16-bit damage fields.
std::int32_t scale_part(std::int32_t part, std::int32_t multiplier);

// victim: 0 or 1. health: the victim's health word (16.16) before the damage.
Damage decide_damage(const Combat &combat, int victim, std::int32_t s4, std::int32_t s5, std::int32_t health);

inline bool skip_damage(const Combat &combat, int victim) { return combat.infinite_health[victim]; }
inline bool freeze_timer(const Combat &combat) { return combat.infinite_time; }

}  // namespace ironcheats::t5
