// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "input.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace t5::play {

namespace {

constexpr int kTriggerBase = 100;
constexpr Sint16 kTriggerDown = 8000;  // about a quarter of the travel

int parse_pad(const std::string &name) {
    if (name.empty()) return -1;
    const SDL_GamepadAxis axis = SDL_GetGamepadAxisFromString(name.c_str());
    if (axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) return kTriggerBase + axis;
    const SDL_GamepadButton button = SDL_GetGamepadButtonFromString(name.c_str());
    return button == SDL_GAMEPAD_BUTTON_INVALID ? -1 : button;
}

// A stick's dead zone is round and the rest of the travel still covers the whole range.
void stick(SDL_Gamepad *pad, SDL_GamepadAxis ax, SDL_GamepadAxis ay, int deadzone, std::uint8_t &x, std::uint8_t &y) {
    const double vx = SDL_GetGamepadAxis(pad, ax) / 32767.0, vy = SDL_GetGamepadAxis(pad, ay) / 32767.0, zone = deadzone / 100.0;
    const double length = std::hypot(vx, vy);
    if (length <= zone) {
        x = y = 128;
        return;
    }
    const double scale = (length - zone) / (1.0 - zone) / length;
    const auto byte = [scale](double v) { return static_cast<std::uint8_t>(std::clamp(std::lround(128.0 + v * scale * 127.5), 0l, 255l)); };
    x = byte(vx), y = byte(vy);
}

}

std::string pad_control(const SDL_Event &e) {
    if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        const char *name = SDL_GetGamepadStringForButton(static_cast<SDL_GamepadButton>(e.gbutton.button));
        return name ? name : "";
    }
    if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && e.gaxis.value > 20000) {
        if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) return "lefttrigger";
        if (e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) return "righttrigger";
    }
    return {};
}

void Input::apply(const Settings &s) {
    const std::lock_guard lock(m_);
    for (std::size_t p = 0; p < 2; ++p)
        for (std::size_t i = 0; i < kButtons; ++i) {
            const std::string &key = s.player[p].key[i];
            map_[p].key[i] = key.empty() ? SDL_SCANCODE_UNKNOWN : SDL_GetScancodeFromName(key.c_str());
            if (!key.empty() && map_[p].key[i] == SDL_SCANCODE_UNKNOWN) std::fprintf(stderr, "[input] unknown key \"%s\"\n", key.c_str());
            map_[p].pad[i] = parse_pad(s.player[p].pad[i]);
            if (!s.player[p].pad[i].empty() && map_[p].pad[i] < 0) std::fprintf(stderr, "[input] unknown pad control \"%s\"\n", s.player[p].pad[i].c_str());
        }
    rumble_on_ = s.rumble;
    deadzone_ = s.deadzone;
    refresh(0);
    refresh(1);
}

void Input::open_present() {
    int count = 0;
    if (SDL_JoystickID *ids = SDL_GetGamepads(&count)) {
        const std::lock_guard lock(m_);
        for (int i = 0; i < count; ++i) plug(ids[i]);
        SDL_free(ids);
    }
}

void Input::plug(SDL_JoystickID id) {
    for (const Device &d : device_)
        if (d.pad && d.id == id) return;
#ifdef __ANDROID__
    // The touch controls are a virtual controller (play/android.cpp): a real controller always takes the first player from them,
    // and they move to the second port if it is free.
    if (!SDL_IsJoystickVirtual(id) && device_[0].pad && SDL_IsJoystickVirtual(device_[0].id)) {
        if (!device_[1].pad) {
            device_[1] = device_[0];
            refresh(1);
        } else SDL_CloseGamepad(device_[0].pad);
        device_[0] = {};
    }
#endif
    char guid[33];
    SDL_GUIDToString(SDL_GetGamepadGUIDForID(id), guid, sizeof guid);
    int port = -1;
    for (int p = 0; p < 2 && port < 0; ++p)
        if (!device_[static_cast<std::size_t>(p)].pad && device_[static_cast<std::size_t>(p)].lost && device_[static_cast<std::size_t>(p)].guid == guid) port = p;
    for (int p = 0; p < 2 && port < 0; ++p)
        if (!device_[static_cast<std::size_t>(p)].pad) port = p;
    if (port < 0) return;  // both ports taken: it gets one when somebody leaves
    SDL_Gamepad *pad = SDL_OpenGamepad(id);
    if (!pad) {
        std::fprintf(stderr, "[input] cannot open a controller: %s\n", SDL_GetError());
        return;
    }
    device_[static_cast<std::size_t>(port)] = {pad, id, guid, false, 0, 0};
    std::fprintf(stderr, "[input] player %d: %s\n", port + 1, SDL_GetGamepadName(pad));
    refresh(port);
}

void Input::unplug(SDL_JoystickID id) {
    for (int p = 0; p < 2; ++p) {
        Device &d = device_[static_cast<std::size_t>(p)];
        if (!d.pad || d.id != id) continue;
        SDL_CloseGamepad(d.pad);
        d.pad = nullptr;
        d.lost = started_;  // a controller that leaves before the game has seen it was never there
        std::fprintf(stderr, "[input] player %d: controller unplugged\n", p + 1);
        refresh(p);
    }
    // A third controller that was waiting.
    int count = 0;
    if (SDL_JoystickID *ids = SDL_GetGamepads(&count)) {
        for (int i = 0; i < count; ++i)
            if (ids[i] != id) plug(ids[i]);
        SDL_free(ids);
    }
}

