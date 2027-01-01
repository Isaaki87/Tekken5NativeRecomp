// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/sync/timeline.hpp"

#include <algorithm>

namespace ironnet {

// true: the console has gone back.
bool Timeline::correct(const Source &s) {
    const std::uint32_t end = std::min(s.known(), live_);
    while (checked_ < end && used_[checked_ % kRing] == s.both(checked_)) ++checked_;
    if (checked_ >= end) return false;
    const std::uint32_t wrong = checked_;
    const bool unread = unread_[wrong % kRing];
    const std::uint32_t from = wrong + (unread ? 1 : 0);
    if (from < live_) m_.back(from);
    if (unread) {
        const Both now = s.both(wrong);
        m_.amend(wrong, used_[wrong % kRing], now);
        used_[wrong % kRing] = now;
        checked_ = from;
        ++n_.amended;
    } else ++n_.looked;
    if (from == live_) return false;
    frame_ = from;
    ++n_.backs;
    n_.repeated += live_ - from;
    ++n_.depth[std::min<std::uint32_t>(live_ - from, 15)];
    return true;
}

bool Timeline::step(const Source &s) {
    if (ran_) unread_[(frame_ - 1) % kRing] = m_.unread(frame_ - 1), ran_ = false;
    if (frame_ == live_) {
        // What arrived while it was repeating can wait for the next frame, unless it is already too far: one going back in each is enough.
        const auto far = [&] { return live_ > checked_ + most_; };
        if (!just_ || far()) correct(s);
        if (drill_ == 2 && frame_ == live_) m_.back(--frame_), ++n_.drills;
        if (drill_ == 2) drill_ = 0;
        if (frame_ == live_ && far()) return false;
        if (frame_ == live_ && just_) m_.repeat(live_, live_);
        just_ = false;
    }
    if (frame_ < live_) m_.repeat(frame_, live_);
    const Both in = s.both(frame_);
    const bool drilled = drill_ == 1 && frame_ == live_;
    if (drilled) drill_ = 2;
    if (s.known() <= frame_ || drilled) m_.keep(frame_), ++n_.kept;  // somebody's guess in this frame, or in the one before, may bring it back here
    hash_[frame_ % kRing] = m_.hash(frame_);
    used_[frame_ % kRing] = in;
    m_.give(frame_, in);
    if (frame_ == live_) ++live_;
    else if (frame_ + 1 == live_) just_ = true;
    ++frame_;
    ran_ = true;
    return true;
}

bool Timeline::sure(const Source &s) const {
    std::uint32_t f = checked_;
    for (const std::uint32_t known = s.known(); f < frame_ && f < known && used_[f % kRing] == s.both(f);) ++f;
    return f >= frame_;
}

bool Timeline::settled(const Source &s, std::uint32_t &frame, std::uint64_t &hash) {
    if (repeating() || !live_) return false;
    const std::uint32_t end = std::min(s.known(), live_);
    while (checked_ < end && used_[checked_ % kRing] == s.both(checked_)) ++checked_;
    const std::uint32_t f = std::min(checked_, live_ - 1);  // the console before f has read, and holds, only buttons before f
    if (f < told_) return false;
    told_ = f + 1;
    frame = f, hash = hash_[f % kRing];
    return true;
}

}
