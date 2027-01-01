// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What the player chooses, and the one text file it is kept in. No SDL here: names only, so it can be tested alone.
#pragma once

#include "region/edition.hpp"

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
#ifdef _WIN32
    std::string output = "1080";         // 720, 900, 1080 (16:9) or native: size of the screen mode, or of the window
#else
    std::string output = "native";       // Linux: the screen's own mode (1280 x 800 on Steam Deck); 720, 900 and 1080 as on Windows
#endif
    int window_width = 1280, window_height = 960;
    std::string scale = "2";             // internal resolution, times the PS2's: kScales (v0.1.0: 1.25 to 1.75 too)
    std::string api = "auto";            // auto (Vulkan, then Direct3D 12, then 11, by what the card has), vulkan, d3d12, d3d11
    bool profile = false;                // IronProfile: one line of renderer measures a second in user/logs
    std::string aspect = "4:3";          // 4:3, 16:9 (for the game's own wide setting), fill
    std::string video = "525p";  // progressive in both editions unless the player asks for another; the game's own modes: pal50, pal60, 525p; NTSC-U: ntsc, 525p (host/video_mode.hpp)
    // How the picture is fitted to the screen: bilinear (since v0.2.0, for new installs: a file already written keeps its
    // own), fsr (Lanczos when it shrinks), lanczos.
    std::string upscale = "bilinear";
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
extern const std::array<const char *, 11> kScales;
double scale_value(const std::string &scale);  // 2 for "2"; 1 for anything that is not in kScales

struct Profile {
    const char *name, *text;
    const char *scale;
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