void Input::refresh(int player) {
    const auto p = static_cast<std::size_t>(player);
    const Device &d = device_[p];
    PadState s;
    for (std::size_t i = 0; i < kButtons; ++i) {
        std::uint8_t force = map_[p].key[i] != SDL_SCANCODE_UNKNOWN && keys_[map_[p].key[i]] ? 255 : 0;
        if (force && (i == kUp || i == kDown || i == kLeft || i == kRight)) s.keys |= static_cast<std::uint16_t>(1u << i);
        if (d.pad && map_[p].pad[i] >= kTriggerBase) {
            const Sint16 v = SDL_GetGamepadAxis(d.pad, static_cast<SDL_GamepadAxis>(map_[p].pad[i] - kTriggerBase));
            if (v >= kTriggerDown) force = std::max<std::uint8_t>(force, static_cast<std::uint8_t>(v >> 7));
        } else if (d.pad && map_[p].pad[i] >= 0 && SDL_GetGamepadButton(d.pad, static_cast<SDL_GamepadButton>(map_[p].pad[i]))) force = 255;
        s.pressure[i] = force;
        if (force) s.buttons |= static_cast<std::uint16_t>(1u << i);
    }
    // The PS2's direction pad cannot send two opposite directions; a keyboard can.
    const auto opposite = [&s](Button a, Button b) {
        const auto both = static_cast<std::uint16_t>((1u << a) | (1u << b));
        if ((s.buttons & both) == both) s.buttons = static_cast<std::uint16_t>(s.buttons & ~both);
    };
    opposite(kUp, kDown);
    opposite(kLeft, kRight);
    s.keys &= s.buttons;
    if (d.pad) {
        stick(d.pad, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, deadzone_, s.axes[0], s.axes[1]);
        stick(d.pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, deadzone_, s.axes[2], s.axes[3]);
    }
    // Port 1 always has a controller (the keyboard at least) except while the one in use has been pulled out.
    s.connected = d.pad || (player == 0 ? !d.lost : second_keyboard_);
    if (s.buttons != now_[p].buttons && !changed_[p]) changed_[p] = SDL_GetTicksNS();
    tapped_[p] |= static_cast<std::uint16_t>(s.buttons & ~now_[p].buttons);
    now_[p] = s;
}

void Input::event(const SDL_Event &e) {
    const std::lock_guard lock(m_);
    switch (e.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (e.key.repeat || e.key.scancode >= SDL_SCANCODE_COUNT) return;
        keys_[e.key.scancode] = e.type == SDL_EVENT_KEY_DOWN;
        for (std::size_t p = 0; p < 2; ++p) {
            if (std::find(map_[p].key.begin(), map_[p].key.end(), e.key.scancode) == map_[p].key.end()) continue;
            if (p == 1) second_keyboard_ = true;
            else device_[0].lost = false;  // the keyboard takes over from the controller that left
            refresh(static_cast<int>(p));
        }
        break;
    case SDL_EVENT_GAMEPAD_ADDED: plug(e.gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED: unplug(e.gdevice.which); break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
        const SDL_JoystickID id = e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION ? e.gaxis.which : e.gbutton.which;
        for (int p = 0; p < 2; ++p)
            if (device_[static_cast<std::size_t>(p)].pad && device_[static_cast<std::size_t>(p)].id == id) refresh(p);
        break;
    }
    default: break;
    }
}

void Input::release_keys() {
    const std::lock_guard lock(m_);
    keys_.fill(false);
    refresh(0);
    refresh(1);
}

void Input::drive_rumble() {
    const std::lock_guard lock(m_);
    const Uint64 now = SDL_GetTicks();
    for (std::size_t p = 0; p < 2; ++p) {
        Device &d = device_[p];
        if (!d.pad) continue;
        const std::uint16_t want = rumble_on_ ? rumble_[p] : std::uint16_t{0};
        // Repeated while it lasts, and it ends by itself if this program stops answering.
        if (want == d.motors && (!want || now - d.motors_at < 250)) continue;
        SDL_RumbleGamepad(d.pad, static_cast<Uint16>((want >> 8) * 257), want & 1u ? 0xFFFF : 0, want ? 500 : 0);
        d.motors = want;
        d.motors_at = now;
    }
}

void Input::close() {
    const std::lock_guard lock(m_);
    for (Device &d : device_)
        if (d.pad) {
            SDL_RumbleGamepad(d.pad, 0, 0, 0);
            SDL_CloseGamepad(d.pad);
            d.pad = nullptr;
        }
}

std::string Input::describe(int player) const {
    const std::lock_guard lock(m_);
    const Device &d = device_[static_cast<std::size_t>(player)];
    if (d.pad) {
        const char *name = SDL_GetGamepadName(d.pad);
        return name ? name : "mando";
    }
    return player == 0 ? "teclado" : second_keyboard_ ? "teclado" : "sin mando (o pulsa una de sus teclas)";
}

PadState Input::take(int player) {
    const std::lock_guard lock(m_);
    const auto p = static_cast<std::size_t>(player);
    started_ = true;
    PadState s = now_[p];
    const auto missed = static_cast<std::uint16_t>(tapped_[p] & ~s.buttons);
    for (std::size_t i = 0; i < kButtons; ++i)
        if (missed >> i & 1u) s.buttons |= static_cast<std::uint16_t>(1u << i), s.pressure[i] = 255;
    tapped_[p] = 0;
    if (changed_[p]) {
        if (latency_.size() < 100000) latency_.push_back(static_cast<float>(static_cast<double>(SDL_GetTicksNS() - changed_[p]) / 1e6));
        changed_[p] = 0;
    }
    return s;
}

void Input::set_rumble(int player, std::uint16_t motors) {
    const std::lock_guard lock(m_);
    rumble_[static_cast<std::size_t>(player)] = motors;
}

void Input::take_latency(std::vector<float> &ms) {
    const std::lock_guard lock(m_);
    ms = latency_;
}

}
