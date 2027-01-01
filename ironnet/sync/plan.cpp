// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/sync/plan.hpp"

#include <algorithm>
#include <cmath>

namespace ironnet {

bool seen(const Capability &a, const Capability &b) { return std::max(a.picture_us, b.picture_us) > kUnseenMs * 1000; }

double jerks(const Capability &a, const Capability &b, const Decision &d, double changes) {
    if (d.method != Method::rollback || !seen(a, b)) return 0;
    // With frames to repeat, every change of the other player may be one. Without them, only those that the game had already looked at.
    return d.rollback ? changes : changes * std::max(a.looked_pm, b.looked_pm) / 1000;
}

std::optional<Decision> decide(const LinkStats &line, const Capability &a, const Capability &b, int least, const Allowed &allowed) {
    least = std::clamp(least, 0, kMaxDelay);
    // Half the way there and back, plus what the slow packets take over it, plus half a frame: the two computers do not start their frames at
    // the same instant. With losses, one frame more: the packet that repeats the lost one is the next.
    const double late = line.rtt_ms / 2 + line.jitter_ms + kFrameMs / 2 + (line.loss > 0.01 ? kFrameMs : 0);
    const int need = static_cast<int>(std::ceil(late / kFrameMs));
    const int delay = std::max(need, least);
    // Frames the slower computer can go back, repeat and still run the next one in time, with a tenth of the frame to spare. Below 0: not even
    // go back. Before anything is known only who asked for it goes back, and one frame.
    const auto afford = [&](const Capability &c) {
        if (!c.known()) return allowed.wish == Wish::rollback ? std::min(1, allowed.most) : -1;
        const double left = kFrameMs * 900 - c.frame_us - c.restore_us;
        return left < 0 ? -1 : std::min(static_cast<int>(left / c.resim_us), allowed.most);
    };
    int back = allowed.wish == Wish::delay ? -1 : std::min(afford(a), afford(b));
    if (allowed.wish == Wish::adaptive && std::max(a.late_pm, b.late_pm) > kLatePm) back = -1;
    if (delay > kUnnoticed)
        for (; back >= 0; --back) {  // the most that may be repeated first
            const int with = std::max({least, need - back - allowed.grace, kUnnoticed});
            if (with >= delay || with > kMaxDelay) break;
            const Decision d{Method::rollback, static_cast<std::uint8_t>(with), static_cast<std::uint8_t>(std::max(0, need - with - allowed.grace))};
            if (allowed.wish == Wish::rollback || jerks(a, b, d, allowed.changes) <= kJerks) return d;
        }
    if (delay > kMaxDelay || line.loss > 0.25) return std::nullopt;
    return Decision{Method::delay, static_cast<std::uint8_t>(delay), 0};
}

}
