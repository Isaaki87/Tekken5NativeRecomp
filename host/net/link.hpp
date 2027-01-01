// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The session on a real line: the socket, the closed channel and a thread of its own, so that no packet waits for a frame to end.
// The game and the lobby only see this class. Another way of reaching the other player (a relay, a meeting server of the community) would
// take the place of Udp here, and nothing above would change: whoever carries the packets can neither read them nor change them.
#pragma once

#include "nearby.hpp"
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
    ~Link();
    // bind: 127.0.0.1 keeps it inside this computer (local simulation).
    bool host(const Invite &room, const Settings &s, std::uint32_t bind, std::uint16_t port, std::string &error);
    // Before host(): the room answers whoever looks for one on this local network. Its secret only goes out if the card says it is open.
    void announce(const Card &c);
    bool join(const Invite &room, const Settings &s, std::uint32_t bind, std::string &error);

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
    bool local_peer(const Hold &) const { return is_private(peer_.ip); }
    bool same_computer(const Hold &) const;  // loopback, or one of this PC's own addresses
    bool connected() const { return connected_; }  // the other has proved it has the invitation
    Address peer() const;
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

    mutable std::mutex m_;
    std::condition_variable news_;
    std::thread thread_;
    bool end_ = false, host_ = false;
    std::atomic<bool> connected_{false};
    Udp udp_;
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
