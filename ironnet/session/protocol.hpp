// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet: what travels between the two players, inside the closed line of noise.hpp. That line says who wrote it; every size and every
// field is checked here all the same, because the other player's program is not this one's. No sockets and no game here.
#pragma once

#include "ironnet/core/types.hpp"

#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace ironnet {

inline constexpr std::uint8_t kUnknown = 0xFF;
inline constexpr std::size_t kMaxPacket = 512, kMaxInputs = 48;

enum class Type : std::uint8_t { hello = 1, refuse, ping, pong, propose, accept, input, want_rematch, bye };
enum class Bye : std::uint8_t { left = 1, desync, lost, refused, mode };  // mode: somebody went where there is no online

struct Packet {
    Type type{};
    // hello
    bool host = false, heard = false;  // heard: the sender already knows the other
    Identity id;
    Capability cap;
    Terms terms;             // the host's; the guest's are only what it would like
    bool rollback = false;   // this player allows it
    std::uint8_t least = 0;  // frames of delay this player wants at least
    std::array<char, 60> name{};  // what this player wants to be called; net::clean_name() before showing it
    Decision plan{Method::delay, kUnknown, 0};           // the host's: how it would be played now; delay kUnknown, not known yet
    // ping (with cap: what this computer can do now), pong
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
