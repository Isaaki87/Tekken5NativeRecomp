// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The true links and the true meeting server on an Internet of paper: routers of each kind (RFC 4787), an operator's router behind them
// (CG-NAT), IPv6 with its firewall, networks without UDP. It says which pairs get a straight way, which need the server to carry, and what
// each one could see of the other. It is a simulation: it certifies the program, not the routers of the world.
#include "ironnet/link/link.hpp"
#include "ironnet/server/server.hpp"

#include <cstdio>
#include <deque>
#include <map>
#include <random>
#include <set>

using namespace ironnet;

static std::atomic<int> g_checks{0}, g_failed{0};
#define CHECK(x) do { ++g_checks; if (!(x)) { ++g_failed; std::printf("FAILED %s:%d  %s\n", __FILE__, __LINE__, #x); } } while (0)

namespace {
std::array<std::uint8_t, 16> six(std::uint8_t net, std::uint8_t host) { return {0x26, 0x20, 0, 0, 0, 0, 0, net, 0, 0, 0, 0, 0, 0, 0, host}; }

enum class Map { same, each };              // one port outside for all destinations, or another for each one (symmetric)
enum class Filter { none, address, port };  // who can come in by it: anybody, only addresses already written to, only address and port
struct Kind { const char *name; Map map; Filter filter; bool hairpin; bool udp; };
constexpr Kind kOpen{"open", Map::same, Filter::none, true, true}, kCone{"restricted", Map::same, Filter::address, false, true}, kPort{"port-restricted", Map::same, Filter::port, false, true},
    kSymmetric{"symmetric", Map::each, Filter::port, false, true}, kBlocked{"no UDP", Map::same, Filter::port, false, false};

struct Internet {
    struct Router {
        std::uint32_t ip;
        Kind kind;
        Router *up = nullptr;
        std::uint16_t next = 20000;
        std::map<std::tuple<std::uint32_t, std::uint16_t, std::uint32_t, std::uint16_t>, std::uint16_t> out;
        std::map<std::uint16_t, Address> in;
        std::set<std::tuple<std::uint16_t, std::uint32_t, std::uint16_t>> seen;
    };
    struct Host {
        Address at;
        Router *router = nullptr;
        std::array<std::uint8_t, 16> v6{};
        std::set<std::pair<std::array<std::uint8_t, 16>, std::uint16_t>> v6_seen;
        std::deque<std::tuple<double, Address, Bytes>> box;
        std::set<std::uint64_t> wrote, heard;  // the networks it has written to or heard from
        std::condition_variable news;
    };
    std::mutex m;
    std::vector<std::unique_ptr<Router>> routers;
    std::vector<std::unique_ptr<Host>> hosts;
    std::atomic<std::uint64_t> lost{0};

    Router *router(std::uint32_t ip, const Kind &k, Router *up = nullptr) { routers.push_back(std::make_unique<Router>()); *routers.back() = {ip, k, up, static_cast<std::uint16_t>(20000 + 1000 * routers.size()), {}, {}, {}}; return routers.back().get(); }
    Host *host(std::uint32_t ip, Router *r, std::array<std::uint8_t, 16> v6 = {}) { hosts.push_back(std::make_unique<Host>()); hosts.back()->at.ip = ip, hosts.back()->router = r, hosts.back()->v6 = v6; return hosts.back().get(); }

