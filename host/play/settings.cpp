// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "settings.hpp"

#include <algorithm>
#include <charconv>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <sstream>

namespace t5::play {

const std::array<const char *, kButtons> kButtonNames = {"select", "l3", "r3", "start", "up", "right", "down", "left", "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square"};

namespace {

std::string trim(const std::string &s) {
    const auto from = s.find_first_not_of(" \t\r\n"), to = s.find_last_not_of(" \t\r\n");
    return from == std::string::npos ? std::string() : s.substr(from, to - from + 1);
}

bool choice(std::string &out, const std::string &v, std::initializer_list<const char *> allowed) {
    if (std::find(allowed.begin(), allowed.end(), v) == allowed.end()) return false;
    out = v;
    return true;
}

bool number(int &out, const std::string &v, int low, int high) {
    int n = 0;
    const auto [end, ec] = std::from_chars(v.data(), v.data() + v.size(), n);
    if (ec != std::errc() || end != v.data() + v.size() || n < low || n > high) return false;
    out = n;
    return true;
}

bool flag(bool &out, const std::string &v) {
    if (v != "0" && v != "1") return false;
    out = v == "1";
    return true;
}

bool set(Settings &s, const std::string &key, const std::string &v) {
    if (key == "iso") return s.iso = v, true;
    if (key == "window") return choice(s.window, v, {"window", "borderless", "fullscreen"});
    if (key == "window_width") return number(s.window_width, v, 320, 16384);
    if (key == "window_height") return number(s.window_height, v, 240, 16384);
    if (key == "scale") return std::find_if(kScales.begin(), kScales.end(), [&](const char *k) { return v == k; }) != kScales.end() && (s.scale = v, true);
#ifdef _WIN32
    if (key == "api") return choice(s.api, v, {"auto", "vulkan", "d3d12", "d3d11"});
#else
    if (key == "api") return choice(s.api, v, {"auto", "vulkan"});  // Linux: Vulkan only (a Windows file's DirectX is refused, auto stays)
#endif
    if (key == "profile") return flag(s.profile, v);
    if (key == "aspect") return choice(s.aspect, v, {"4:3", "16:9", "fill"});
    if (key == "filter") return true;  // of the first playable build: it had no effect
    if (key == "output") return choice(s.output, v, {"720", "900", "1080", "native"});
#ifdef T5_EDITION_US
    if (key == "video") return choice(s.video, v, {"ntsc", "525p"});
#else
    if (key == "video") return choice(s.video, v, {"pal50", "pal60", "525p"});
#endif
    if (key == "upscale") return choice(s.upscale, v, {"fsr", "lanczos", "bilinear"});
    if (key == "sharpness") return choice(s.sharpness, v, {"off", "soft", "medium", "strong"});
    if (key == "fxaa") return flag(s.fxaa, v);
    if (key == "monitor") return choice(s.monitor, v, {"off", "fps", "full"});
    if (key == "present") return choice(s.present, v, {"fifo", "mailbox", "immediate"});
    if (key == "isa") return choice(s.isa, v, {"auto", "sse2", "sse41", "avx2"});
    if (key == "threads") return choice(s.threads, v, {"1", "ee-gs", "ee-vu", "ee-vu-gs"});
    if (key == "language") return choice(s.language, v, {"en", "fr", "es", "de", "it"});
    if (key == "fast_boot") return flag(s.fast_boot, v);
    if (key == "memory_card") return flag(s.memory_card, v);
    if (key == "volume") return number(s.volume, v, 0, 100);
    if (key == "audio_ms") return number(s.audio_ms, v, 20, 200);
    if (key == "rumble") return flag(s.rumble, v);
    if (key == "deadzone") return number(s.deadzone, v, 0, 50);
    if (key == "diagnostics") return flag(s.diagnostics, v);
    // p1.key.cross = J, p2.pad.l2 = lefttrigger
    if (key.size() > 7 && key[0] == 'p' && (key[1] == '1' || key[1] == '2') && key[2] == '.' && key[6] == '.') {
        Bindings &b = s.player[static_cast<std::size_t>(key[1] - '1')];
        const std::string kind = key.substr(3, 3), name = key.substr(7);
        for (std::size_t i = 0; i < kButtons; ++i)
            if (name == kButtonNames[i] && (kind == "key" || kind == "pad")) return (kind == "key" ? b.key : b.pad)[i] = v, true;
    }
    return false;
}

}

Settings::Settings() {
    reset_bindings(0);
    reset_bindings(1);
}

void Settings::reset_bindings(int p) {
    Bindings &b = player[static_cast<std::size_t>(p)];
    //       select   L3                 R3                  start     up       right      down       left       L2             R2              L1               R1                triangle circle cross  square
    b.pad = {"back", "leftstick", "rightstick", "start", "dpup", "dpright", "dpdown", "dpleft", "lefttrigger", "righttrigger", "leftshoulder", "rightshoulder", "y", "b", "a", "x"};
    if (p == 0) b.key = {"Backspace", "", "", "Return", "W", "D", "S", "A", "Q", "E", "U", "O", "I", "L", "K", "J"};
    else b.key = {"", "", "", "Keypad Enter", "Up", "Right", "Down", "Left", "Keypad 7", "Keypad 9", "Keypad 1", "Keypad 3", "Keypad 8", "Keypad 6", "Keypad 5", "Keypad 4"};
}

const std::array<const char *, 11> kScales = {"1", "1.25", "1.5", "1.75", "2", "3", "4", "5", "6", "7", "8"};

double scale_value(const std::string &scale) {
    double v = 1.0;
    if (std::find_if(kScales.begin(), kScales.end(), [&](const char *k) { return scale == k; }) == kScales.end()) return 1.0;
    std::from_chars(scale.data(), scale.data() + scale.size(), v);
    return v;
}

const std::array<Profile, 3> kProfiles = {{{"ahorro", "Ahorro", "1", "720", "bilinear", "off", false}, {"equilibrado", "Equilibrado", "2", "1080", "bilinear", "off", false}, {"calidad", "Calidad", "3", "1080", "fsr", "soft", false}}};

void apply_profile(Settings &s, const Profile &p) {
    s.scale = p.scale, s.output = p.output, s.upscale = p.upscale, s.sharpness = p.sharpness, s.fxaa = p.fxaa;
}

int profile_of(const Settings &s) {
    for (std::size_t i = 0; i < kProfiles.size(); ++i) {
        const Profile &p = kProfiles[i];
        if (s.scale == p.scale && s.output == p.output && s.upscale == p.upscale && s.sharpness == p.sharpness && s.fxaa == p.fxaa) return static_cast<int>(i);
    }
    return -1;
}

bool output_size(const Settings &s, int &width, int &height) {
    if (s.output == "native") return false;
    height = std::stoi(s.output);
    width = height * 16 / 9;
    return true;
}

bool needs_restart(const Settings &a, const Settings &b) {
    return a.iso != b.iso || a.scale != b.scale || a.api != b.api || a.profile != b.profile || a.video != b.video || a.upscale != b.upscale || a.sharpness != b.sharpness || a.fxaa != b.fxaa || a.present != b.present || a.isa != b.isa ||
           a.language != b.language || a.memory_card != b.memory_card || a.audio_ms != b.audio_ms || a.diagnostics != b.diagnostics;
}

LoadReport load(const std::filesystem::path &file, Settings &s) {
    LoadReport report;
    std::ifstream in(file, std::ios::binary);
    if (!in) return report;
    report.existed = true;
    std::string line;
    bool filter = false, chosen = false;
    for (int n = 1; std::getline(in, line); ++n) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto eq = line.find('=');
        if (eq != std::string::npos && trim(line.substr(0, eq)) == "upscale") filter = true;
        if (eq != std::string::npos && trim(line.substr(0, eq)) == "video_chosen") {
            chosen = true;
            continue;
        }
        if (eq == std::string::npos || !set(s, trim(line.substr(0, eq)), trim(line.substr(eq + 1)))) report.problems.push_back("línea " + std::to_string(n) + ": " + line);
    }
    // Until v0.1.0 a file without the line meant FSR, and its owner keeps it. New files have the line (bilinear).
    if (!filter) s.upscale = "fsr";
    // Until v0.2.0 the file always named the interlaced mode the disc starts in, chosen or not. Progressive is the start for
    // everyone since v1.0.0; what the player chooses from then on stays.
    if (!chosen) s.video = "525p";
    return report;
}

