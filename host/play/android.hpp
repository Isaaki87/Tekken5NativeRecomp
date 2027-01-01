// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Android: what the game's library exchanges with its Java side (android/java, GameActivity and TouchOverlay).
//
// - The touch controls are drawn and read by Java, over the game and apart from its picture; they reach the game as one more
//   controller (an SDL virtual gamepad), so the game sees exactly what a controller would send, buttons held together included.
// - The system takes the window's surface away when the app leaves the screen: Java tells the game before it happens, and IronGS
//   lets it go; the game takes it back when the app returns.
// - The device, for the session's header and the diagnostics.
#pragma once

#include <functional>
#include <string>

namespace t5::play::android {

// Called on Java's UI thread just before the surface is destroyed. Set by the running session; empty when there is none.
void on_surface_lost(std::function<void()> f);
bool take_surface_lost();  // true once after the surface was lost (the session then takes the window back when it can)

// Makes the touch controller exist once SDL has its gamepads; removes it at the end of the game.
void touch_ready(bool ready);

std::string device();  // "manufacturer model, SoC, Android version (API)"

}
