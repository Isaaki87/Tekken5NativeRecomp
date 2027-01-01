// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/transport/udp.hpp"

#include <algorithm>
#include <cstring>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mstcpip.h>
#include <iphlpapi.h>
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
using SOCKET = int;
#define WSAPoll poll
#define closesocket ::close
#define INVALID_SOCKET (-1)
#endif

namespace ironnet {
namespace {
#ifdef _WIN32
bool begin() { WSADATA w; return !WSAStartup(MAKEWORD(2, 2), &w); }
void finish() { WSACleanup(); }
#else
bool begin() { return true; }
void finish() {}
#endif

struct System {
    sockaddr_storage s{};
    socklen_t size = 0;
};
System system(const Address &a) {
    System out;
    if (a.is_six()) {
        auto *s = reinterpret_cast<sockaddr_in6 *>(&out.s);
        s->sin6_family = AF_INET6;
        s->sin6_port = htons(a.port);
        std::memcpy(&s->sin6_addr, a.six.data(), 16);
        out.size = sizeof *s;
    } else {
        auto *s = reinterpret_cast<sockaddr_in *>(&out.s);
        s->sin_family = AF_INET;
        s->sin_addr.s_addr = htonl(a.ip);
        s->sin_port = htons(a.port);
        out.size = sizeof *s;
    }
    return out;
}
Address ours(const sockaddr *s) {
    Address a;
    if (s->sa_family == AF_INET6) {
        const auto *v = reinterpret_cast<const sockaddr_in6 *>(s);
        std::memcpy(a.six.data(), &v->sin6_addr, 16);
        a.port = ntohs(v->sin6_port);
    } else {
        const auto *v = reinterpret_cast<const sockaddr_in *>(s);
        a.ip = ntohl(v->sin_addr.s_addr);
        a.port = ntohs(v->sin_port);
    }
    return a;
}
const char *raw(const void *p) { return static_cast<const char *>(p); }

void set_up(SOCKET s) {
#ifdef _WIN32
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
    // Windows otherwise answers the next reads with an error when the other side is not listening yet.
    BOOL off = FALSE;
    DWORD n = 0;
    WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof off, nullptr, 0, &n, nullptr, nullptr);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);
#endif
}
}

bool Udp::open(std::uint32_t ip, std::uint16_t port, std::string &error) {
    if (!started_ && !begin()) { error = "network"; return false; }
    started_ = true;
    if (socket_ != kNone) closesocket(static_cast<SOCKET>(socket_)), socket_ = kNone;
    const SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) { error = "network"; return false; }
    socket_ = static_cast<std::uintptr_t>(s);
    const int mine = 1;
#ifdef _WIN32
    setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, raw(&mine), sizeof mine);  // no other program listens here too
#endif
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, raw(&mine), sizeof mine);  // to ask a local network who is there
    Address at{ip, port};
    System a = system(at);
    if (bind(s, reinterpret_cast<const sockaddr *>(&a.s), a.size)) { error = "port"; return false; }
    set_up(s);
    if (!port) {
        a.size = sizeof a.s;
        if (!getsockname(s, reinterpret_cast<sockaddr *>(&a.s), &a.size)) port = ours(reinterpret_cast<const sockaddr *>(&a.s)).port;
    }
    // IPv6 beside it, with the same number if it is free. A computer without it plays the same.
    const SOCKET v = ::socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
    if (v == INVALID_SOCKET) return true;
    setsockopt(v, IPPROTO_IPV6, IPV6_V6ONLY, raw(&mine), sizeof mine);
#ifdef _WIN32
    setsockopt(v, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, raw(&mine), sizeof mine);
#endif
    for (const std::uint16_t p : {port, std::uint16_t{0}}) {
        sockaddr_in6 b{};
        b.sin6_family = AF_INET6;
        b.sin6_port = htons(p);
        if (ip >> 24 == 127) b.sin6_addr = in6addr_loopback;
        if (bind(v, reinterpret_cast<const sockaddr *>(&b), sizeof b)) continue;
        set_up(v);
        six_ = static_cast<std::uintptr_t>(v);
        return true;
    }
    closesocket(v);
    return true;
}

Udp::~Udp() {
    for (const std::uintptr_t s : {socket_, six_}) if (s != kNone) closesocket(static_cast<SOCKET>(s));
    if (started_) finish();
}

void Udp::room(int bytes) {
    for (const std::uintptr_t s : {socket_, six_}) if (s != kNone) for (const int o : {SO_RCVBUF, SO_SNDBUF}) setsockopt(static_cast<SOCKET>(s), SOL_SOCKET, o, raw(&bytes), sizeof bytes);
}

void Udp::send(const Address &to, std::span<const std::uint8_t> d) {
    const std::uintptr_t s = to.is_six() ? six_ : socket_;
    if (s == kNone || !to.port || (!to.ip && !to.is_six())) return;
    const System a = system(to);
#ifdef _WIN32
    sendto(static_cast<SOCKET>(s), raw(d.data()), static_cast<int>(d.size()), 0, reinterpret_cast<const sockaddr *>(&a.s), a.size);
#else
    (void)!sendto(static_cast<SOCKET>(s), d.data(), d.size(), 0, reinterpret_cast<const sockaddr *>(&a.s), a.size);
#endif
}

