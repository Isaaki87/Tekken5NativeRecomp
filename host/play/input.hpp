// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Keyboard and gamepads of the two players. The window's thread feeds events; the emulation takes one state per
// VBlank, which is how often the game reads its controllers.
#pragma once

#include "settings.hpp"

#include <SDL3/SDL.h>

#include <array>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace t5::play {

struct PadState {
    std::uint16_t buttons = 0;                          // Button bits
    std::array<std::uint8_t, 4> axes{128, 128, 128, 128};  // right x, right y, left x, left y, as the PS2 sends them
    std::array<std::uint8_t, kButtons> pressure{};      // 0..255 for each pressed button
    bool connected = false;
    std::uint16_t keys = 0;                             // the directions among `buttons` that a key holds

    // Devil Within walks with the left stick alone, which a keyboard does not have: its directions move it there too.
    void keys_on_stick() {
        const auto held = [this](Button b) { return (keys >> b & 1u) != 0; };
        if (axes[2] != 128 || axes[3] != 128) return;  // a controller's own stick
        if (held(kLeft) || held(kRight)) axes[2] = held(kLeft) ? 0 : 255;
        if (held(kUp) || held(kDown)) axes[3] = held(kUp) ? 0 : 255;
    }
};

class Input {
public:
    // Window thread.
    void apply(const Settings &s);          // bindings, dead zone, rumble
    void open_present();                    // controllers already plugged in
    void event(const SDL_Event &e);         // keys and everything about gamepads
    void release_keys();                    // the window lost the keyboard
    void drive_rumble();                    // what the game last asked for; call it a few times per frame
    void close();
    std::string describe(int player) const;

    // Emulation thread, once per VBlank.
    PadState take(int player);
    void set_rumble(int player, std::uint16_t motors);  // as ps2::pad_rumble(): bit 0 small, high byte large
    // Waiting time of the changes the game has just been given, for the statistics.
    void take_latency(std::vector<float> &ms);

private:
    struct Device {
        SDL_Gamepad *pad = nullptr;
        SDL_JoystickID id = 0;
        std::string guid;   // who left the port: the same model takes its place back
        bool lost = false;  // unplugged while playing: the game is told, as on the console
        std::uint16_t motors = 0;
        Uint64 motors_at = 0;
    };
    struct Map {
        std::array<SDL_Scancode, kButtons> key{};
        std::array<int, kButtons> pad{};  // SDL button, 100 + axis for a trigger, -1 none
    };
    void plug(SDL_JoystickID id);
    void unplug(SDL_JoystickID id);
    void refresh(int player);
    mutable std::mutex m_;
    std::array<Device, 2> device_;
    std::array<Map, 2> map_;
    std::array<PadState, 2> now_;
    std::array<std::uint16_t, 2> tapped_{};  // pressed since the game last looked, even if already released
    std::array<std::uint16_t, 2> rumble_{};
    std::array<Uint64, 2> changed_{};        // when the oldest change not yet taken happened
    std::vector<float> latency_;
    std::array<bool, SDL_SCANCODE_COUNT> keys_{};
    bool second_keyboard_ = false;           // player 2 is playing on the keyboard
    bool rumble_on_ = true;
    int deadzone_ = 8;
    bool started_ = false;                   // the game is reading its controllers
};

// Name for the configuration file of a pad event, or empty: "a", "dpup", "lefttrigger"...
std::string pad_control(const SDL_Event &e);

}
