// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Tekken 5 as a machine of ironnet/sync/timeline.hpp: what IronNet Rollback needs of it. Only for a match whose two players allow it.
#pragma once

#include "ironnet/sync/timeline.hpp"

namespace t5::play {

class Rewinder : public ironnet::Machine {
public:
    // first: what the console calls the frame 0 of the match. hash: of what has to be equal on both sides, as cheap as it is needed.
    Rewinder(std::uint64_t first, std::function<std::uint64_t(std::uint32_t)> hash) : first_(first), hash_(std::move(hash)) {}
    static bool known_places();  // false: this edition has no table of where its pads are; every wrong frame is repeated whole
    static bool possible();      // this computer can go back at all
    void begin(int most);        // frames it may have to repeat at once, as Timeline says it
    void give(std::uint32_t frame, const ironnet::Both &in) override;
    bool unread(std::uint32_t frame) override;
    void amend(std::uint32_t frame, const ironnet::Both &was, const ironnet::Both &now) override;
    void keep(std::uint32_t frame) override;
    void back(std::uint32_t frame) override;
    std::uint64_t hash(std::uint32_t frame) override { return hash_ ? hash_(frame) : 0; }

private:
    std::uint64_t first_;
    std::function<std::uint64_t(std::uint32_t)> hash_;
};

}
