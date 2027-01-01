// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet Directory: how a player and a meeting server talk. The server (server/) knows which rooms are open and who wants a quick match, and
// tells two players how to reach each other. Nothing of a match goes through it: if it disappears, the matches go on.
//
// One UDP packet each way, from the same port the match will use, so that the server sees the address the other player has to write to.
// - Before anything, the server gives back a cookie: who lies about its address never sees it, and costs the server neither memory nor keys.
// - Then a handshake (Noise IK): the player knows the server's key beforehand, so nobody can pass for it, and proves its own, which is what
//   makes a nickname be of the same person twice. There are no accounts: that key is made by each player's computer.
// - From there the player says each second, whole, what it wants, and the server answers with what there is. Any packet can be lost.
// No sockets and no clock here, like session.hpp.
#pragma once

#include "nearby.hpp"
#include "noise.hpp"

#include <functional>
#include <optional>
#include <string>

namespace t5::net {

inline constexpr std::uint16_t kDirectoryPort = 5310;
inline constexpr std::uint8_t kDirectoryVersion = 1;
inline constexpr std::size_t kCallSize = 4 + 1 + 16 + KnownHandshake::kFirst;  // head, version, cookie, handshake
inline constexpr std::size_t kMaxListed = 8;  // rooms in a packet
inline constexpr std::size_t kMaxPages = 4;
inline const std::string kDirectoryPrologue = "T5D IronNet Directory 1";
enum class Dir : std::uint8_t { call = 1, cookie, answer, talk, no };  // kinds of packet; talk goes both ways

// Where a meeting server is and who it is: "host:port/KEY". Whoever has one gives this line to the players.
struct ServerLine { std::string host; std::uint16_t port = kDirectoryPort; Block key{}; };
std::string write(const ServerLine &s);
bool read(const std::string &text, ServerLine &out);
std::uint32_t server_mark(const Block &key);
// What goes after a nickname to tell two players with the same one apart: 30 bits of the player's key.
std::uint32_t player_mark(const Block &key);
std::string mark_text(std::uint32_t mark);  // "4KQ-2MF"

enum class Want : std::uint8_t { look = 0, room, quick, enter, leave };
enum class How : std::uint8_t { none = 0, playing, no_connection, poor, busy };  // how a meeting ended

struct Report {
    std::uint32_t seq = 0;
    std::uint16_t ping = 0;  // to the server, milliseconds
    Want want = Want::look;
    Identity id;
    Place place = Place::closed;  // room
    Secret secret{};              // room: only if it is open
    std::uint64_t room = 0;       // room: its own; enter: the one it wants
    std::uint32_t met = 0;        // the last meeting, and how it ended
    How how = How::none;
    std::vector<Address> local;   // at most 3: only told to who comes from the same public address
    std::string version, name;
};

// Somebody to play with.
struct Meeting {
    std::uint32_t token = 0;
    bool host = false;        // what this player has to be
    Secret secret{};          // zeros: the one of the invitation
    std::vector<Address> at;  // at most 4
    std::uint32_t mark = 0;
    std::string name;
};
struct Listed {
    std::uint64_t room = 0;
    std::uint8_t edition = 0;
    Refusal match = Refusal::none;
    std::uint16_t ping = 0;   // at most, more or less: what both take to the server
    std::uint32_t mark = 0;
    std::string version, name;
};
enum class Standing : std::uint8_t { fine = 0, no_room, taken, wait };  // enter: there is no such room. room: another has that name. wait: too many failed attempts
struct News {
    std::uint32_t seq = 0;    // of the report it answers; 0: nobody asked
    Standing standing = Standing::fine;
    std::uint16_t online = 0, seeking = 0;
    std::uint8_t page = 0, pages = 0;
    std::optional<Meeting> meeting;
    std::vector<Listed> rooms;
};
Bytes encode(const Report &r);
bool decode(View d, Report &r);
Bytes encode(const News &n);
bool decode(View d, News &n);

class DirectoryClient {
public:
    using Send = std::function<void(const Address &, const Bytes &)>;
    enum class State { calling, in, refused, unreachable };  // refused: it is there and says no (full, or another version of it)
    DirectoryClient(Lookup where, const Block &server, const KeyPair &me, Send send) : where_(std::move(where)), server_(server), me_(me), send_(std::move(send)) {}
    void tick(double now);
    bool receive(double now, View d, const Address &from);  // false: not for this
    Report wish;                        // what is said each second
    void hurry() { said_ = -1e9; }      // the wish has changed
    void leave();                       // the last word
    void ended(std::uint32_t token, How how) { wish.met = token, wish.how = how, hurry(); }
    std::optional<Meeting> meet();      // each one is given once
    State state() const { return state_; }
    std::uint8_t refusal() const { return refusal_; }
    Standing standing() const { return standing_; }
    const std::vector<Listed> &rooms() const { return rooms_; }
    int online() const { return online_; }
    int seeking() const { return seeking_; }
    std::uint32_t server() const { return server_mark(server_); }

private:
    static constexpr double kEvery = 1000, kSilence = 7000;
    void call(double now);
    void say(double now);
    Lookup where_;
    Block server_;
    KeyPair me_;
    Send send_;
    State state_ = State::calling;
    std::uint8_t refusal_ = 0;
    std::optional<KnownHandshake> calling_;
    Bytes first_;
    std::array<std::uint8_t, 16> cookie_{};
    Channel channel_;
    double called_ = -1e9, since_ = -1, every_ = 400, said_ = -1e9, heard_ = 0;
    std::array<double, 16> at_{};       // when each report left, by its number
    std::array<double, 8> times_{};
    unsigned answers_ = 0;
    Standing standing_ = Standing::fine;
    int online_ = 0, seeking_ = 0;
    std::vector<Listed> rooms_, next_;
    std::uint32_t listing_ = 0;
    std::vector<Meeting> waiting_;
    std::array<std::uint32_t, 16> met_{};
    std::size_t mets_ = 0;
};

}
