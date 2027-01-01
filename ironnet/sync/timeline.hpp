// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Two consoles kept the same when the other player's buttons come late: each runs on with a guess (the buttons the other had last), and when
// the real ones come and are others, what they change is done again.
//
// How much that is depends on when the game looks at the buttons. Many look at the beginning of a frame at what arrived during the one before.
// Then, when the frame ends, nothing has come of the wrong buttons yet: it is enough to put the right ones in their place (Machine::amend)
// and the console is exactly the one that would have had them from the beginning. That only the machine can tell, frame by frame
// (Machine::unread). If they had been looked at, that frame runs again too. So two frames late usually cost one repeated frame, and one, none.
//
// No sockets, clock or game here.
#pragma once

#include "ironnet/core/types.hpp"

#include <array>
#include <cstdint>
#include <functional>

namespace ironnet {

using Both = std::array<Input, 2>;  // the host's first

// What the adapter of a game does for this. A "frame" is called by its number in the match; the console always stands just before it.
class Machine {
public:
    virtual ~Machine() = default;
    virtual void give(std::uint32_t frame, const Both &in) = 0;                         // the buttons of that frame, about to run
    virtual bool unread(std::uint32_t frame) = 0;                                       // the one that has just run: nothing has looked at its buttons
    virtual void amend(std::uint32_t frame, const Both &was, const Both &now) = 0;      // that one's, standing just after it; only if unread() was true
    virtual void keep(std::uint32_t frame) = 0;                                         // it may have to come back here
    virtual void back(std::uint32_t frame) = 0;
    virtual void repeat(std::uint32_t frame, std::uint32_t until) { (void)frame, (void)until; }  // `frame` runs again; `until`, the new one. equal: it is over
    virtual std::uint64_t hash(std::uint32_t frame) = 0;
};

class Timeline {
public:
    // The other player's buttons, known without a gap up to (not including) known(); both(f) gives those of f, and f may be beyond: then the
    // other's are the last known ones, which is the prediction.
    struct Source { std::function<std::uint32_t()> known; std::function<Both(std::uint32_t)> both; };
    // most: frames it may have to repeat at once, when the first of them had not been looked at; one more when it had.
    Timeline(Machine &m, int most) : m_(m), most_(static_cast<std::uint32_t>(most)) {}

    void allow(int most) { most_ = static_cast<std::uint32_t>(most); }  // between two fights
    // Measures this computer: one frame is run twice with the same buttons, and nothing changes. Only when nobody would mind.
    void drill() { if (!drill_) drill_ = 1; }
    std::uint32_t frame() const { return frame_; }      // the one about to run
    bool repeating() const { return frame_ < live_ || just_; }  // it has gone back, and the new frame of this turn is still to run
    // The console stands before frame(). true: it has its buttons and can run. false: the other's are too far behind; try again when something arrives.
    bool step(const Source &s);
    // The newest frame whose console will never change again, with its hash. false: the same as the last time.
    bool settled(const Source &s, std::uint32_t &frame, std::uint64_t &hash);
    std::uint64_t hash_of(std::uint32_t frame) const { return hash_[frame % kRing]; }  // of the last 64
    bool sure(const Source &s) const;  // what the console is now does not depend on a guess

    struct Counters { std::uint64_t amended = 0, backs = 0, repeated = 0, kept = 0, looked = 0, drills = 0;  // looked: wrong buttons that the game had seen in their own frame
        std::array<std::uint64_t, 16> depth{}; };
    const Counters &counters() const { return n_; }

private:
    static constexpr std::uint32_t kRing = 64;
    bool correct(const Source &s);
    Machine &m_;
    std::uint32_t most_, frame_ = 0, live_ = 0;
    std::uint32_t checked_ = 0;  // all before it ran with the right buttons
    std::uint32_t told_ = 0;
    int drill_ = 0;              // 1: keep the next frame; 2: go back to it
    bool just_ = false;          // it has just come back to the new frame
    std::array<Both, kRing> used_{};
    std::array<std::uint64_t, kRing> hash_{};
    std::array<bool, kRing> unread_{};
    bool ran_ = false;           // frame() - 1 has just run, and unread() can be asked
    Counters n_;
};

}
