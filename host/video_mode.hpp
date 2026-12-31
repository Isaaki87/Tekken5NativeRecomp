// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The video modes Tekken 5 itself has, asked for from outside its menus. Every change of mode is the game's own code:
//   pal50   SetGsCrt(1, 3): how the PAL edition starts.
//   pal60   SetGsCrt(1, 2): what its screen settings menu offers. The request that menu leaves for the main loop is
//           left here, once, as soon as the game has made its screen.
//   525p    SetGsCrt(0, 0x50), 60 Hz: "vga" among the program's start-up arguments. The PAL menu never offers it.
// The NTSC-U edition has two:
//   ntsc    SetGsCrt(1, 2), 60 Hz: how it starts.
//   525p    as above.
// There is no progressive mode at 50 Hz in the program.
#pragma once

#include "region/edition.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace t5 {

class VideoMode {
public:
    bool choose(const std::string &name);        // pal50, pal60 or 525p; NTSC-U: ntsc or 525p
    std::vector<std::string> arguments() const;  // for ps2::boot(), after the program's name
    void step(std::uint64_t frame);              // emulation thread, every VBlank
    bool pending() const { return pending_; }

private:
    std::string name_ = region::kPal ? "pal50" : "ntsc";
    bool pending_ = false;
};

}
