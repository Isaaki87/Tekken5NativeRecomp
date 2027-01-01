// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/sync/plan.hpp"

#include <algorithm>
#include <cmath>

namespace ironnet {

std::optional<Decision> decide(const LinkStats &line, const Capability &a, const Capability &b, int least, bool allow_rollback, int grace) {
    least = std::clamp(least, 0, kMaxDelay);
    // Half the way there and back, plus what the slow packets take over it, plus half a frame: the two computers do not start their frames at
    // the same instant. With losses, one frame more: the packet that repeats the lost one is the next.
    const double late = line.rtt_ms / 2 + line.jitter_ms + kFrameMs / 2 + (line.loss > 0.01 ? kFrameMs : 0);
    const int need = static_cast<int>(std::ceil(late / kFrameMs));
    const int delay = std::max(need, least);
    // Frames the slower computer can go back, repeat and still show the next one in time, with a tenth of the frame to spare. Below 0: not even
    // go back, or nobody has measured it.
    const auto afford = [](const Capability &c) {
        const double left = kFrameMs * 900 - c.frame_us - c.restore_us;
        return !c.resim_us || !c.frame_us || left < 0 ? -1 : std::min(static_cast<int>(left / c.resim_us), 7);
    };
    const int back = allow_rollback ? std::min(afford(a), afford(b)) : -1;
    if (back >= 0 && delay > kUnnoticed) {
        const int with = std::max({least, need - back - grace, kUnnoticed});
        if (with < delay && with <= kMaxDelay) return Decision{Method::rollback, static_cast<std::uint8_t>(with), static_cast<std::uint8_t>(std::max(0, need - with - grace))};
    }
    if (delay > kMaxDelay || line.loss > 0.25) return std::nullopt;
    return Decision{Method::delay, static_cast<std::uint8_t>(delay), 0};
}

}
