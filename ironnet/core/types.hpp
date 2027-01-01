// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet Core: the words every part of IronNet uses. Nothing here knows which game is being played: a game is a number, its rules are bytes
// that only its own adapter reads, and a player is some buttons for each frame.
#pragma once

#include <array>
#include <cstdint>

namespace ironnet {

inline constexpr std::uint16_t kProtocol = 7;

// The games with a number of their own, so that one meeting server can serve all of them and never mix them. A number is never used again.
enum Title : std::uint8_t { kTekken5 = 1, kTekkenTag = 2, kTekken4 = 3 };

struct Input {
    std::uint16_t buttons = 0;
    std::array<std::uint8_t, 4> axes{0x80, 0x80, 0x80, 0x80};
    std::uint8_t order = 0;  // the host's: how to go on once this frame has been read, as order_of() writes it. 0: as until now
    bool operator==(const Input &) const = default;
};

// Both machines must be the same one: with any of these different the match is refused and the reason is said.
struct Identity {
    std::uint16_t protocol = kProtocol;
    std::uint8_t title = 0;    // which game: see kTitles. 0 is nobody's
    std::uint8_t edition = 0;  // its region, 1 to 15; each game says what its numbers mean. In the PS2 recompilations 1 is PAL and 2 NTSC-U
    std::uint8_t cheats = 0;
    std::uint64_t engine = 0;  // this program, whole
    std::uint64_t game = 0;    // the program on the disc
};
inline bool valid(const Identity &i) { return i.title && i.edition >= 1 && i.edition <= 15; }
enum class Refusal : std::uint8_t { none, protocol, title, edition, engine, game, cheats, connection, terms };
Refusal compare(const Identity &a, const Identity &b);
const char *name(Refusal r);  // one word, for the launcher to put into the player's language

// What a computer can do, measured on it while it plays. All 0: not known yet, or it cannot go back.
struct Capability {
    std::uint16_t frame_us = 0;    // the processor, for a normal frame: 95 of 100 below it
    std::uint16_t resim_us = 0;    // and for one repeated frame
    std::uint16_t restore_us = 0;  // and for going back
    std::uint16_t picture_us = 0;  // how much later than usual the player sees a picture when one frame was repeated for it: 95 of 100 below it.
                                   // It is the whole way: the processor, the drawing, the graphics card and the screen
    std::uint16_t late_pm = 0;     // pictures of each thousand that come a whole refresh late without repeating anything
    std::uint16_t looked_pm = 0;   // frames of each thousand in which the game looks at the buttons too soon to put them right without repeating
    bool known() const { return frame_us && resim_us && picture_us; }
};

enum class Method : std::uint8_t { delay = 0, rollback = 1 };
// What a player wants. Going back needs that both allow it: with one of the two on delay, the match is by delay. rollback, only if both ask for it, is
// played without looking at how it will be seen; adaptive, only when it will be seen well.
enum class Wish : std::uint8_t { delay = 0, adaptive = 1, rollback = 2 };
struct Decision {
    Method method = Method::delay;
    std::uint8_t delay = 0, rollback = 0;  // frames: that the buttons wait; that the console can repeat
    bool operator==(const Decision &) const = default;
};

// A decision in the byte of Input::order, never 0: the method, 3 bits of rollback and 4 of delay, which go from 1.
inline constexpr std::uint8_t order_of(const Decision &d) { return static_cast<std::uint8_t>((d.method == Method::rollback ? 0x80 : 0) | (d.rollback & 7) << 4 | ((d.delay + 1) & 15)); }
inline constexpr bool read_order(std::uint8_t o, Decision &d) {
    if (!(o & 15)) return false;
    d = {o & 0x80 ? Method::rollback : Method::delay, static_cast<std::uint8_t>((o & 15) - 1), static_cast<std::uint8_t>(o >> 4 & 7)};
    return d.method == Method::rollback || !d.rollback;
}

// What the room plays with: the host's choice, the same console for both. Only the adapter of the game knows what it says (Settings::fits).
using Terms = std::array<std::uint8_t, 16>;

struct LinkStats {
    double rtt_ms = 0;     // middle one of those measured
    double jitter_ms = 0;  // how much longer 95 of 100 take, over the middle one
    double loss = 0;       // 0..1, of pings with no answer
    int samples = 0;
};

}
