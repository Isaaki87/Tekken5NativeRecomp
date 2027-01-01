// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet Directory: the meeting server. Anybody can have one. It keeps in memory, and only while they are there, who is connected, the public
// rooms and who wants a quick match; it writes nothing of anybody anywhere. It carries a match only when its players have no straight way, without being
// able to read it. ironnet/directory.hpp says how it is spoken to.
//
// Everything that arrives comes from strangers. What each one can cost is limited before it costs anything: nothing is kept of who has not
// proved its address, and there is a most for each address, for each player and for the whole. No sockets and no clock in here.
#pragma once

#include "ironnet/directory/directory.hpp"

#include <cstring>
#include <functional>
#include <memory>
#include <unordered_map>

namespace ironnet {

struct Limits {
    std::size_t clients = 2000;
    int per_address = 8;             // players behind one public address
    int per_player = 4;              // connections with the same key: two editions, and the list
    double calls_each = 1, calls_burst = 16;  // handshakes a second of each address
    double calls_all = 300;          // and of everybody
    double talk_each = 5, talk_burst = 20;    // reports a second of each player
    std::size_t relays = 200;        // matches carried at once; 0: none
    int relays_each = 8;             // of each public address
    double relay_total = 6.25e6;     // bytes a second going out, of all of them: 50 Mbit/s
    double relay_packets = 300, relay_bytes = 40000;  // a second, of each side: twice what a match needs
    std::vector<std::uint8_t> titles; // the games it is for (Title, in core/types.hpp); empty: any
    std::vector<std::string> words;  // nicknames with any of these are not shown
};

class DirectoryServer {
public:
    using Send = std::function<void(const Address &, const Bytes &)>;
    DirectoryServer(const KeyPair &me, const Limits &limits, Send send);
    void receive(double now, View d, const Address &from);
    void tick(double now);  // every few hundredths of a second

    struct Stats { std::size_t clients = 0, players = 0, rooms = 0, seeking = 0; std::vector<std::pair<std::uint8_t, std::size_t>> titles; std::size_t relays = 0; std::uint64_t carried = 0, carried_bytes = 0, refused = 0; std::uint64_t packets = 0, dropped = 0, calls = 0, limited = 0, meetings = 0, played = 0, failed = 0; };
    Stats stats() const;

private:
    struct Bucket { double left = 0, at = 0; };
    struct Player {
        std::uint64_t id = 0, ticket = 0;
        Address at, also;         // also: the one of the other kind, once it has shown that it is there
        double also_at = -1e9;
        Block key{};
        std::uint32_t mark = 0;
        Channel line;
        Report is;
        double since = 0, heard = 0, talk = 0, talked = 0;
        double seeking = -1;      // since when it wants a quick match
        double wait_until = 0;    // after several failed meetings
        int fails = 0;
        Standing standing = Standing::fine;
        double entered = -1e9;    // last time it was let into a room
        std::uint64_t entered_room = 0;
        struct Avoid { std::uint64_t who; double until; };
        std::vector<Avoid> avoid;
        bool spoken = false;      // it has said what it wants
    };
    struct Met { std::uint32_t token; std::uint64_t a, b; Secret secret; double at; double told = -1e9; bool quick; std::uint64_t pass[2] = {}; };  // a: the host

    struct Side { Address at; Bucket packets, bytes; double heard = -1e9; };
    struct Relay { std::uint64_t pass[2]; Side side[2]; double made = 0; bool active = false; std::uint64_t net[2] = {}; };

    std::uint64_t place(const Address &a) const { const auto i = where_.find(a); return i == where_.end() ? 0 : i->second; }
    void path(double now, View body, const Address &from);
    void carry(double now, View d, const Address &from);
    bool can_carry() const { return relays_on_ < limits_.relays; }
    void drop(std::uint64_t id);
    std::array<std::uint8_t, 16> cookie(double when, const Address &from, View greeting) const;
    void call(double now, View body, const Address &from);
    void talk(double now, Player &p, const Report &r);
    void answer(double now, Player &p);
    void list(Player &p, News &n);
    void say(Player &p, const News &n);
    void no(const Address &to, View greeting, std::uint8_t why);
    void tell(double now, Met &m);
    bool meet(double now, Player &host, Player &guest, const Secret &secret, bool quick);
    void ended(double now, Player &p, std::uint32_t token, How how);
    void pair(double now);
    void forget(std::uint64_t who);
    bool take(Bucket &b, double now, double each, double burst);
    Player *find(std::uint64_t who) { const auto i = players_.find(who); return i == players_.end() ? nullptr : i->second.get(); }
    bool met(std::uint64_t who) const;
    std::string shown(const std::string &name) const;

    struct Mix { std::uint64_t salt; std::size_t operator()(std::uint64_t v) const { v = (v ^ salt) * 0x9E3779B97F4A7C15ull; return v ^ v >> 32; }
        std::size_t operator()(const Address &a) const {
            std::uint64_t x[2];
            std::memcpy(x, a.six.data(), 16);
            std::uint64_t h = (static_cast<std::uint64_t>(a.ip) << 16 | a.port) ^ salt;
            for (const std::uint64_t v : x) h = (h ^ h >> 29 ^ v) * 0x9E3779B97F4A7C15ull;
            return h ^ h >> 32;
        } };
    KeyPair me_;
    Limits limits_;
    Send send_;
    Block secret_{};
    std::uint64_t salt_ = 0;
    std::unordered_map<std::uint64_t, std::unique_ptr<Player>, Mix> players_;
    std::unordered_map<Address, std::uint64_t, Mix> where_;        // whose an address is
    std::uint64_t last_ = 0;
    std::unordered_map<std::uint64_t, std::uint64_t, Mix> tickets_;
    std::unordered_map<std::uint64_t, Relay, Mix> relays_;
    std::unordered_map<std::uint64_t, std::uint64_t, Mix> passes_;  // pass, which relay << 1 | side
    std::unordered_map<std::uint64_t, int, Mix> relays_of_;         // active ones of each network
    std::size_t relays_on_ = 0;
    Bucket relay_all_;
    std::unordered_map<std::uint64_t, std::uint64_t, Mix> rooms_;  // name of a room, whose it is
    std::unordered_map<std::uint64_t, int, Mix> by_address_;
    std::vector<Met> mets_;
    std::vector<Bucket> buckets_;  // by address; two that share one share its limit, and it never grows
    Bucket all_;
    double paired_ = -1e9, counted_ = -1e9;
    struct Crowd { std::uint16_t online = 0, seeking = 0; };
    std::array<Crowd, 256> crowd_{};  // of each game: nobody is told of players it cannot play with
    std::vector<Player *> order_;  // public rooms, for the lists; made again each second
    double ordered_ = -1e9;
    Stats stats_;
};

}
