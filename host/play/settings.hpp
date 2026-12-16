// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What the player chooses, and the one text file it is kept in. No SDL here: names only, so it can be tested alone.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace t5::play {

// Bit of each button in the PS2 controller's 16-bit word.
enum Button { kSelect, kL3, kR3, kStart, kUp, kRight, kDown, kLeft, kL2, kR2, kL1, kR1, kTriangle, kCircle, kCross, kSquare, kButtons };
extern const std::array<const char *, kButtons> kButtonNames;

struct Bindings {
    std::array<std::string, kButtons> key;  // SDL scancode name; empty: none
    std::array<std::string, kButtons> pad;  // SDL gamepad button name, or "lefttrigger" / "righttrigger"; empty: none
};

struct Settings {
    std::string iso;
    std::string window = "window";       // window, borderless, fullscreen
    int window_width = 1280, window_height = 960;
    int scale = 2;                       // internal resolution: times the PS2's
    std::string aspect = "4:3";          // 4:3, 16:9 (for the game's own wide setting), fill
    std::string filter = "bilinear";     // bilinear, nearest, sharp
    // mailbox (no tearing and never waits for the monitor), fifo (vsync: a late compositor holds the game back),
    // immediate (tears). With fewer pictures a second than the monitor's, the first two look the same.
    std::string present = "mailbox";
    std::string isa = "auto";
    std::string threads = "ee-vu-gs";
    std::string language = "es";         // the console's language, which the game follows: en fr es de it
    bool fast_boot = true;
    bool memory_card = true;
    int volume = 100;                    // percent
    int audio_ms = 45;                   // audio waiting to be played, target
    bool rumble = true;
    int deadzone = 8;                    // percent of the stick's travel
    bool diagnostics = false;
    std::array<Bindings, 2> player;

    Settings();
    void reset_bindings(int player);
};

struct LoadReport {
    bool existed = false;
    std::vector<std::string> problems;  // lines left out, in words for the player
};
// A value that is not valid keeps its default and is reported: a damaged file never stops the game.
LoadReport load(const std::filesystem::path &file, Settings &s);
// Written beside the file and renamed over it. false: nothing changed on disk.
bool save(const std::filesystem::path &file, const Settings &s);

}
