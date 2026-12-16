// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The configuration screen, in a window of its own: before the game when there is no valid disc, or at any time with
// F1 while the game waits. Keyboard, mouse or controller.
#pragma once

#include "settings.hpp"

#include <SDL3/SDL.h>

#include <filesystem>
#include <functional>
#include <string>

namespace t5::play {

enum class MenuResult { play, quit, restart };

struct MenuContext {
    bool in_game = false;
    std::function<void(const SDL_Event &)> forward;  // controllers coming and going must reach the game's input too
    std::function<std::string(int)> player;          // what player n is using
    std::filesystem::path settings_file;
    std::string notice;                              // shown at the top
    const Settings *running = nullptr;               // what the game was started with: other values wait for a restart
    SDL_Window *over = nullptr;                      // the game's window
    int page = 0;                                    // tests: the page to show
    std::filesystem::path capture;                   // tests: save a picture of the screen here and leave
};

MenuResult run_menu(Settings &s, const MenuContext &context);

}
