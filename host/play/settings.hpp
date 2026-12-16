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
    std::string window = "fullscreen";   // window, borderless (the desktop as it is), fullscreen (at `output`)
    std::string output = "1080";         // 720, 900, 1080 (16:9) or native: size of the screen mode, or of the window
    int window_width = 1280, window_height = 960;
    int scale = 2;                       // internal resolution: times the PS2's
    std::string aspect = "4:3";          // 4:3, 16:9 (for the game's own wide setting), fill
    std::string video = "pal50";         // the game's own modes: pal50, pal60, 525p (host/video_mode.hpp)
    std::string upscale = "fsr";         // how the picture is fitted to the screen: fsr (Lanczos when it shrinks), lanczos, bilinear
    std::string sharpness = "off";       // off, soft, medium, strong: FSR's own sharpening, not with bilinear
    bool fxaa = false;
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
    std::string monitor = "off";         // off, fps, full
    std::array<Bindings, 2> player;

    Settings();
    void reset_bindings(int player);
};

// Starting points for the picture, not measured promises: a profile is only the values it sets.
struct Profile {
    const char *name, *text;
    int scale;
    const char *output, *upscale, *sharpness;
    bool fxaa;
};
extern const std::array<Profile, 3> kProfiles;
void apply_profile(Settings &s, const Profile &p);
int profile_of(const Settings &s);  // -1: none, the player's own values
// Output size in pixels; false for native.
bool output_size(const Settings &s, int &width, int &height);
// True when `now` needs a new start of the game to take effect over `running`.
bool needs_restart(const Settings &running, const Settings &now);

struct LoadReport {
    bool existed = false;
    std::vector<std::string> problems;  // lines left out, in words for the player
};
// A value that is not valid keeps its default and is reported: a damaged file never stops the game.
LoadReport load(const std::filesystem::path &file, Settings &s);
// Written beside the file and renamed over it. false: nothing changed on disk.
bool save(const std::filesystem::path &file, const Settings &s);

}
