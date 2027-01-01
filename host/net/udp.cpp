// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "udp.hpp"

#include <algorithm>
#include <thread>

#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mstcpip.h>
#include <iphlpapi.h>
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

namespace t5::net {
namespace {
sockaddr_in system(const Address &a) {
    sockaddr_in s{};
    s.sin_family = AF_INET;
    s.sin_addr.s_addr = htonl(a.ip);
    s.sin_port = htons(a.port);
    return s;
}
}

bool Udp::open(std::uint32_t ip, std::uint16_t port, std::string &error) {
    WSADATA w;
    if (WSAStartup(MAKEWORD(2, 2), &w)) { error = "network"; return false; }
    started_ = true;
    const SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) { error = "network"; return false; }
    socket_ = s;
    const BOOL mine = TRUE;
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char *>(&mine), sizeof mine);  // no other program listens here too
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char *>(&mine), sizeof mine);  // to ask a local network who is there
    const sockaddr_in a = system({ip, port});
    if (bind(s, reinterpret_cast<const sockaddr *>(&a), sizeof a)) { error = "port"; return false; }
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
    // Windows otherwise answers the next reads with an error when the other side is not listening yet.
    BOOL off = FALSE;
    DWORD n = 0;
    WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof off, nullptr, 0, &n, nullptr, nullptr);
    return true;
}

Udp::~Udp() {
    if (socket_ != ~std::uintptr_t{0}) closesocket(static_cast<SOCKET>(socket_));
    if (started_) WSACleanup();
}

void Udp::room(int bytes) { setsockopt(static_cast<SOCKET>(socket_), SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char *>(&bytes), sizeof bytes); }

void Udp::send(const Address &to, std::span<const std::uint8_t> d) {
    const sockaddr_in a = system(to);
    sendto(static_cast<SOCKET>(socket_), reinterpret_cast<const char *>(d.data()), static_cast<int>(d.size()), 0, reinterpret_cast<const sockaddr *>(&a), sizeof a);
}

bool Udp::receive(std::vector<std::uint8_t> &d, Address &from) {
    d.resize(2048);
    sockaddr_in a{};
    int n = sizeof a;
    const int got = recvfrom(static_cast<SOCKET>(socket_), reinterpret_cast<char *>(d.data()), static_cast<int>(d.size()), 0, reinterpret_cast<sockaddr *>(&a), &n);
    if (got < 0) { d.clear(); return false; }
    d.resize(static_cast<std::size_t>(got));
    from = {ntohl(a.sin_addr.s_addr), ntohs(a.sin_port)};
    return true;
}

void Udp::wait(double ms) {
    fd_set r;
    FD_ZERO(&r);
    FD_SET(static_cast<SOCKET>(socket_), &r);
    timeval t{0, static_cast<long>(std::max(0.0, ms) * 1000)};
    select(0, &r, nullptr, nullptr, &t);
}

Lookup::Lookup(const std::string &host, std::uint16_t port) : port_(port) {
    std::uint32_t ip = 0;
    if (parse_ip(host, ip)) { *ip_ = ip; return; }
    std::thread([host, to = ip_] {
        WSADATA w;
        std::uint64_t got = ~0ull;
        if (!WSAStartup(MAKEWORD(2, 2), &w)) {
            addrinfo like{}, *all = nullptr;
            like.ai_family = AF_INET;
            if (!getaddrinfo(host.c_str(), nullptr, &like, &all) && all) got = ntohl(reinterpret_cast<const sockaddr_in *>(all->ai_addr)->sin_addr.s_addr);
            if (all) freeaddrinfo(all);
            WSACleanup();
        }
        *to = got ? got : ~0ull;
    }).detach();
}

namespace {
template <typename F> bool each_address(F &&f) {  // f(ip, bits of its network, has a way out)
    ULONG size = 32768;
    std::vector<std::uint8_t> b;
    ULONG r = ERROR_BUFFER_OVERFLOW;
    for (int i = 0; i < 3 && r == ERROR_BUFFER_OVERFLOW; ++i) {
        b.resize(size);
        r = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_INCLUDE_GATEWAYS, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES *>(b.data()), &size);
    }
    if (r != NO_ERROR) return false;
    for (const auto *a = reinterpret_cast<const IP_ADAPTER_ADDRESSES *>(b.data()); a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        for (const auto *u = a->FirstUnicastAddress; u; u = u->Next) {
            const std::uint32_t ip = ntohl(reinterpret_cast<const sockaddr_in *>(u->Address.lpSockaddr)->sin_addr.s_addr);
            if (ip >> 16 != 0xA9FE) f(ip, int(u->OnLinkPrefixLength), a->FirstGatewayAddress != nullptr);  // 169.254: a network without configuration
        }
    }
    return true;
}
}

std::vector<std::uint32_t> local_addresses() {
    std::vector<std::uint32_t> with, without;
    each_address([&](std::uint32_t ip, int, bool way_out) { (way_out ? with : without).push_back(ip); });
    with.insert(with.end(), without.begin(), without.end());
    return with;
}

std::vector<std::uint32_t> local_broadcasts() {
    std::vector<std::uint32_t> all;
    each_address([&](std::uint32_t ip, int bits, bool) {
        if (const std::uint32_t b = broadcast_of(ip, bits); b && std::find(all.begin(), all.end(), b) == all.end()) all.push_back(b);
    });
    return all;
}

}
