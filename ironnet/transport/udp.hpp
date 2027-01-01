// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// UDP, for the line between the players and for the meeting server: one port of this computer, in IPv4 and, where there is, in IPv6.
// Windows and Linux.
#pragma once

#include "ironnet/transport/address.hpp"
#include "ironnet/transport/crypto.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace ironnet {

// What a Link writes to and reads from. A test puts a network of its own, with its routers, in the place of the real one.
class Wire {
public:
    virtual ~Wire() = default;
    virtual bool open(std::uint32_t ip, std::uint16_t port, std::string &error) = 0;
    virtual void send(const Address &to, std::span<const std::uint8_t> data) = 0;
    virtual bool receive(std::vector<std::uint8_t> &data, Address &from) = 0;
    virtual void wait(double ms) = 0;
};

class Udp : public Wire {
public:
    Udp() = default;
    ~Udp() override;
    Udp(const Udp &) = delete;
    Udp &operator=(const Udp &) = delete;
    // ip: 0 for every address of this computer, 127.0.0.1 to never leave it. port 0: any that is free. Without IPv6 it does as well.
    bool open(std::uint32_t ip, std::uint16_t port, std::string &error) override;  // error: one word
    void send(const Address &to, std::span<const std::uint8_t> data) override;
    bool receive(std::vector<std::uint8_t> &data, Address &from) override;  // false: nothing waiting
    void room(int bytes);                                          // for what arrives while nobody looks
    void wait(double ms) override;                                 // until something arrives, at most that long
    bool has_six() const { return six_ != kNone; }

private:
    static constexpr std::uintptr_t kNone = ~std::uintptr_t{0};
    std::uintptr_t socket_ = kNone, six_ = kNone;
    bool started_ = false, turn_ = false;
};

// The addresses of a name, asked to the system in a thread of its own: without a line that can take many seconds.
class Lookup {
public:
    explicit Lookup(const std::string &host, std::uint16_t port);
    Lookup(const Address &four, const Address &six);  // already known
    bool done() const { return got_->state != 0; }
    bool failed() const { return got_->state == 2; }
    Address four() const { return got_->four; }  // port 0: it has none
    Address six() const { return got_->six; }

private:
    struct Got { std::atomic<int> state{0}; Address four, six; };
    std::shared_ptr<Got> got_ = std::make_shared<Got>();
};

// The addresses of this computer another one could reach, the network with a way out first; virtual networks (a VPN between friends) too.
std::vector<std::uint32_t> local_addresses();
bool own_address(const Address &a);  // of this computer, in either kind
// What reaches everybody on each of those networks. Its own address and the bits of the network it is in.
std::vector<std::uint32_t> local_broadcasts();
constexpr std::uint32_t broadcast_of(std::uint32_t ip, int bits) { return bits < 1 || bits > 30 ? 0 : ip | (0xFFFFFFFFu >> bits); }  // 0: nobody else is in it

}
