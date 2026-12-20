// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What the player can see of the machine while playing, and what is written down by itself when something goes wrong.
// Both read one summary per second: nothing here runs on the threads of the game.
#pragma once

#include "sound.hpp"
#include "telemetry.hpp"

#include <SDL3/SDL.h>

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace t5::play {

// A small window of its own over the game: IronGS draws no text and is not changed.
class Monitor {
public:
    ~Monitor() { hide(); }
    void show(SDL_Window *game, const std::string &kind, const Second &s, const SoundStats &sound, const std::string &setup, double target_hz);
    void hide();

private:
    SDL_Window *window_ = nullptr;
    SDL_Renderer *renderer_ = nullptr;
    int scale_ = 0, lines_ = 0, columns_ = 0;
};

// The same kind of small window, in the other corner, for what IronCheats is doing: always seen while it acts.
class Badge {
public:
    ~Badge() { hide(); }
    void show(SDL_Window *game, const std::vector<std::string> &lines);
    void hide();

private:
    SDL_Window *window_ = nullptr;
    SDL_Renderer *renderer_ = nullptr;
    int scale_ = 0, lines_ = 0, columns_ = 0;
};

// One text file per session with how it ran: a line for each second with a late VBlank, a stopped picture or a cut in
// the sound, and a line per minute.
class Journal {
public:
    ~Journal() { close(); }
    void open(const std::filesystem::path &folder, const std::string &header);
    void second(const Second &s, const SoundStats &sound, double target_hz, bool settled);  // settled: no start or pause in it
    void note(const std::string &text);
    void close();

private:
    void stamp();
    std::FILE *file_ = nullptr;
    std::uint64_t seconds_ = 0, troubled_ = 0, written_ = 0, late_ = 0, underruns_ = 0, overruns_ = 0;
    double fps_ = 0, work_max_ = 0, interval_max_ = 0;  // since the last minute's line
    std::uint64_t minute_late_ = 0, minute_underruns_ = 0;
    Clock::time_point began_{};
};

}
