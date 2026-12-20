// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironcheats/t5/t5_rules.hpp"

#include <algorithm>

namespace ironcheats::t5 {

namespace {
constexpr std::int32_t kMaxPart = 0x3FFF;  // well inside the game's signed 16-bit fields and a2 << 16
}

std::int32_t scale_part(std::int32_t part, std::int32_t multiplier) {
    if (part <= 0 || multiplier == 1000) return part;
    const std::int64_t scaled = (static_cast<std::int64_t>(part) * multiplier + 500) / 1000;
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(scaled, 1, kMaxPart));
}

Damage decide_damage(const Combat &combat, int victim, std::int32_t s4, std::int32_t s5, std::int32_t health) {
    Damage d{s4, s5, s4 + s5, false};
    if (victim < 0 || victim >= kPlayers || d.a2 <= 0) return d;  // nothing taken this frame: nothing to change
    const int attacker = 1 - victim;
    if (combat.one_hit_ko[attacker]) {
        const std::int32_t whole = health <= 0 ? 0 : static_cast<std::int32_t>((static_cast<std::int64_t>(health) + 0xFFFF) >> 16);
        const std::int32_t a2 = std::clamp(std::max(d.a2, whole), 1, kMaxPart);
        d.s5 = a2 - d.s4;
        d.a2 = a2;
        d.changed = true;
        return d;
    }
    const std::int32_t m = combat.multiplier[attacker];
    if (m != 1000) {
        d.s4 = scale_part(s4, m);
        d.s5 = scale_part(s5, m);
        d.a2 = d.s4 + d.s5;
        d.changed = d.a2 != s4 + s5 || d.s4 != s4;
    }
    return d;
}

}  // namespace ironcheats::t5