bool save(const std::filesystem::path &file, const Settings &s) {
    std::ostringstream o;
    o << "# Tekken 5 Native Recomp: configuración local. Se edita desde el propio juego (F1).\n"
      << "iso = " << s.iso << "\nwindow = " << s.window << "\nwindow_width = " << s.window_width << "\nwindow_height = " << s.window_height << "\noutput = " << s.output << "\nscale = " << s.scale << "\napi = " << s.api << "\nprofile = " << s.profile
      << "\naspect = " << s.aspect << "\nvideo = " << s.video << "\nvideo_chosen = 1" << "\nupscale = " << s.upscale << "\nsharpness = " << s.sharpness << "\nfxaa = " << s.fxaa << "\npresent = " << s.present << "\nisa = " << s.isa << "\nthreads = " << s.threads << "\nlanguage = " << s.language
      << "\nfast_boot = " << s.fast_boot << "\nmemory_card = " << s.memory_card << "\nvolume = " << s.volume << "\naudio_ms = " << s.audio_ms << "\nrumble = " << s.rumble
      << "\ndeadzone = " << s.deadzone << "\ndiagnostics = " << s.diagnostics << "\nmonitor = " << s.monitor << "\n";
    for (int p = 0; p < 2; ++p)
        for (std::size_t i = 0; i < kButtons; ++i) {
            const Bindings &b = s.player[static_cast<std::size_t>(p)];
            o << 'p' << p + 1 << ".key." << kButtonNames[i] << " = " << b.key[i] << "\np" << p + 1 << ".pad." << kButtonNames[i] << " = " << b.pad[i] << '\n';
        }
    std::filesystem::path part = file;
    part += ".part";
    {
        std::ofstream out(part, std::ios::binary | std::ios::trunc);
        out << o.str();
        out.close();
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(part, file, ec);
    return !ec;
}

}