    void give(Host &h, const Address &from, View d) { h.heard.insert(from.network()); h.box.emplace_back(now_ms() + 8, from, Bytes(d.begin(), d.end())); h.news.notify_all(); }
    void enter(Router &r, const Address &from, std::uint16_t port, View d) {
        const auto i = r.in.find(port);
        if (i == r.in.end()) { ++lost; return; }
        if (r.kind.filter != Filter::none && !r.seen.count({port, from.ip, r.kind.filter == Filter::port ? from.port : std::uint16_t{0}})) { ++lost; return; }
        for (auto &h : hosts) if (h->router == &r && h->at.ip == i->second.ip && h->at.port == i->second.port) return give(*h, from, d);
        for (auto &x : routers) if (x->up == &r && x->ip == i->second.ip) return enter(*x, from, i->second.port, d);
    }
    void leave(Router *r, Address from, const Address &to, View d) {
        for (auto &h : hosts) if (h->router == r && h->at.ip == to.ip && h->at.port == to.port) return give(*h, from, d);
        if (!r) {
            for (auto &x : routers) if (!x->up && x->ip == to.ip) return enter(*x, from, to.port, d);
            ++lost;
            return;
        }
        if (!r->kind.udp || is_private(to.ip)) { if (!r->kind.udp || to.ip >> 22 != (100u << 2 | 1)) { ++lost; return; } }
        std::uint16_t &port = r->out[{from.ip, from.port, r->kind.map == Map::each ? to.ip : 0, r->kind.map == Map::each ? to.port : std::uint16_t{0}}];
        if (!port) port = r->next, r->next = static_cast<std::uint16_t>(r->next + 7), r->in[port] = from;
        r->seen.insert({port, to.ip, r->kind.filter == Filter::port ? to.port : std::uint16_t{0}});
        const Address outside{r->ip, port};
        if (to.ip == r->ip) { if (r->kind.hairpin) enter(*r, outside, to.port, d); else ++lost; return; }
        leave(r->up, outside, to, d);
    }
    void send(Host &h, const Address &to, View d) {
        const std::lock_guard l(m);
        h.wrote.insert(to.network());
        if (!to.is_six()) return leave(h.router, h.at, to, d);
        if (h.v6 == std::array<std::uint8_t, 16>{} || (h.router && !h.router->kind.udp)) return;
        h.v6_seen.insert({to.six, to.port});
        Address from;
        from.six = h.v6, from.port = h.at.port;
        for (auto &x : hosts) if (x->v6 == to.six && x->at.port == to.port) {  // no translation, but a firewall: only who has been written to
            if (!x->router || x->v6_seen.count({from.six, from.port})) give(*x, from, d);
            else ++lost;
            return;
        }
    }
    void forget(Router *r) { const std::lock_guard l(m); r->out.clear(), r->in.clear(), r->seen.clear(), r->next = static_cast<std::uint16_t>(r->next + 333); }  // it has been restarted
};

class Paper : public Wire {
public:
    Paper(Internet &n, Internet::Host *h) : n_(n), h_(h) {}
    bool open(std::uint32_t, std::uint16_t port, std::string &) override { const std::lock_guard l(n_.m); h_->at.port = port ? port : 5300; return true; }
    void send(const Address &to, std::span<const std::uint8_t> d) override { n_.send(*h_, to, d); }
    bool receive(std::vector<std::uint8_t> &d, Address &from) override {
        const std::lock_guard l(n_.m);
        if (h_->box.empty() || std::get<0>(h_->box.front()) > now_ms()) return false;
        from = std::get<1>(h_->box.front()), d = std::move(std::get<2>(h_->box.front()));
        h_->box.pop_front();
        return true;
    }
    void wait(double ms) override { std::unique_lock l(n_.m); h_->news.wait_for(l, std::chrono::duration<double, std::milli>(ms)); }

private:
    Internet &n_;
    Internet::Host *h_;
};

struct End { const Kind *kind; bool operators = false, v6 = false, hide = false; };
struct Result { bool played = false, relayed = false, six = false, near = false, hid = true; double seconds = 0; bool after = true; };
enum class By { quick, room };

// Two players, each with its router, and a server of their own.
Result meet(const End &a, const End &b, By by = By::quick, bool same_home = false, bool restart = false, std::size_t relays = 10, bool server_six = true) {
    Internet net;
    KeyPair key;
    make_pair(key);
    Internet::Host *home = net.host(0xCB007101, nullptr, server_six ? six(1, 1) : std::array<std::uint8_t, 16>{});
    Limits limits;
    limits.relays = relays;
    Paper sw(net, home);
    std::string why;
    sw.open(0, kDirectoryPort, why);
    DirectoryServer server(key, limits, [&](const Address &to, const Bytes &d) { sw.send(to, d); });
    std::atomic<bool> end{false};
    std::thread th([&] { Bytes d; Address from; while (!end) { sw.wait(5); while (sw.receive(d, from)) server.receive(now_ms(), d, from); server.tick(now_ms()); } });
    Result r;
    {
        std::vector<Internet::Host *> h;
        std::vector<Internet::Router *> own;
        std::vector<std::unique_ptr<Link>> l;
        Secret secret;
        random_bytes(secret);
        int i = 0;
        for (const End *e : {&a, &b}) {
            const std::uint32_t k = static_cast<std::uint32_t>(i);
            if (i && same_home) own.push_back(own[0]);
            else if (e->operators) own.push_back(net.router(0x64400005 + k, *e->kind, net.router(0x5A000001 + k, kPort)));  // the operator's: port-restricted, one port for each subscriber's
            else own.push_back(net.router(0x50000001 + k, *e->kind));
            h.push_back(net.host(same_home ? 0xC0A80102 + k : 0xC0A80102, own.back(), e->v6 ? six(static_cast<std::uint8_t>(10 + i), 5) : std::array<std::uint8_t, 16>{}));
            l.push_back(std::make_unique<Link>(std::make_unique<Paper>(net, h.back())));
            Settings s;
            s.id.title = kTekken5, s.id.edition = 1, s.name = i ? "B" : "A", s.pings = 20, s.host = by == By::room && !i;
            Report w;
            w.id = s.id, w.name = s.name, w.hide = e->hide, w.local = {{h.back()->at.ip, 5300}};
            w.want = by == By::quick ? Want::quick : i ? Want::enter : Want::room;
            Invite in;
            in.title = kTekken5, in.edition = 1, in.secret = secret, in.room = room_of(secret), in.way = Way::meeting, in.server = server_mark(key.open);
            if (by == By::room) { w.room = in.room; if (!i) w.place = Place::closed, w.secret = secret; }
            KeyPair me;
            make_pair(me);
            // The name of the server, already asked for: it has both kinds of address.
            l.back()->reach(Lookup(Address{0xCB007101, kDirectoryPort}, server_six ? Address{0, kDirectoryPort, six(1, 1)} : Address{}), key.open, me, w);
            Card c;
            c.place = Place::seeking, c.id = s.id;
            random_bytes(c.secret);
            if (by == By::quick) CHECK(l.back()->seek(s, c, {}, 0, {5300}, why));
            else if (!i) { l.back()->keep(); CHECK(l.back()->host(in, s, 0, 5300, why)); std::this_thread::sleep_for(std::chrono::milliseconds(400)); }
            else CHECK(l.back()->join(in, s, 0, why));
            ++i;
        }
        const double t0 = now_ms();
        const auto playing = [&](Link &x) { return x.hold()->phase() == Phase::playing; };
        while (now_ms() - t0 < 11000 && !(r.played = playing(*l[0]) && playing(*l[1]))) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        r.seconds = (now_ms() - t0) / 1000;
        if (r.played) {
            auto x = l[1]->hold();
            r.relayed = l[1]->relayed(x), r.near = l[1]->local_peer(x);
        }
        if (r.played) r.six = l[0]->peer().is_six() && !is_carried(l[0]->peer());
        if (r.played && restart) {  // the router is switched off and on in the middle
            net.forget(own[0]);
            const double t1 = now_ms();
            std::this_thread::sleep_for(std::chrono::milliseconds(2500));
            r.after = playing(*l[0]) && playing(*l[1]) && l[1]->hold()->line().samples > 0;
            const auto before = l[1]->counters().received;
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            r.after = r.after && l[1]->counters().received > before + 5 && now_ms() > t1;
        }
        const std::lock_guard lock(net.m);
        for (int k = 0; k < 2; ++k) for (const auto &s : {h[static_cast<std::size_t>(k)]->wrote, h[static_cast<std::size_t>(k)]->heard}) for (const std::uint64_t n : s)
            if (n != home->at.ip && n != Address{0, 0, six(1, 1)}.network()) r.hid = false;  // the rest of the world
    }
    end = true;
    th.join();
    return r;
}

struct Case { const char *name; End a, b; By by; bool home, restart; std::size_t relays; bool server_six; const char *want; };  // straight, six, near, carried, none

void carrying_limits() {
    KeyPair key;
    make_pair(key);
    Limits l;
    l.relays = 1;
    std::vector<std::pair<Address, Bytes>> out;
    DirectoryServer s(key, l, [&](const Address &to, const Bytes &b) { out.emplace_back(to, b); });
    struct P { Address at; KeyPair k; std::unique_ptr<DirectoryClient> c; std::optional<Meeting> m; };
    std::vector<P> p(4);
    double now = 0;
    const auto run = [&](double ms) {
        for (const double e = now + ms; now < e; now += 10) {
            for (auto &x : p) { x.c->tick(now); if (auto m = x.c->meet()) x.m = m; }
            s.tick(now);
            auto o = std::move(out);
            out.clear();
            for (auto &[to, b] : o) for (auto &x : p) if (x.at == to) x.c->receive(now, b, {0xCB007101, 5310});
        }
    };
    for (std::size_t i = 0; i < 4; ++i) {
        p[i].at = {0x51000001 + static_cast<std::uint32_t>(i), 5000};
        make_pair(p[i].k);
        const Address at = p[i].at;
        p[i].c = std::make_unique<DirectoryClient>(Lookup("203.0.113.1", 5310), key.open, p[i].k, [&, at](const Address &, const Bytes &b) { s.receive(now, b, at); });
        p[i].c->wish.want = Want::quick, p[i].c->wish.id.title = kTekken5, p[i].c->wish.id.edition = 1, p[i].c->wish.hide = true;
    }
    run(4000);
    for (const P &x : p) CHECK(x.m && x.m->at.empty() && x.m->pass);
    const auto pack = [](Carry k, std::uint64_t pass, std::size_t n) {
        Bytes b(kCarryHead, kCarryHead + 3);
        b.push_back(static_cast<std::uint8_t>(k));
        b.resize(12 + n);
        std::memcpy(b.data() + 4, &pass, 8);
        if (n >= 4) b[12] = 'I', b[13] = 'R', b[14] = 'N', b[15] = 3;
        return b;
    };
    P &a = p[0];
    P *b = nullptr;
    for (std::size_t i = 1; i < 4; ++i) if (p[i].m->token == a.m->token) b = &p[i];
    P *c = nullptr;
    for (std::size_t i = 1; i < 4; ++i) if (&p[i] != b) c = &p[i];
    CHECK(b && c);
    if (!b || !c) return;
    out.clear();
    s.receive(now, pack(Carry::data, a.m->pass, 100), a.at);
    CHECK(out.size() == 1 && out[0].first == b->at && out[0].second.size() == 112 && !std::memcmp(out[0].second.data() + 4, &b->m->pass, 8));
    out.clear();
    s.receive(now, pack(Carry::data, c->m->pass, 100), c->at);  // one at once: that is the limit here
    CHECK(out.empty() && s.stats().refused == 1 && s.stats().relays == 1);
    // From another address with a true pass: nothing is carried nor sent there until it shows that it can read there; and never more than it sent.
    const Address other{0x0A0B0C0D, 99};
    s.receive(now, pack(Carry::data, a.m->pass, 100), other);
    CHECK(out.size() == 1 && out[0].first == other && out[0].second.size() == 28);
    const Bytes cookie = out[0].second;
    out.clear();
    s.receive(now, pack(Carry::data, a.m->pass, 8), other);
    CHECK(out.empty());
    s.receive(now, pack(Carry::data, b->m->pass, 100), b->at);
    CHECK(out.size() == 1 && out[0].first == a.at);
    out.clear();
    Bytes bind = pack(Carry::bind, a.m->pass, 16);
    s.receive(now, bind, other);  // without having read it
    std::memcpy(bind.data() + 12, cookie.data() + 12, 16);
    s.receive(now, bind, {0x0A0B0C0E, 99});  // read by one, used by another
    s.receive(now, pack(Carry::data, b->m->pass, 100), b->at);
    CHECK(out.size() == 1 && out[0].first == a.at);
    out.clear();
    s.receive(now, bind, other);
    s.receive(now, pack(Carry::data, b->m->pass, 100), b->at);
    CHECK(out.size() == 1 && out[0].first == other);
    // What is not of a match, or too long, or of nobody.
    out.clear();
    Bytes odd = pack(Carry::data, b->m->pass, 100);
    odd[12] = 'X';
    s.receive(now, odd, b->at), s.receive(now, pack(Carry::data, b->m->pass, 1300), b->at), s.receive(now, pack(Carry::data, 1234, 100), b->at);
    CHECK(out.empty());
    std::mt19937_64 r(5);
    for (int i = 0; i < 100000; ++i) {
        Bytes d(r() % 200);
        for (auto &x : d) x = static_cast<std::uint8_t>(r());
        if (d.size() > 4) d[0] = 'I', d[1] = 'R', d[2] = 'R', d[3] = static_cast<std::uint8_t>(r() % 5);
        s.receive(now, d, {static_cast<std::uint32_t>(r()), 7});
    }
    CHECK(out.empty());
    // A flood: what comes out is what a match needs, twice, and no more.
    std::size_t bytes = 0;
    const double t0 = now;
    for (; now < t0 + 10000; now += 1) {
        s.receive(now, pack(Carry::data, b->m->pass, 1000), b->at);
        for (const auto &[to, d] : out) bytes += d.size() + 28;
        out.clear();
        if (std::fmod(now, 10) < 1) s.tick(now);
    }
    std::printf("  flood of a relay: 10.4 MB in, %.2f MB out\n", static_cast<double>(bytes) / 1e6);
    CHECK(bytes < 11 * l.relay_bytes + 2000 && bytes > 9 * l.relay_bytes);
    for (const double e = now + 20000; now < e; now += 100) s.tick(now);
    CHECK(s.stats().relays == 0);
    out.clear();
    s.receive(now, pack(Carry::data, b->m->pass, 100), b->at);
    CHECK(out.empty());
}
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("limits of the relay\n");
    carrying_limits();
    const End open{&kOpen}, cone{&kCone}, port{&kPort}, sym{&kSymmetric}, none{&kBlocked}, cg{&kPort, true}, port6{&kPort, false, true}, sym6{&kSymmetric, false, true}, cg6{&kPort, true, true}, port_h{&kPort, false, false, true}, port6_h{&kPort, false, true, true};
    const std::vector<Case> cases = {
        {"open - open", open, open, By::quick, false, false, 10, true, "straight"},
        {"restricted - restricted", cone, cone, By::quick, false, false, 10, true, "straight"},
        {"port-restricted - port-restricted", port, port, By::quick, false, false, 10, true, "straight"},
        {"port-restricted, private room", port, port, By::room, false, false, 10, true, "straight"},
        {"symmetric - open", sym, open, By::quick, false, false, 10, true, "straight"},
        {"open - symmetric", open, sym, By::quick, false, false, 10, true, "straight"},
        {"symmetric - restricted", sym, cone, By::quick, false, false, 10, true, "straight"},
        {"symmetric - port-restricted", sym, port, By::quick, false, false, 10, true, "carried"},
        {"symmetric - symmetric", sym, sym, By::quick, false, false, 10, true, "carried"},
        {"symmetric - symmetric, private room", sym, sym, By::room, false, false, 10, true, "carried"},
        {"CG-NAT - port-restricted", cg, port, By::quick, false, false, 10, true, "straight"},
        {"CG-NAT - CG-NAT", cg, cg, By::quick, false, false, 10, true, "straight"},
        {"CG-NAT - symmetric", cg, sym, By::quick, false, false, 10, true, "carried"},
        {"symmetric - symmetric, both with IPv6", sym6, sym6, By::quick, false, false, 10, true, "six"},
        {"CG-NAT - symmetric, both with IPv6", cg6, sym6, By::room, false, false, 10, true, "six"},
        {"symmetric with IPv6 - symmetric without", sym6, sym, By::quick, false, false, 10, true, "carried"},
        {"symmetric, IPv6, server without it", sym6, sym6, By::quick, false, false, 10, false, "carried"},
        {"same home, router without hairpin", port, port, By::quick, true, false, 10, true, "near"},
        {"one hides its address", port_h, port, By::quick, false, false, 10, true, "hidden"},
        {"one hides it, with IPv6, private room", port6, port6_h, By::room, false, false, 10, true, "hidden"},
        {"symmetric - symmetric, no relay", sym, sym, By::quick, false, false, 0, true, "none"},
        {"one hides, no relay", port_h, port, By::quick, false, false, 0, true, "none"},
        {"no UDP - open", none, open, By::quick, false, false, 10, true, "none"},
        {"router restarted, straight", port, open, By::quick, false, true, 10, true, "straight"},
        {"router restarted, carried", sym, sym, By::quick, false, true, 10, true, "carried"},
    };
    std::printf("routers\n");
    std::vector<Result> r(cases.size());
    std::vector<std::thread> t;
    for (std::size_t i = 0; i < cases.size(); ++i) t.emplace_back([&, i] { const Case &c = cases[i]; r[i] = meet(c.a, c.b, c.by, c.home, c.restart, c.relays, c.server_six); });
    for (auto &x : t) x.join();
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const Case &c = cases[i];
        const Result &x = r[i];
        const std::string got = !x.played ? "none" : x.relayed ? x.hid ? "hidden" : "carried" : x.six ? "six" : x.near ? "near" : "straight";
        const bool ok = (got == c.want) && x.after;
        std::printf("  %-42s %-9s %4.1f s%s%s\n", c.name, got.c_str(), x.seconds, c.restart ? x.after ? ", goes on" : ", LOST" : "", ok ? "" : "  <-- expected otherwise");
        CHECK(ok);
    }
    std::printf("%d checks, %d failed\n", g_checks.load(), g_failed.load());
    return g_failed != 0;
}
