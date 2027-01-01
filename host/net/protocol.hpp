// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet: what travels between the two players, inside the closed line of noise.hpp. That line says who wrote it; every size and every
// field is checked here all the same, because the other player's program is not this one's. No sockets and no game here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace t5::net {

inline constexpr std::uint16_t kProtocol = 5;
inline constexpr std::size_t kMaxPacket = 512, kMaxInputs = 48;

struct Input {
    std::uint16_t buttons = 0;
    std::array<std::uint8_t, 4> axes{0x80, 0x80, 0x80, 0x80};
    std::uint8_t delay = 0;  // the host's: from the frame it is played in, the delay of both is this one. 0: no change
    bool operator==(const Input &) const = default;
};

// Both machines must be the same one: with any of these different the match is refused and the reason is said.
struct Identity {
    std::uint16_t protocol = kProtocol;
    std::uint8_t edition = 0;  // 1 PAL, 2 NTSC-U
    std::uint8_t cheats = 0;
    std::uint64_t engine = 0;  // this program, whole
    std::uint64_t game = 0;    // the program on the disc
};
enum class Refusal : std::uint8_t { none, protocol, edition, engine, game, cheats, connection, terms };
Refusal compare(const Identity &a, const Identity &b);
const char *name(Refusal r);  // one word, for the launcher to put into the player's language

// What the room plays with: the host's choice, the same console for both.
struct Terms {
    std::uint8_t language = 1;  // the console's: 1 en, 2 fr, 3 es, 4 de, 5 it
    std::uint8_t wide = 0;      // 16:9
    std::uint8_t roster = 1;    // every fighter open from the beginning
    std::int64_t clock = 0;     // the console's date, seconds since 1970
    bool operator==(const Terms &) const = default;
    bool valid() const { return language >= 1 && language <= 5 && wide <= 1 && roster <= 1 && clock >= 0 && clock < 4102444800; }
};

// What a computer can do, in microseconds; measured on it before the match.
struct Capability {
    std::uint16_t frame_us = 0;    // a normal frame, 95 of 100 below it
    std::uint16_t resim_us = 0;    // one repeated frame (0: this computer cannot go back)
    std::uint16_t restore_us = 0;  // going back
};

enum class Method : std::uint8_t { delay = 0, rollback = 1 };
struct Decision {
    Method method = Method::delay;
    std::uint8_t delay = 0, rollback = 0;  // frames
    bool operator==(const Decision &) const = default;
};

enum class Type : std::uint8_t { hello = 1, refuse, ping, pong, propose, accept, input, want_rematch, bye };
enum class Bye : std::uint8_t { left = 1, desync, lost, refused, mode };  // mode: somebody went where there is no online

struct Packet {
    Type type{};
    // hello
    bool host = false, heard = false;  // heard: the sender already knows the other
    Identity id;
    Capability cap;
    Terms terms;             // the host's; the guest's are only what it would like
    std::uint8_t least = 1;  // frames of delay this player wants at least
    std::array<char, 60> name{};  // what this player wants to be called; net::clean_name() before showing it
    Decision plan;           // the host's: how it would be played now; delay 0, not known yet
    // ping, pong
    std::uint32_t seq = 0;
    // propose, accept, input, want_rematch: which match of the session
    std::uint8_t match = 0;
    Decision decision;
    // input
    std::uint32_t ack = 0;    // frames of the other player received without a gap
    std::uint32_t first = 0;  // frame of inputs[0]
    std::vector<Input> inputs;
    std::uint32_t hash_frame = 0;
    std::uint64_t hash = 0;
    std::int16_t lead = 0;    // how far ahead of the other the sender sees itself, in hundredths of a frame
    std::uint8_t reason = 0;  // refuse, bye
};

std::vector<std::uint8_t> encode(const Packet &p);
bool decode(std::span<const std::uint8_t> data, Packet &out);  // false: not one of these, whole and with nothing over

}
