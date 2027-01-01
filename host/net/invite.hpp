// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The invitation: where the host can be reached and the secret of the room, in letters that can be read aloud.
// One byte of kind, one of edition and number of addresses, the port, the addresses, 16 random bytes and a check of 2; in Crockford's base 32.
// Whoever has it can enter that room, and can see the host's addresses. It is worth nothing once the room is closed.
#pragma once

#include "crypto.hpp"

namespace t5::net {

struct Address { std::uint32_t ip = 0; std::uint16_t port = 0; bool operator==(const Address &) const = default; };  // ip: a.b.c.d is a << 24 | ...

// What the addresses are. The other values are kept for what may come: a meeting server of the community, a relay.
enum class Way : std::uint8_t { direct = 1 };

struct Invite {
    Way way = Way::direct;
    std::uint8_t edition = 0;               // 1 PAL, 2 NTSC-U
    std::vector<Address> at;                // 1 to 4, all with the same port but the public one, which goes first when there is one
    std::array<std::uint8_t, 16> secret{};
    Block psk() const;
};
inline constexpr std::size_t kMaxAddresses = 4;

std::string write(const Invite &i);                          // XXXXX-XXXXX-...
bool read(const std::string &text, Invite &out, std::string &problem);  // spaces, hyphens, small letters, o for 0, i and l for 1: all accepted
std::string text(const Address &a);
bool parse_ip(const std::string &text, std::uint32_t &ip);
bool parse_address(const std::string &text, std::uint16_t port, Address &out);  // "1.2.3.4" or "1.2.3.4:5000"
bool is_private(std::uint32_t ip);                            // of a local network or a virtual one

}
