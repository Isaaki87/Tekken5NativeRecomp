// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "android.hpp"

#include <SDL3/SDL.h>

#include <jni.h>
#include <sys/system_properties.h>

#include <atomic>
#include <cstdio>
#include <mutex>

namespace t5::play::android {

namespace {

std::mutex g_m;
std::function<void()> g_surface_lost;
std::atomic<bool> g_lost{false};

// The touch controller: an SDL virtual gamepad with every button and axis of a standard one.
struct Touch {
    bool ready = false;          // SDL's gamepads exist
    SDL_JoystickID id = 0;
    SDL_Joystick *pad = nullptr;
    int buttons = 0;
    float x = 0, y = 0;
};
Touch g_touch;  // under g_m

void attach() {
    if (g_touch.pad || !g_touch.ready) return;
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    d.naxes = SDL_GAMEPAD_AXIS_COUNT;
    d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    d.name = "Tekken 5 touch controls";
    g_touch.id = SDL_AttachVirtualJoystick(&d);
    g_touch.pad = g_touch.id ? SDL_OpenJoystick(g_touch.id) : nullptr;
    if (!g_touch.pad) std::fprintf(stderr, "[touch] no virtual controller: %s\n", SDL_GetError());
    else std::fprintf(stderr, "[touch] touch controls connected\n");
    g_touch.buttons = 0;
}

void detach() {
    if (!g_touch.pad) return;
    SDL_CloseJoystick(g_touch.pad);
    SDL_DetachVirtualJoystick(g_touch.id);
    g_touch.pad = nullptr;
    g_touch.id = 0;
    std::fprintf(stderr, "[touch] touch controls disconnected\n");
}

Sint16 axis(float v) {
    const float c = v < -1.0f ? -1.0f : v > 1.0f ? 1.0f : v;
    return static_cast<Sint16>(c * 32767.0f);
}

std::string property(const char *name) {
    char value[PROP_VALUE_MAX] = "";
    __system_property_get(name, value);
    return value;
}

}

void on_surface_lost(std::function<void()> f) {
    const std::lock_guard lock(g_m);
    g_surface_lost = std::move(f);
}

bool take_surface_lost() { return g_lost.exchange(false); }

void touch_ready(bool ready) {
    const std::lock_guard lock(g_m);
    if (!ready) detach();
    g_touch.ready = ready;
}

std::string device() {
    std::string soc = property("ro.soc.model");
    if (soc.empty()) soc = property("ro.board.platform");
    return property("ro.product.manufacturer") + " " + property("ro.product.model") + ", " + soc + ", Android " + property("ro.build.version.release") + " (API " +
           property("ro.build.version.sdk") + ")";
}

}

using namespace t5::play::android;

// Java: org.tekken5nativerecomp.GameActivity. Bit n of `buttons` is SDL_GamepadButton n; L2 and R2 are bits 15 and 16 (the triggers
// are axes in SDL); x, y: the left stick, -1 to 1. Each call is the whole state, as the fingers are now.
extern "C" JNIEXPORT void JNICALL Java_org_tekken5nativerecomp_GameActivity_nativeTouch(JNIEnv *, jclass, jint buttons, jfloat x, jfloat y) {
    const std::lock_guard lock(g_m);
    attach();
    if (!g_touch.pad) return;
    const int changed = g_touch.buttons ^ buttons;
    for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b)
        if (changed & (1 << b)) SDL_SetJoystickVirtualButton(g_touch.pad, b, (buttons >> b) & 1);
    if (changed & (1 << 15)) SDL_SetJoystickVirtualAxis(g_touch.pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, (buttons >> 15) & 1 ? 32767 : 0);
    if (changed & (1 << 16)) SDL_SetJoystickVirtualAxis(g_touch.pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, (buttons >> 16) & 1 ? 32767 : 0);
    if (x != g_touch.x) SDL_SetJoystickVirtualAxis(g_touch.pad, SDL_GAMEPAD_AXIS_LEFTX, axis(x));
    if (y != g_touch.y) SDL_SetJoystickVirtualAxis(g_touch.pad, SDL_GAMEPAD_AXIS_LEFTY, axis(y));
    g_touch.buttons = buttons, g_touch.x = x, g_touch.y = y;
}

// The touch controls were hidden (a controller arrived, or the player turned them off): the virtual controller leaves.
extern "C" JNIEXPORT void JNICALL Java_org_tekken5nativerecomp_GameActivity_nativeTouchOff(JNIEnv *, jclass) {
    const std::lock_guard lock(g_m);
    detach();
}

// SDLSurface.surfaceDestroyed, before SDL's own handling: IronGS must let the surface go while it still exists.
extern "C" JNIEXPORT void JNICALL Java_org_tekken5nativerecomp_GameActivity_nativeSurfaceLost(JNIEnv *, jclass) {
    std::function<void()> f;
    {
        const std::lock_guard lock(g_m);
        f = g_surface_lost;
    }
    g_lost = true;
    if (f) f();
}
