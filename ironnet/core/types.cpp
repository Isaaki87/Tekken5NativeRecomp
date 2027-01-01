// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/core/types.hpp"

namespace ironnet {

Refusal compare(const Identity &a, const Identity &b) {
    if (a.protocol != b.protocol) return Refusal::protocol;
    if (a.title != b.title) return Refusal::title;
    if (a.edition != b.edition) return Refusal::edition;
    if (a.cheats || b.cheats) return Refusal::cheats;
    if (a.engine != b.engine) return Refusal::engine;
    if (a.game != b.game) return Refusal::game;
    return Refusal::none;
}

const char *name(Refusal r) {
    static constexpr const char *kNames[] = {"none", "protocol", "title", "edition", "engine", "game", "cheats", "connection", "terms"};
    return r <= Refusal::terms ? kNames[static_cast<int>(r)] : "protocol";
}

}
