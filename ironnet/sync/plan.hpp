// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet Adaptive: with what method and how much delay a match is going to be played.
#pragma once

#include "ironnet/core/types.hpp"

#include <optional>

namespace ironnet {

inline constexpr double kFrameMs = 1000.0 / 59.94;
inline constexpr int kMaxDelay = 8;

// How a match is going to be played, by the line and by the slower of the two computers in each thing. It is decided before a match, looked at again
// between two fights, and never changes in one. nullopt: no setting gives a good game.
//
// Rollback is chosen only when it takes frames of delay away and there would be more than kUnnoticed of them: with fewer, waiting looks better
// than correcting what has already been seen. It never leaves less than that: each frame of delay is one guess less.
inline constexpr int kUnnoticed = 1;

// What is allowed, and what is known of the game and of the match.
struct Allowed {
    Wish wish = Wish::delay;    // of the two together: see together()
    int grace = 0;              // 1 for a game that looks at the buttons in the frame after the one they arrive in (timeline.hpp), when what came
                                // late can be put right without repeating: rollback covers one frame more for nothing. Delay never guesses
    int most = 2;               // frames the program lets itself repeat at once
    double changes = 300;       // times a minute that the busier of the two players presses or lets go of something
};
inline constexpr Wish together(Wish a, Wish b) { return a == Wish::delay || b == Wish::delay ? Wish::delay : a == Wish::rollback && b == Wish::rollback ? Wish::rollback : Wish::adaptive; }

// IronNet Adaptive does not choose what would be seen to jerk again and again. A picture that comes kUnseenMs late is not noticed; later than that,
// it is a jerk, and there may be kJerks of them a minute at most. And a computer in which more than kLatePm pictures of each thousand are
// already late has nothing to spare.
inline constexpr double kUnseenMs = kFrameMs / 4, kJerks = 2;
inline constexpr int kLatePm = 10;
bool seen(const Capability &a, const Capability &b);  // one repeated frame is noticed in one of the two
double jerks(const Capability &a, const Capability &b, const Decision &d, double changes);  // that would be seen each minute

std::optional<Decision> decide(const LinkStats &line, const Capability &a, const Capability &b, int least_delay, const Allowed &allowed);

}
