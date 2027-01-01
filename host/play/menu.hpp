// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The configuration screen, in a window of its own: before the game when there is no valid disc, or at any time with
// F1 while the game waits. Keyboard, mouse or controller.
#pragma once

#include "settings.hpp"

#if T5_IRONCHEATS
#include "ironcheats/core/cheats.hpp"
#include "ironcheats/core/saveguard.hpp"
#include "ironcheats/t5/t5_cheats.hpp"
#endif

#include <SDL3/SDL.h>

#include <filesystem>
#include <functional>
#include <string>

namespace t5::play {

enum class MenuResult { play, quit, restart };

#if T5_IRONCHEATS
// The IronCheats page: what the menu may do to the cheats, the game's progress and the card.
struct CheatsMenu {
    ironcheats::Values *values = nullptr;
    ironcheats::SaveGuard *guard = nullptr;
    std::function<bool(ironcheats::t5::Progress &)> read;                                       // false: the game is not running
    std::function<std::string(const ironcheats::t5::Progress &, bool permanent)> write;         // what happened, in words
    std::function<void()> save;                                                                  // user/ironcheats.ini
    std::function<bool()> tainted;  // a cheat acted in this session or one is on: the game's saves stay off the card
};
#endif

struct MenuContext {
    bool in_game = false;
    std::function<void(const SDL_Event &)> forward;  // controllers coming and going must reach the game's input too
    std::function<std::string(int)> player;          // what player n is using
    std::filesystem::path settings_file;
    std::string notice;                              // shown at the top
    const Settings *running = nullptr;               // what the game was started with: other values wait for a restart
    SDL_Window *over = nullptr;                      // the game's window
    std::function<void(bool)> lend_window;           // Android: the game lets its window go while the menu draws on it
    int page = 0;                                    // tests: the page to show
    std::filesystem::path capture;                   // tests: save a picture of the screen here and leave
#if T5_IRONCHEATS
    const CheatsMenu *cheats = nullptr;
#endif
};

MenuResult run_menu(Settings &s, const MenuContext &context);

}
