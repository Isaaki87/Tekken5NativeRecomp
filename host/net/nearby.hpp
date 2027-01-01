// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Who else is on this local network: open rooms and players looking for one. Whoever looks asks the whole network every second and a half
// and says who it is; rooms and the others who look answer it alone. There is no server and nothing leaves the local network.
//
// An open room gives its secret to whoever asks: that is what "open" means, and it is why a code is not needed. The match itself is still
// closed with keys of its own (noise.hpp), so having listened to this does not let anyone read it. A private room only says that it is there.
// Everything that arrives comes from strangers: sizes are fixed, texts are cleaned and the lists have an end.
#pragma once

#include "protocol.hpp"
#include "udp.hpp"

#include <functional>
#include <string>

namespace t5::net {

inline constexpr std::uint8_t kAsk = 4, kHere = 5;  // kinds of packet, after those of link.cpp
inline constexpr int kLookers = 3;                  // how many can look from one computer: the ports after the rooms' one

enum class Place : std::uint8_t { open, closed, full, playing, player, seeking };  // closed: with an invitation. player: no room, looking for one. seeking: wants a quick match now

struct Card {
    Place place = Place::player;
    Identity id;
    std::uint8_t wide = 0;
    std::array<std::uint8_t, 16> secret{};  // only of who lets anybody in: an open room, or one that seeks
    std::string version, name;
};

// What a stranger wrote, fit for the screen: whole UTF-8 without control, direction or private characters, at most 20 of them.
std::string clean_name(const std::string &s);
std::string clean_version(const std::string &s);

struct Notice {
    std::uint8_t kind = kAsk;
    std::uint64_t who = 0;    // of this run of the program, by chance
    std::uint32_t stamp = 0;  // of who asks; comes back in the answer
    Card card;
};
inline constexpr std::size_t kNoticeSize = 156;  // the question as long as the answer: nobody gets more than they send
Bytes encode(const Notice &n);
bool decode(View d, Notice &n);

// Answers at most so many a second, whoever asks.
class Quota {
public:
    bool take(double now) {
        if (now - at_ >= 1000) at_ = now, left_ = 60;
        return left_ > 0 && left_-- > 0;
    }
private:
    double at_ = -1e9;
    int left_ = 0;
};

struct Found {
    std::uint64_t who = 0;
    Address at;
    Card card;
    double ping = -1;      // milliseconds; below 0, not known yet
    double heard = 0;
    std::array<double, 5> times{};
    unsigned asked = 0;
};

// No sockets and no clock here, like session.hpp: a test gives it both.
class Nearby {
public:
    using Send = std::function<void(const Address &, const Bytes &)>;
    Nearby(std::uint64_t who, Card mine, std::vector<Address> everyone, Send send) : who_(who), mine_(std::move(mine)), everyone_(std::move(everyone)), send_(std::move(send)) {}
    void tick(double now);
    void receive(double now, View d, const Address &from);
    std::uint64_t who() const { return who_; }
    const std::vector<Found> &found() const { return found_; }  // in the order they appeared
    std::uint64_t dropped() const { return dropped_; }

private:
    static constexpr double kEvery = 1500, kForget = 6500;
    static constexpr std::size_t kMost = 32;
    std::uint64_t who_;
    Card mine_;
    std::vector<Address> everyone_;  // where the question goes
    Send send_;
    std::vector<Found> found_;
    Quota quota_;
    double asked_ = -1e9;
    std::uint64_t dropped_ = 0;
};

}
