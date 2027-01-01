// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// One UDP socket, straight to the other player: no server in between. IPv4.
#pragma once

#include "invite.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace t5::net {

class Udp {
public:
    Udp() = default;
    ~Udp();
    Udp(const Udp &) = delete;
    Udp &operator=(const Udp &) = delete;
    // ip: 0 for every address of this computer, 127.0.0.1 to never leave it. port 0: any that is free.
    bool open(std::uint32_t ip, std::uint16_t port, std::string &error);  // error: one word
    void send(const Address &to, std::span<const std::uint8_t> data);
    bool receive(std::vector<std::uint8_t> &data, Address &from);  // false: nothing waiting
    void room(int bytes);                                          // for what arrives while nobody looks
    void wait(double ms);                                          // until something arrives, at most that long

private:
    std::uintptr_t socket_ = ~std::uintptr_t{0};
    bool started_ = false;
};

// An address by its name, asked to Windows in a thread of its own: without a line that can take many seconds.
class Lookup {
public:
    explicit Lookup(const std::string &host, std::uint16_t port);
    bool failed() const { return *ip_ == ~0ull; }
    bool done() const { return *ip_ != 0; }
    Address address() const { return {static_cast<std::uint32_t>(*ip_), port_}; }

private:
    std::shared_ptr<std::atomic<std::uint64_t>> ip_ = std::make_shared<std::atomic<std::uint64_t>>(0);
    std::uint16_t port_;
};

// The addresses of this computer another one could reach, the network with a way out first; virtual networks (a VPN between friends) too.
std::vector<std::uint32_t> local_addresses();
// What reaches everybody on each of those networks. Its own address and the bits of the network it is in.
std::vector<std::uint32_t> local_broadcasts();
constexpr std::uint32_t broadcast_of(std::uint32_t ip, int bits) { return bits < 1 || bits > 30 ? 0 : ip | (0xFFFFFFFFu >> bits); }  // 0: nobody else is in it

}
