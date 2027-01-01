// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The invitation: where the host can be reached and the secret of the room, in letters that can be read aloud.
// One byte of kind, one of edition and number of addresses, the port, the addresses, 16 random bytes and a check of 2; in Crockford's base 32.
// Whoever has it can enter that room, and can see the host's addresses. It is worth nothing once the room is closed.
#pragma once

#include "crypto.hpp"

namespace t5::net {

struct Address {
    std::uint32_t ip = 0;  // IPv4, a.b.c.d is a << 24 | ...; 0: it is an IPv6 one
    std::uint16_t port = 0;
    std::array<std::uint8_t, 16> six{};
    bool operator==(const Address &) const = default;
    bool is_six() const { return !ip && six != std::array<std::uint8_t, 16>{}; }
    // What stands for "whoever is there": an IPv4 address whole; of IPv6 the first 64 bits, because one home has all the rest for itself.
    std::uint64_t network() const {
        if (ip) return ip;
        std::uint64_t v = 0;
        for (std::size_t i = 0; i < 8; ++i) v = v << 8 | six[i];
        return v | 1ull << 63;
    }
};

// direct: the addresses are written in it. The other two say which meeting server knows where the room is, so they carry no address of
// anybody: meeting, for a private room, with a secret the server never sees; listed, for a room of its public list, which has none.
enum class Way : std::uint8_t { direct = 1, meeting = 2, listed = 3 };

struct Invite {
    Way way = Way::direct;
    std::uint8_t edition = 0;               // 1 PAL, 2 NTSC-U
    std::vector<Address> at;                // 1 to 4, all with the same port but the public one, which goes first when there is one
    std::array<std::uint8_t, 16> secret{};
    std::uint32_t server = 0;               // meeting, listed: the beginning of the hash of the server's key
    std::uint64_t room = 0;                 // listed; in the others it comes from the secret: see room_of()
    Block psk() const;
};
using Secret = std::array<std::uint8_t, 16>;
std::uint64_t room_of(const Secret &secret);  // what a room is called in a meeting server; the secret cannot be had from it, and never 0

inline constexpr std::size_t kMaxAddresses = 4;

std::string letters(View v);                                  // Crockford's base 32, whole
bool from_letters(const std::string &text, std::size_t most, Bytes &out);  // spaces, hyphens, small letters, o for 0, i and l for 1: all accepted
std::string write(const Invite &i);                          // XXXXX-XXXXX-...
bool read(const std::string &text, Invite &out, std::string &problem);
std::string text(const Address &a);
bool parse_ip(const std::string &text, std::uint32_t &ip);
bool parse_address(const std::string &text, std::uint16_t port, Address &out);  // "1.2.3.4" or "1.2.3.4:5000"
bool is_private(std::uint32_t ip);                            // of a local network or a virtual one
bool is_private(const Address &a);
bool is_loopback(const Address &a);
bool is_public_six(const std::array<std::uint8_t, 16> &a);    // one that exists on the whole Internet: 2000::/3, without the documentation's and the tunnels'

}
