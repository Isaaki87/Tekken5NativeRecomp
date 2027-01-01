// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet Adaptive: with what method and how much delay a match is going to be played.
#pragma once

#include "ironnet/core/types.hpp"

#include <optional>

namespace ironnet {

inline constexpr double kFrameMs = 1000.0 / 59.94;
inline constexpr int kMaxDelay = 8;

// IronNet Adaptive: how this match is going to be played. It looks at the line and at the slower of the two computers. It is decided before
// a match and holds for the whole of it; between matches it is looked at again. nullopt: no setting gives a good game.
// grace: 1 for a game that looks at the buttons in the frame after the one they arrive in (timeline.hpp), when what came late can be put right
// without repeating: rollback covers one frame more for nothing. Delay does not use it: it never guesses.
// Rollback is chosen only when it takes frames of delay away and there would be more than kUnnoticed of them: with fewer, waiting looks better
// than correcting what has already been seen. It never leaves less than that: each frame of delay is one guess less.
inline constexpr int kUnnoticed = 1;
std::optional<Decision> decide(const LinkStats &line, const Capability &a, const Capability &b, int least_delay = 0, bool allow_rollback = true, int grace = 0);

}
