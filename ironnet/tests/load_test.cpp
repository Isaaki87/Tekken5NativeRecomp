// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// What a meeting server costs: many true clients against a true ironnet-directory on this same computer (Linux: 127.x.y.z are all of it).
//   load_test LINE PID PLAYERS CARRIED SECONDS     PLAYERS connected, looking at the list; and CARRIED more whose matches the server carries
// It needs --per-address, --relays and --relay-mbit well above their usual numbers.
#include "ironnet/directory/directory.hpp"
#include "ironnet/transport/udp.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <thread>

#include <unistd.h>

using namespace ironnet;
static double now_ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
struct Cost { double cpu = 0, mb = 0; };
static Cost cost(const std::string &pid) {
    Cost c;
    std::ifstream f("/proc/" + pid + "/stat");
    std::string t;
    for (int i = 1; f >> t; ++i) { if (i == 14 || i == 15) c.cpu += std::stod(t) / static_cast<double>(sysconf(_SC_CLK_TCK)); if (i == 24) c.mb = std::stod(t) * static_cast<double>(sysconf(_SC_PAGESIZE)) / 1048576; }
    return c;
}
struct One {
    Udp u;
    KeyPair k;
    std::unique_ptr<DirectoryClient> c;
    std::uint64_t pass = 0;
    Address server;
    double next = 0;
};
int main(int n, char **a) {
    ServerLine line;
    if (n != 6 || !read(a[1], line)) return 2;
    const std::size_t idle = std::strtoul(a[3], nullptr, 10), carried = std::strtoul(a[4], nullptr, 10), all = idle + carried;
    const double seconds = std::atof(a[5]);
    std::vector<std::unique_ptr<One>> p;
    std::atomic<std::uint64_t> in{0}, out{0}, in_bytes{0}, out_bytes{0}, late{0};
    for (std::size_t i = 0; i < all; ++i) {
        p.push_back(std::make_unique<One>());
        One &o = *p.back();
        std::string why;
        if (!o.u.open(0x7F010000u + static_cast<std::uint32_t>(i) + 1, 0, why)) return std::printf("no socket %zu\n", i), 1;
        make_pair(o.k);
        o.c = std::make_unique<DirectoryClient>(Lookup(line.host, line.port), line.key, o.k, [&](const Address &to, const Bytes &b) { o.u.send(to, b); ++out, out_bytes += b.size() + 28; });
        o.c->wish.id.title = kTekken5, o.c->wish.id.edition = 1, o.c->wish.name = "Player", o.c->wish.version = "1.0.0", o.c->wish.hide = i >= idle, o.c->wish.want = i >= idle ? Want::quick : i % 4 ? Want::look : Want::room;
        if (i < idle && i % 4 == 0) random_bytes(o.c->wish.secret), o.c->wish.room = room_of(o.c->wish.secret), o.c->wish.place = Place::open;
    }
    std::atomic<bool> end{false};
    std::vector<std::thread> t;
    constexpr std::size_t kThreads = 6;
    for (std::size_t k = 0; k < kThreads; ++k) t.emplace_back([&, k] {
        Bytes d;
        Address from;
        while (!end) {
            const double now = now_ms();
            for (std::size_t i = k; i < p.size(); i += kThreads) {
                One &o = *p[i];
                while (o.u.receive(d, from)) { ++in, in_bytes += d.size() + 28; if (o.c) o.c->receive(now, d, from); }
                if (o.c) {
                    o.c->tick(now);
                    if (const auto m = o.c->meet(); m && i >= idle) o.pass = m->pass, o.server = o.c->at(), o.c->leave(), o.c.reset(), o.next = now;
                } else if (now >= o.next) {  // a match as it was measured: some 170 packets a second of 85 bytes, a little more than 14 KB/s with their heads
                    if (now - o.next > 50) ++late, o.next = now;
                    o.next += 1000.0 / 170;
                    Bytes b(kCarryHead, kCarryHead + 3);
                    b.push_back(static_cast<std::uint8_t>(Carry::data)), b.resize(kCarryExtra + 57);
                    std::memcpy(b.data() + 4, &o.pass, 8);
                    b[12] = 'I', b[13] = 'R', b[14] = 'N', b[15] = 3;
                    o.u.send(o.server, b);
                    ++out, out_bytes += b.size() + 28;
                }
            }
            std::this_thread::sleep_for(std::chrono::microseconds(700));
        }
    });
    const double t0 = now_ms();
    const auto ready = [&] { std::size_t r = 0; for (std::size_t i = 0; i < all; ++i) r += i < idle ? p[i]->c->state() == DirectoryClient::State::in : p[i]->pass != 0; return r; };
    while (ready() < all && now_ms() - t0 < 25000) std::this_thread::sleep_for(std::chrono::milliseconds(50));
    const double up = now_ms() - t0;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    const Cost c0 = cost(a[2]);
    const double t1 = now_ms();
    const std::uint64_t i0 = in, o0 = out, ib = in_bytes, ob = out_bytes;
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(seconds * 1000)));
    const double s = (now_ms() - t1) / 1000;
    const Cost c1 = cost(a[2]);
    std::printf("looking %4zu, carried %4zu: ready %zu in %.1f s; processor %5.1f %% of a core, memory %5.1f MB; server in %7.0f packets/s %7.1f KB/s, out %7.0f packets/s %7.1f KB/s; given back %.2f %%\n", idle, carried, ready(), up / 1000,
                100 * (c1.cpu - c0.cpu) / s, c1.mb, static_cast<double>(out - o0) / s, static_cast<double>(out_bytes - ob) / s / 1024, static_cast<double>(in - i0) / s, static_cast<double>(in_bytes - ib) / s / 1024, 100.0 * static_cast<double>(in - i0) / static_cast<double>(out - o0));
    end = true;
    for (auto &x : t) x.join();
}
