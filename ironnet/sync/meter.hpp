// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What this computer can do, measured while it plays: see Capability. All of the way to the player's eyes counts, and not only the processor: a
// console that runs a frame again in time may still show its picture late. Until there is enough of everything it says nothing, and
// IronNet Adaptive then plays by delay.
//
// It may be told from two threads, the one of the console and the one that shows the pictures. No clock here.
#pragma once

#include "ironnet/core/types.hpp"

#include <cstddef>
#include <mutex>
#include <vector>

namespace ironnet {

class Meter {
public:
    // Of frames in a fight, which are the dearest ones.
    void frame(double ms);               // one run for the first time: what the busiest of the threads that work on it needed
    void asked(bool too_soon);           // whether the game had looked at the buttons of a frame before they could be put right
    // Of any moment.
    void repeated(double ms);            // one run again
    void back(double ms);                // going back
    void card(double ms) { const std::lock_guard l(m_); card_ = ms; }  // the graphics card, for one picture
    // A picture has been shown: how long after its frame could begin, how many were repeated for it, and how long after the one before. fair: nothing else
    // made it wait (the line, a loading). fight: as above.
    void picture(double after_ms, int repeated, double since_last_ms, bool fair, bool fight);

    Capability get() const;
    static constexpr std::size_t kFrames = 300, kAgain = 5;  // what "enough" is

private:
    struct Last {  // the last ones
        explicit Last(std::size_t most) : most(most) {}
        void add(double x) { if (v.size() < most) v.push_back(x); else v[at] = x; at = (at + 1) % most; }
        double of(double p) const;       // 0 to 1
        std::size_t most, at = 0;
        std::vector<double> v;
    };
    mutable std::mutex m_;
    Last frame_{1200}, repeated_{64}, back_{64}, usual_{60}, later_{64};
    double card_ = 0;
    std::uint64_t asked_ = 0, soon_ = 0, pictures_ = 0, late_ = 0;
    bool clean_ = false;                 // the picture before was fair, and nothing was repeated for it
};

}
