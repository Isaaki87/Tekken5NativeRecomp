// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#pragma once

#include <cstdint>

namespace t5::play {

// How many finished frames may wait for the GS thread. Two, as anywhere; but a graphics card that was resting at its
// lowest clocks can stop for 50 to 220 ms in all when the load rises, and the game and its sound need not stop with it: they
// go on for up to twelve frames, which the GS thread draws in a moment afterwards. A card that never catches up is not
// resting but slow, and there twelve frames would only be delay between the pad and the picture: back to two.
class Backlog {
public:
    static constexpr std::uint32_t kUsual = 2, kBurst = 12;
    static constexpr int kPatience = 30;  // frames
    std::uint32_t most() const { return slow_ ? kUsual : kBurst; }
    void seen(std::uint32_t waiting) {  // before each new frame
        if (waiting >= kUsual) slow_ = slow_ || ++behind_ > kPatience;
        else if (waiting == 0) behind_ = 0, slow_ = false;
    }

private:
    int behind_ = 0;
    bool slow_ = false;
};

}