bool Udp::receive(std::vector<std::uint8_t> &d, Address &from) {
    d.resize(2048);
    turn_ = !turn_;  // neither of the two keeps the other waiting
    for (const std::uintptr_t s : {turn_ ? socket_ : six_, turn_ ? six_ : socket_}) {
        if (s == kNone) continue;
        sockaddr_storage a{};
        socklen_t n = sizeof a;
        const auto got = recvfrom(static_cast<SOCKET>(s), reinterpret_cast<char *>(d.data()), 2048, 0, reinterpret_cast<sockaddr *>(&a), &n);
        if (got < 0) continue;
        d.resize(static_cast<std::size_t>(got));
        from = ours(reinterpret_cast<const sockaddr *>(&a));
        return true;
    }
    d.clear();
    return false;
}

void Udp::wait(double ms) {
    pollfd p[2]{};
    unsigned n = 0;
    for (const std::uintptr_t s : {socket_, six_}) if (s != kNone) p[n].fd = static_cast<SOCKET>(s), p[n].events = POLLIN, ++n;
    if (n) WSAPoll(p, n, static_cast<int>(std::max(0.0, ms)));
}

Lookup::Lookup(const Address &four, const Address &six) { got_->four = four, got_->six = six, got_->state = 1; }

Lookup::Lookup(const std::string &host, std::uint16_t port) {
    std::uint32_t ip = 0;
    if (parse_ip(host, ip)) { got_->four = {ip, port}, got_->state = 1; return; }
    std::thread([host, port, to = got_] {
        if (!begin()) { to->state = 2; return; }
        addrinfo like{}, *all = nullptr;
        like.ai_family = AF_UNSPEC;
        like.ai_socktype = SOCK_DGRAM;
        if (!getaddrinfo(host.c_str(), nullptr, &like, &all))
            for (const addrinfo *i = all; i; i = i->ai_next) {
                if (i->ai_family != AF_INET && i->ai_family != AF_INET6) continue;
                Address a = ours(i->ai_addr), &mine = i->ai_family == AF_INET ? to->four : to->six;
                a.port = port;
                if (!mine.port && (a.ip || a.is_six())) mine = a;
            }
        if (all) freeaddrinfo(all);
        finish();
        to->state = to->four.port || to->six.port ? 1 : 2;
    }).detach();
}

namespace {
#ifdef _WIN32
template <typename F> bool each_address(int family, F &&f) {  // f(address, bits of its network, has a way out)
    ULONG size = 32768;
    std::vector<std::uint8_t> b;
    ULONG r = ERROR_BUFFER_OVERFLOW;
    for (int i = 0; i < 3 && r == ERROR_BUFFER_OVERFLOW; ++i) {
        b.resize(size);
        r = GetAdaptersAddresses(static_cast<ULONG>(family), GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_INCLUDE_GATEWAYS, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES *>(b.data()), &size);
    }
    if (r != NO_ERROR) return false;
    for (const auto *a = reinterpret_cast<const IP_ADAPTER_ADDRESSES *>(b.data()); a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        for (const auto *u = a->FirstUnicastAddress; u; u = u->Next) f(ours(u->Address.lpSockaddr), int(u->OnLinkPrefixLength), a->FirstGatewayAddress != nullptr);
    }
    return true;
}
#else
template <typename F> bool each_address(int family, F &&f) {
    ifaddrs *all = nullptr;
    if (getifaddrs(&all)) return false;
    for (const ifaddrs *i = all; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != family || !(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
        int bits = 0;
        if (family == AF_INET && i->ifa_netmask) bits = __builtin_popcount(reinterpret_cast<const sockaddr_in *>(i->ifa_netmask)->sin_addr.s_addr);
        f(ours(i->ifa_addr), bits, !(i->ifa_flags & IFF_POINTOPOINT));
    }
    freeifaddrs(all);
    return true;
}
#endif
template <typename F> void each_four(F &&f) {
    each_address(AF_INET, [&](const Address &a, int bits, bool out) { if (a.ip >> 16 != 0xA9FE) f(a.ip, bits, out); });  // 169.254: a network without configuration
}
}

std::vector<std::uint32_t> local_addresses() {
    std::vector<std::uint32_t> with, without;
    each_four([&](std::uint32_t ip, int, bool way_out) { (way_out ? with : without).push_back(ip); });
    with.insert(with.end(), without.begin(), without.end());
    return with;
}

bool own_address(const Address &a) {
    if (is_loopback(a)) return true;
    bool mine = false;
    each_address(a.is_six() ? AF_INET6 : AF_INET, [&](const Address &b, int, bool) { mine = mine || (a.ip == b.ip && a.six == b.six); });
    return mine;
}

std::vector<std::uint32_t> local_broadcasts() {
    std::vector<std::uint32_t> all;
    each_four([&](std::uint32_t ip, int bits, bool) {
        if (const std::uint32_t b = broadcast_of(ip, bits); b && std::find(all.begin(), all.end(), b) == all.end()) all.push_back(b);
    });
    return all;
}

}
