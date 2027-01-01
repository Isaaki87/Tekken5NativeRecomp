// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The session on a real line: the socket, the closed channel and a thread of its own, so that no packet waits for a frame to end.
// The game and the lobby only see this class. The other player is reached straight, by IPv4 or IPv6, and through the meeting server when that
// does not open: whoever carries the packets can neither read them nor change them, and nothing above notices.
#pragma once

#include "directory.hpp"
#include "noise.hpp"
#include "session.hpp"
#include "udp.hpp"

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

namespace t5::net {

double now_ms();

class Link {
public:
    explicit Link(std::unique_ptr<Wire> wire = std::make_unique<Udp>()) : wire_(std::move(wire)) {}
    ~Link();
    // bind: 127.0.0.1 keeps it inside this computer (local simulation).
    bool host(const Invite &room, const Settings &s, std::uint32_t bind, std::uint16_t port, std::string &error);
    // Before host(): the room answers whoever looks for one on this local network. Its secret only goes out if the card says it is open.
    void announce(const Card &c);
    bool join(const Invite &room, const Settings &s, std::uint32_t bind, std::string &error);
    // A quick match: looks on the local network and, with reach(), in a meeting server; tries whoever fits, and when the line is good the match
    // begins by itself. If it is not, it goes on with another. The first free of the ports is taken, or any.
    bool seek(const Settings &s, const Card &mine, const std::vector<Address> &everyone, std::uint32_t bind, const std::vector<std::uint16_t> &ports, std::string &error);
    // Before host(), join() or seek(): also through a meeting server.
    void reach(const ServerLine &server, const KeyPair &me, const Report &wish) { reach(Lookup(server.host, server.port), server.key, me, wish); }
    void reach(const Lookup &where, const Block &key, const KeyPair &me, const Report &wish);
    // Before host(): who enters plays as soon as the line is known, and if it does not come to that the room goes on open.
    void keep() { keep_ = true; }

    // The session, held while the object lives.
    class Hold {
    public:
        explicit Hold(Link &l) : l_(l), lock_(l.m_) {}
        Session &operator*() { return *l_.session_; }
        Session *operator->() { return l_.session_.get(); }
        void wait(double ms) { l_.news_.wait_for(lock_, std::chrono::duration<double, std::milli>(ms)); }  // lets the line work until something is new

    private:
        Link &l_;
        std::unique_lock<std::mutex> lock_;
    };
    Hold hold() { return Hold(*this); }

    // Whether the other is in this computer or this local network; with the session held.
    bool local_peer(const Hold &) const { return is_private(peer_); }
    bool relayed(const Hold &) const { return is_carried(peer_); }  // through the server
    bool same_computer(const Hold &) const;  // loopback, or one of this PC's own addresses
    bool connected() const { return connected_; }  // the other has proved it has the invitation
    Address peer() const;
    // Of the meetings, with the session held.
    int turn(const Hold &) const { return turn_; }        // grows when somebody has gone and the looking or the waiting begins again
    bool trying(const Hold &) const { return trying_; }
    const DirectoryClient *directory(const Hold &) const { return dir_.get(); }
    const Secret &secret(const Hold &) const { return room_.secret; }
    struct Counters { std::uint64_t sent = 0, received = 0, bytes = 0, rejected = 0; };
    Counters counters() const;
    void stop();  // after the last word of the session has been sent

private:
    bool start(const Invite &room, const Settings &s, std::uint32_t bind, std::uint16_t port, std::string &error);
    void run();
    void packet(const Bytes &d, const Address &from);
    void knock(double now);
    void answer(const Bytes &d, const Address &from);
    void send(std::uint8_t kind, View body, const Address &to);
    bool ring(std::string *error = nullptr);
    void fresh(bool host, const Secret &secret);
    void directory(double now);
    void chance(double now);
    void attempt(double now, bool host, const Secret &secret, const std::vector<Address> &at, std::uint32_t token, std::uint64_t who);

    mutable std::mutex m_;
    std::condition_variable news_;
    std::thread thread_;
    bool end_ = false, host_ = false;
    std::atomic<bool> connected_{false};
    std::unique_ptr<Wire> wire_;
    Invite room_;
    Block psk_{};
    std::unique_ptr<Session> session_;
    Channel channel_;
    bool open_ = false;  // there is a channel; connected_: and something genuine has come through it
    Address peer_;
    std::optional<Handshake> knocking_;
    Bytes knock_, heard_, answer_;  // the guest's first message; the host's: the one it answered, and the answer
    double knocked_ = -1e9;
    Counters count_;
    std::optional<Card> card_;
    std::uint64_t who_ = 0;
    Quota quota_;
    // meetings
    Settings set_;
    bool keep_ = false, seek_ = false, trying_ = false, started_ = false, entering_ = false;
    int turn_ = 0;
    Secret mine_{};                 // of who seeks: for those of this network
    std::unique_ptr<Nearby> near_;
    std::unique_ptr<DirectoryClient> dir_;
    Place wished_ = Place::closed;  // what the meeting server says of the room while there is nobody in it
    std::uint32_t token_ = 0;
    std::uint64_t tried_ = 0;
    double seeking_since_ = -1, since_ = 0, punched_ = -1e9, connected_at_ = -1;
    Address relay_;                 // who carries: the meeting server
    std::vector<std::uint64_t> passes_;  // the host may have several at the door
    double ring_since_ = 0;
    void allow(const Meeting &m);
    void more(double now, const Meeting &m);
    void carry(Carry kind, std::uint64_t pass, View body);
    struct Door { Address at; double until; std::uint32_t token; };
    std::vector<Door> doors_;       // where somebody is going to knock from: writing there first opens the way in this router
    struct Avoid { std::uint64_t who; double until; };
    std::vector<Avoid> avoid_;
};

// What a router understands of this (UPnP): asks it to send a port here, and for its public address. Only when the player wants it.
struct RouterPort {
    bool ok = false;
    std::uint32_t public_ip = 0;
    std::uint16_t port = 0;
    void close();
};
RouterPort open_router_port(std::uint32_t local_ip, std::uint16_t port);

}
