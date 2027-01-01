// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet. The session on a simulated line and clock (delay, jitter, losses, repeats, packets out of order; no waiting); the cryptography
// against published results; the invitation; and the whole line on this computer's own address, 127.0.0.1, with somebody hostile on it.
#include "../../host/net/link.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <random>
#include <thread>
#include <tuple>

using namespace t5::net;
namespace {
int failures = 0, checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

struct Line { double one_way = 20, jitter = 0, loss = 0, repeat = 0; };

struct Player {
    Settings set;
    std::unique_ptr<Session> s;
    std::uint32_t frame = 0;
    int match = -1;
    bool sent = false;
    double next = 0, offset = 0;
    std::uint64_t state = 0, perturb_at = ~0ull, late = 0;
    std::vector<std::uint64_t> history;
    std::mt19937 buttons;
};

struct World {
    Player p[2];
    Line line;
    std::mt19937_64 rng{7};
    std::multimap<double, std::pair<int, std::vector<std::uint8_t>>> air;
    std::vector<std::vector<std::uint8_t>> seen;
    double now = 0;
    bool cut = false, begin = true, fights = false;  // fights: 600 frames of fight, 600 of selection, and so on
    std::vector<std::pair<std::uint32_t, int>> changes[2];  // frame, new delay
    World(const Line &l, int seed = 1) : line(l), rng(static_cast<std::uint64_t>(seed)) {
        for (int i = 0; i < 2; ++i) {
            Settings &s = p[i].set;
            s.host = i == 0;
            s.id.edition = 1;
            s.id.engine = 11;
            s.id.game = 22;
            s.terms = {static_cast<std::uint8_t>(i ? 1 : 3), 1, 1, 1800000000};
            s.cap = {6200, 0, 0};
            p[i].buttons.seed(static_cast<unsigned>(seed * 10 + i));
            p[i].offset = i * 7.3;
        }
    }
    void start() {
        for (int i = 0; i < 2; ++i) p[i].s = std::make_unique<Session>(p[i].set, [this, i](const std::vector<std::uint8_t> &d) { post(1 - i, d); });
        if (begin) p[0].s->start();
    }
    void post(int to, const std::vector<std::uint8_t> &d) {
        CHECK(d.size() <= kMaxPacket);
        seen.push_back(d);
        std::uniform_real_distribution<double> u(0, 1);
        const int copies = u(rng) < line.repeat ? 2 : 1;
        for (int c = 0; c < copies; ++c)
            if (!cut && u(rng) >= line.loss) air.emplace(now + line.one_way + line.jitter * -std::log(1 - u(rng) * .999), std::pair{to, d});
    }
    void play(Player &q) {  // one frame of the "game", when it is its time and both players' buttons are here
        Session &s = *q.s;
        if (s.phase() != Phase::playing) return;
        if (s.match() != q.match) { q.match = s.match(); q.frame = 0; q.sent = false; q.state = 99; q.history.clear(); q.next = now + q.offset; }
        if (now < q.next) return;
        if (!q.sent) {
            s.state_hash(q.frame, q.state);
            Input in;
            in.buttons = static_cast<std::uint16_t>(q.buttons());
            in.axes[1] = static_cast<std::uint8_t>(q.buttons());
            s.put(now, q.frame, in);
            q.sent = true;
        }
        if (s.phase() != Phase::playing) return;
        if (!s.ready(q.frame)) { if (now - q.next > .5) ++q.late, q.next = now; return; }
        for (const Input &i : s.take(q.frame)) q.state = (q.state ^ i.buttons ^ (static_cast<std::uint64_t>(i.axes[1]) << 20)) * 0x9E3779B97F4A7C15ull + 1;
        if (q.frame == q.perturb_at) q.state ^= 1;
        if (fights) {
            const bool fighting = q.frame / 600 % 2 == 0;
            if (s.settle(q.frame, !fighting)) changes[&q - p].emplace_back(q.frame, s.decision().delay);
            if (const auto d = fighting || q.frame % 120 ? std::nullopt : s.better_delay()) s.order_delay(*d);
        }
        q.history.push_back(q.state);
        ++q.frame;
        q.sent = false;
        q.next += kFrameMs;
    }
    void run(double ms) {
        for (const double end = now + ms; now < end; now += .5) {
            while (!air.empty() && air.begin()->first <= now) {
                auto [to, d] = air.begin()->second;
                air.erase(air.begin());
                p[to].s->receive(now, d);
            }
            for (Player &q : p) q.s->tick(now), play(q);
        }
    }
    bool same() const {
        const std::size_t n = std::min(p[0].history.size(), p[1].history.size());
        return std::equal(p[0].history.begin(), p[0].history.begin() + static_cast<std::ptrdiff_t>(n), p[1].history.begin());
    }
};

Bytes unhex(const char *s) {
    Bytes b;
    for (unsigned x; *s && std::sscanf(s, "%2x", &x) == 1; s += 2) b.push_back(static_cast<std::uint8_t>(x));
    return b;
}
Block block(const char *s) { Block b{}; const Bytes v = unhex(s); std::copy_n(v.begin(), std::min<std::size_t>(32, v.size()), b.begin()); return b; }

void cryptography() {
    CHECK(hex(sha256(view("abc"))) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");  // FIPS 180-4
    CHECK(hex(hmac(Bytes(20, 0x0b), view("Hi There"))) == "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");  // RFC 4231, 1
    {   // RFC 7748, 5.2
        KeyPair k;
        CHECK(pair_from(block("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4"), k));
        Block s{};
        CHECK(agree(k, block("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c"), s) && hex(s) == "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552");
        CHECK(!agree(k, Block{}, s));  // the other side cannot force a known secret
    }
    // Noise_NNpsk0_25519_AESGCM_SHA256, from the vectors of Cacophony that other implementations of Noise are checked with.
    KeyPair i, r;
    CHECK(pair_from(block("893e28b9dc6ca8d611ab664754b8ceb7bac5117349a4439a6b0569da977c464a"), i) && pair_from(block("bbdb4cdbd309f1a1f2e1456967fe288cadd6f712d65dc7b7793d5e63da6b375b"), r));
    const Block psk = block("54686973206973206d7920417573747269616e20706572737065637469766521");
    const Bytes prologue = unhex("4a6f686e2047616c74");
    Handshake a(true, psk, prologue, &i), b(false, psk, prologue, &r);
    Bytes got;
    const Bytes m1 = a.write(unhex("4c756477696720766f6e204d69736573"));
    CHECK(hex(m1) == "ca35def5ae56cec33dc2036731ab14896bc4c75dbb07a61f879f8e3afa4c79447c37a89fc17813788d30df2d59501d6066f5f8aecc3406bbd9829f2d24a531b1");
    CHECK(b.read(m1, got) && hex(got) == "4c756477696720766f6e204d69736573");
    const Bytes m2 = b.write(unhex("4d757272617920526f746862617264"));
    CHECK(hex(m2) == "95ebc60d2b1fa672c1f46a8aa265ef51bfe38e7ccb39ec5be34069f1448088432f29d79368ef9de4e1ae7a362fb05bf0ad668e026bf5714554497b3a720461");
    CHECK(a.read(m2, got) && hex(got) == "4d757272617920526f746862617264" && a.done() && b.done());
    CHECK(hex(seal(a.send_key(), 0, {}, unhex("462e20412e20486179656b"))) == "7c01e898a6201f36aecee532e29cd0b7f8ffa29d3366ad0dce39a6");
    CHECK(hex(seal(b.send_key(), 0, {}, unhex("4361726c204d656e676572"))) == "a9ff535aace3db6a1da1a7fb00fe2de2622bb373abad9fb42c00e0");
    CHECK(hex(seal(a.send_key(), 1, {}, unhex("4a65616e2d426170746973746520536179"))) == "6cfc49a3e65472edc2d0152abe5ce950170a8a47c959f30bd48b5f0aacf29adbfd");

    // With another secret, or one bit changed anywhere, there is no handshake.
    Block other = psk;
    other[31] ^= 1;
    Handshake c(true, other, prologue), d(false, psk, prologue);
    CHECK(!d.read(c.write({}), got));
    for (std::size_t bit = 0; bit < m1.size() * 8; bit += 7) {
        Bytes bad = m1;
        bad[bit / 8] ^= static_cast<std::uint8_t>(1u << (bit % 8));
        Handshake e(false, psk, prologue);
        CHECK(!e.read(bad, got));
    }
    for (std::size_t size = 0; size < 40; ++size) {  // a signature is looked at whatever the size, also of nothing, also into a new buffer
        const Bytes good = seal(psk, 7, prologue, Bytes(size, 5));
        CHECK(good.size() == size + 16);
        for (std::size_t bit = 0; bit < good.size() * 8; bit += 5) {
            Bytes bad = good, fresh;
            bad[bit / 8] ^= static_cast<std::uint8_t>(1u << (bit % 8));
            CHECK(!unseal(psk, 7, prologue, bad, fresh));
        }
        Bytes fresh, fresh2, fresh3;
        CHECK(unseal(psk, 7, prologue, good, fresh) && fresh == Bytes(size, 5) && !unseal(psk, 8, prologue, good, fresh2) && !unseal(psk, 7, {}, good, fresh3));
    }
    // The channel: any order, each packet once, nothing changed, nothing of its own sent back to it.
    Channel out(a.send_key(), a.receive_key()), in(b.send_key(), b.receive_key());
    std::vector<Bytes> p;
    for (int n = 0; n < 3000; ++n) p.push_back(out.close(Bytes(static_cast<std::size_t>(n % 90), static_cast<std::uint8_t>(n))));
    std::mt19937 rng(9);
    for (int n = 0; n + 50 <= 3000; n += 50) {
        std::shuffle(p.begin() + n, p.begin() + n + 50, rng);
        for (int k = 0; k < 50; ++k) {
            const Bytes &x = p[static_cast<std::size_t>(n + k)];
            Bytes bad = x;
            bad[rng() % bad.size()] ^= static_cast<std::uint8_t>(1u << (rng() % 8));
            CHECK(!in.open(bad, got));
            CHECK(in.open(x, got));
            CHECK(!in.open(x, got));
            CHECK(!out.open(x, got));
        }
    }
    CHECK(!in.open(p[3], got));  // too old
    CHECK(p[5].size() >= Channel::kExtra);
}

void invitations() {
    std::mt19937 r(2);
    std::string problem;
    for (int n = 0; n < 2000; ++n) {
        Invite i, o;
        i.edition = static_cast<std::uint8_t>(1 + r() % 2);
        for (std::size_t k = 0; k <= r() % kMaxAddresses && k < kMaxAddresses; ++k) i.at.push_back({(r() % 0xDFFFFFFF) + 1, static_cast<std::uint16_t>(1 + r() % 65535)});
        for (auto &b : i.secret) b = static_cast<std::uint8_t>(r());
        std::string t = write(i);
        CHECK(read(t, o, problem) && o.at == i.at && o.secret == i.secret && o.edition == i.edition && o.psk() == i.psk());
        std::string loose = " ";
        for (const char c : t) if (c != '-') loose += static_cast<char>(c == '0' ? 'o' : c == '1' ? 'l' : std::tolower(c)), loose += r() % 9 ? "" : " ";
        CHECK(read(loose, o, problem) && o.secret == i.secret);
        std::size_t at = r() % t.size();
        while (t[at] == '-') at = r() % t.size();
        t[at] = t[at] == 'A' ? 'B' : 'A';
        if (read(t, o, problem)) CHECK(o.secret != i.secret || o.at != i.at);  // the check lets one in 65,536 through: it then fails at the door
    }
    Invite o;
    for (const char *t : {"", "-", "HELLO", "00000-00000-00000-00000-00000-00000-00000-00000-00000", "!!!!!", "\xC3\xB1"}) CHECK(!read(t, o, problem) && problem == "code");
    Address a;
    CHECK(parse_address("192.168.1.20", 5300, a) && text(a) == "192.168.1.20:5300" && parse_address("8.8.4.4:99", 1, a) && a.port == 99);
    for (const char *t : {"", "1.2.3", "1.2.3.4.5", "256.1.1.1", "1.2.3.4:", "1.2.3.4:70000", "a.b.c.d", "1..2.3", "0.0.0.0"}) CHECK(!parse_address(t, 1, a));
    CHECK(is_private(0xC0A80102) && is_private(0x0A000001) && is_private(0x64400001) && !is_private(0x08080808));
}

// Two links, each with its thread, and a third program that has not been invited.
void real_line() {
    constexpr std::uint32_t kHere = 0x7F000001;
    Settings h, g;
    h.host = true;
    h.id.edition = g.id.edition = 1;
    h.pings = g.pings = 20;
    Invite room;
    room.edition = 1;
    random_bytes(room.secret);
    std::string why;
    Link host, guest;
    std::uint16_t port = 42311;
    CHECK(host.host(room, h, kHere, port, why));
    { Link twice; CHECK(!twice.host(room, h, kHere, port, why) && why == "port"); }
    room.at = {{kHere, 42399}, {kHere, port}};  // nobody at the first one
    Udp bad;
    CHECK(bad.open(kHere, 0, why));
    std::mt19937 r(1);
    const auto flood = [&] {
        for (int n = 0; n < 400; ++n) {
            Bytes d{'T', '5', 'N', static_cast<std::uint8_t>(1 + r() % 3)};
            d.resize(4 + (n % 3 ? r() % 200 : n % 2 ? 48 : 24));  // also the exact sizes of an empty greeting and an empty packet
            for (std::size_t k = 4; k < d.size(); ++k) d[k] = static_cast<std::uint8_t>(r());
            bad.send({kHere, port}, d);
        }
    };
    flood();
    Invite wrong = room;
    wrong.secret[0] ^= 1;
    Link stranger;
    CHECK(stranger.join(wrong, g, kHere, why));
    std::this_thread::sleep_for(std::chrono::milliseconds(600));
    CHECK(!host.connected() && !stranger.connected() && host.counters().sent == 0);  // to who is not invited, not even an answer
    stranger.stop();
    CHECK(guest.join(room, g, kHere, why));
    const auto until = [&](auto &&f) { for (int n = 0; n < 600; ++n) { if (f()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(5)); } return false; };
    CHECK(until([&] { return host.hold()->measured() && guest.hold()->measured(); }));
    CHECK(guest.peer() == (Address{kHere, port}));
    flood();
    host.hold()->start();
    CHECK(until([&] { return host.hold()->phase() == Phase::playing && guest.hold()->phase() == Phase::playing; }));
    for (std::uint32_t f = 0; f < 300; ++f) {
        if (f == 100) flood();
        for (Link *l : {&host, &guest}) {
            Input in;
            in.buttons = static_cast<std::uint16_t>(l == &host ? f : f * 7);
            l->hold()->put(now_ms(), f, in);
        }
        for (Link *l : {&host, &guest}) {
            auto s = l->hold();
            for (int n = 0; n < 1000 && !s->ready(f); ++n) s.wait(1);
            CHECK(s->ready(f));
            const auto both = s->take(f);
            const std::uint32_t d = s->decision().delay;
            CHECK(both[0].buttons == static_cast<std::uint16_t>(f < d ? 0 : f - d) && both[1].buttons == static_cast<std::uint16_t>(f < d ? 0 : (f - d) * 7));
        }
    }
    CHECK(host.counters().rejected > 800);
    guest.hold()->leave(now_ms());
    CHECK(until([&] { return host.hold()->phase() == Phase::closed; }) && host.hold()->bye() == Bye::left);
}
}

// Rooms and players of the local network, with a network of paper: who is in it receives what is for everybody.
void around() {
    CHECK(clean_name("  Ana   B ") == "Ana B" && clean_name("\xC3\x91o\xC3\xB1o") == "\xC3\x91o\xC3\xB1o" && clean_name("a\nb\tc\x7F") == "abc");
    CHECK(clean_name("x\xE2\x80\xAE" "y\xF3\xA0\x80\x81z") == "xyz" && clean_name("\xFF\xC0\x80\xE2\x82") == "" && clean_name("a\xCC\x81\xCC\x81") == "a");
    CHECK(clean_name(std::string(99, 'x')).size() == 20 && clean_version("1.0.0-dev.5 <b>\n") == "1.0.0-dev.5b");
    CHECK(broadcast_of(0xC0A80114, 24) == 0xC0A801FF && broadcast_of(0x0A000105, 20) == 0x0A000FFF && broadcast_of(0x64400001, 32) == 0);
    std::mt19937 r(5);
    Notice n{kHere, 77, 5, {}};
    n.card.place = Place::closed, n.card.id.edition = 1, n.card.secret.fill(9), n.card.name = "Ana", n.card.version = "1.0";
    Notice o;
    CHECK(encode(n).size() == kNoticeSize && decode(encode(n), o) && o.card.name == "Ana" && o.card.version == "1.0" && o.card.secret == decltype(o.card.secret){});  // a private room never gives it
    n.card.place = Place::open;
    CHECK(decode(encode(n), o) && o.card.secret == n.card.secret && o.who == 77 && o.stamp == 5);

    struct Net {
        std::vector<std::tuple<double, Address, Address, Bytes>> flying;
        double now = 0;
        std::vector<Address> who;
    } net;
    const Address all{0xC0A801FF, 5306};
    std::vector<std::unique_ptr<Nearby>> p;
    const auto add = [&](int i, Place place) {
        const Address at{0xC0A80101u + static_cast<std::uint32_t>(i), 5306};
        Card c;
        c.place = place, c.id.edition = 1, c.id.engine = 1, c.name = "P" + std::to_string(i);
        net.who.push_back(at);
        p.push_back(std::make_unique<Nearby>(static_cast<std::uint64_t>(i + 1), c, std::vector<Address>{all}, [&net, at](const Address &to, const Bytes &b) { net.flying.emplace_back(net.now + 4, at, to, b); }));
    };
    const auto run = [&](double ms, std::size_t alive) {
        for (const double end = net.now + ms; net.now < end; net.now += 1) {
            for (std::size_t i = 0; i < alive; ++i) p[i]->tick(net.now);
            auto sent = std::move(net.flying);
            net.flying.clear();
            for (auto &[t, from, to, b] : sent) {
                if (t > net.now) { net.flying.emplace_back(t, from, to, b); continue; }
                for (std::size_t i = 0; i < alive; ++i) if (to == net.who[i] || to == all) p[i]->receive(net.now, b, from);
            }
        }
    };
    for (int i = 0; i < 3; ++i) add(i, Place::player);
    run(200, 3);
    for (const auto &x : p) CHECK(x->found().size() == 2);  // nobody finds itself
    run(4000, 3);
    CHECK(p[0]->found()[0].card.name == "P1" && std::abs(p[0]->found()[0].ping - 8) < 1.5);
    run(7000, 2);  // the third has gone
    CHECK(p[0]->found().size() == 1 && p[1]->found().size() == 1);
    // Strangers: rubbish, an address that is not of a local network, and more rooms than anybody has.
    for (int k = 0; k < 20000; ++k) {
        Bytes d(k % 2 ? kNoticeSize : r() % 300);
        for (auto &b : d) b = static_cast<std::uint8_t>(r());
        if (k % 4 == 1) d[0] = 'T', d[1] = '5', d[2] = 'N', d[3] = static_cast<std::uint8_t>(4 + r() % 2), d[4] = 1;
        p[0]->receive(net.now, d, {0xC0A80150, 9});
    }
    CHECK(p[0]->found().size() <= 32);
    n.who = 5000;
    p[1]->receive(net.now, encode(n), {0x08080808, 5305});
    CHECK(p[1]->found().size() == 1);
    for (int k = 0; k < 100; ++k) n.who = 6000 + static_cast<std::uint64_t>(k), p[1]->receive(net.now, encode(n), {0xC0A80160, 9});
    CHECK(p[1]->found().size() == 32);
    net.flying.clear();
    n.kind = kAsk;
    for (int k = 0; k < 1000; ++k) p[1]->receive(net.now, encode(n), {0xC0A80160, 9});
    CHECK(net.flying.size() <= 60);  // nobody makes it shout
}

// A real room on this computer: what it says of itself before, with somebody inside, and during the match.
void announced() {
    constexpr std::uint32_t kHere_ = 0x7F000001;
    for (const Place place : {Place::open, Place::closed}) {
        Settings h, g;
        h.host = true, h.name = "Anfitri\xC3\xB3n", g.name = "Inv\nitado";
        h.id.edition = g.id.edition = 1;
        h.pings = g.pings = 5;
        Invite room;
        room.edition = 1;
        random_bytes(room.secret);
        Card c;
        c.place = place, c.id = h.id, c.secret = room.secret, c.name = h.name, c.version = "1";
        Link host, guest;
        std::string why, problem;
        const std::uint16_t port = place == Place::open ? 42313 : 42314;
        host.announce(c);
        CHECK(host.host(room, h, kHere_, port, why));
        Udp u;
        CHECK(u.open(kHere_, 0, why));
        Nearby look(99, {Place::player, h.id, 0, {}, "1", "x"}, {{kHere_, port}}, [&](const Address &a, const Bytes &b) { u.send(a, b); });
        const auto see = [&](Place want) {
            Bytes d;
            Address from;
            for (int n = 0; n < 1000; ++n) {
                look.tick(now_ms());
                u.wait(5);
                while (u.receive(d, from)) look.receive(now_ms(), d, from);
                if (look.found().size() == 1 && look.found()[0].card.place == want) return true;
            }
            return false;
        };
        CHECK(see(place) && look.found()[0].card.name == h.name && look.found()[0].ping >= 0 && look.found()[0].ping < 50);
        Invite i{Way::direct, 1, {look.found()[0].at}, look.found()[0].card.secret};
        CHECK((i.secret == room.secret) == (place == Place::open));
        if (place == Place::closed) i.secret = room.secret;  // the invitation came another way
        CHECK(guest.join(i, g, kHere_, why));
        CHECK(see(Place::full) && look.found()[0].card.secret == decltype(room.secret){});
        CHECK(guest.hold()->peer_name() == h.name && host.hold()->peer_name() == "Invitado");
        host.hold()->start();
        CHECK(see(Place::playing));
    }
    Settings h;  // a room that has not been announced does not answer
    h.host = true;
    Invite room;
    room.edition = 1;
    Link quiet;
    std::string why;
    CHECK(quiet.host(room, h, kHere_, 42315, why));
    Udp u;
    CHECK(u.open(kHere_, 0, why));
    u.send({kHere_, 42315}, encode({kAsk, 5, 5, {Place::player, {kProtocol, 1}, 0, {}, "", ""}}));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    Bytes d;
    Address from;
    CHECK(!u.receive(d, from));
}

// Another delay between two fights, without stopping: the line gets worse, much worse, and good again.
void change_of_delay() {
    for (const double loss : {0.0, 0.03}) for (int seed = 1; seed <= 3; ++seed) {
        World w({10, 1, loss, loss}, seed);
        w.fights = true;
        w.start();
        w.run(12000);
        const int first = w.p[0].s->decision().delay;
        w.line.one_way = 60; w.run(40000);
        const int worse = w.p[0].s->decision().delay;
        w.line.one_way = 10; w.run(40000);
        CHECK(w.p[0].s->phase() == Phase::playing && w.p[1].s->phase() == Phase::playing);
        CHECK(w.same() && w.p[0].history.size() > 4500);
        CHECK(worse > first && w.p[0].s->decision().delay < worse);
        const auto &a = w.changes[0], &b = w.changes[1];
        CHECK(a.size() >= 2 && a.size() <= 8 && std::equal(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(std::min(a.size(), b.size())), b.begin()));
        for (const auto &[f, d] : a) CHECK(f / 600 % 2 == 1);  // never in a fight
        w.p[0].s->order_delay(kMaxDelay + 1); w.p[1].s->order_delay(3);  // out of range, and a guest: nothing
        w.fights = false; const auto d = w.p[0].s->decision().delay; w.run(2000);
        CHECK(w.p[0].s->decision().delay == d && w.p[1].s->decision().delay == d);
    }
    World f({10, 1, 0, 0});  // a delay chosen by hand stays
    f.p[0].set.fixed_delay = 2; f.fights = true; f.start(); f.run(8000);
    f.line.one_way = 60; f.run(30000);
    CHECK(f.changes[0].empty() && f.p[0].s->decision().delay == 2 && f.same());
    World g({10, 1, 0, 0});  // what the guest asks for at least is kept too
    g.p[1].set.least_delay = 4; g.fights = true; g.start(); g.run(40000);
    CHECK(g.p[0].s->decision().delay == 4 && g.changes[0].empty() && g.same());
}

int main() {
    change_of_delay();
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    cryptography();
    invitations();
    around();
    announced();
    real_line();
    std::printf("line: one way, jitter, loss, repeats -> delay, frames in 20 s, late\n");
    for (const Line &l : {Line{1, 0, 0, 0}, Line{10, 1, 0, 0}, Line{20, 3, .01, .01}, Line{50, 5, .02, .05}, Line{70, 8, .05, .1}, Line{30, 6, .05, .1}})
        for (int seed = 1; seed <= 3; ++seed) {
            World w(l, seed);
            w.start();
            w.run(23000);
            const Session &a = *w.p[0].s, &b = *w.p[1].s;
            if (seed == 1) std::printf("  %4.0f %3.0f %.2f %.2f -> %d, %u/%u, %llu/%llu\n", l.one_way, l.jitter, l.loss, l.repeat, a.decision().delay, w.p[0].frame, w.p[1].frame, (unsigned long long)w.p[0].late, (unsigned long long)w.p[1].late);
            CHECK(a.phase() == Phase::playing && b.phase() == Phase::playing);
            CHECK(a.decision() == b.decision());
            CHECK(w.p[0].frame > 1000 && w.p[1].frame > 1000);
            CHECK(w.same());
            // a rematch: both go back to the beginning together, also with losses
            w.p[0].s->want_rematch(w.now);
            w.run(300);
            CHECK(a.match() == 0);  // one alone cannot start it
            w.p[1].s->want_rematch(w.now);
            w.run(4000);
            CHECK(a.match() == 1 && b.match() == 1 && w.p[0].frame > 100 && w.p[0].frame < 260 && w.same());
            w.p[1].s->leave(w.now);
            w.run(500);
            CHECK(a.phase() == Phase::closed && a.bye() == Bye::left && a.bye_from_other());
        }
    {   // a machine that goes its own way is found out at once, on both sides
        World w({20, 2, .02, 0});
        w.p[1].perturb_at = 500;
        w.start();
        w.run(14000);
        CHECK(w.p[0].s->bye() == Bye::desync && w.p[1].s->bye() == Bye::desync);
        const std::uint32_t at = std::min(w.p[0].s->desync_frame(), w.p[1].s->desync_frame());
        CHECK(at >= 501 && at <= 510);
    }
    for (int what = 0; what < 6; ++what) {  // every difference is refused with its reason
        World w({10, 0, 0, 0});
        Identity &i = w.p[1].set.id;
        const Refusal want[] = {Refusal::protocol, Refusal::edition, Refusal::engine, Refusal::game, Refusal::cheats, Refusal::terms};
        switch (what) {
        case 0: i.protocol = 9; break; case 1: i.edition = 2; break; case 2: ++i.engine; break; case 3: ++i.game; break; case 4: i.cheats = 1; break;
        case 5: w.p[0].set.terms.language = 77; break;
        }
        w.start();
        w.run(2000);
        for (const Player &q : w.p) CHECK(q.s->phase() == Phase::closed && q.s->refusal() == want[what]);
    }
    {   // the lobby: the line is shown, nothing begins until the host says so, and it does not get tired of waiting
        World w({30, 1, 0, 0});
        w.begin = false;
        w.p[1].set.least_delay = 4;
        w.start();
        w.run(20000);
        const Session &h = *w.p[0].s, &g = *w.p[1].s;
        CHECK(h.phase() == Phase::lobby && g.phase() == Phase::lobby && h.measured());
        CHECK(h.line().rtt_ms > 58 && h.line().rtt_ms < 70 && g.line().rtt_ms > 58 && g.line().rtt_ms < 70);
        CHECK(h.plan() && h.plan()->delay == 4 && g.plan() == h.plan());  // what the guest asks for at least counts
        CHECK(g.terms() == h.terms() && g.terms().language == 3);
        w.p[0].s->set_delay(6, 1);
        w.run(1000);
        CHECK(g.plan() && g.plan()->delay == 6);
        w.p[0].s->start();
        w.run(3000);
        CHECK(h.phase() == Phase::playing && g.phase() == Phase::playing && g.decision().delay == 6 && h.decision().delay == 6 && w.same());
        CHECK(h.line().samples > 90);  // and the line is still measured while playing
    }
    {   // closing the room, before and during the game, with the reason
        World w({10, 0, 0, 0});
        w.begin = false;
        w.start();
        w.run(2000);
        w.p[1].s->leave(w.now);
        w.run(200);
        CHECK(w.p[0].s->bye() == Bye::left && w.p[0].s->bye_from_other());
        World x({10, 0, 0, 0});
        x.start();
        x.run(4000);
        x.p[0].s->leave(x.now, Bye::mode);
        x.run(200);
        CHECK(x.p[1].s->bye() == Bye::mode);
    }
    {   // the line is cut for two seconds: the game waits and goes on; cut for good: it ends by itself
        World w({20, 2, 0, 0});
        w.start();
        w.run(6000);
        const std::uint32_t before = w.p[0].frame;
        w.cut = true; w.run(2000);
        CHECK(w.p[0].frame <= before + kMaxDelay + 2);
        w.cut = false; w.run(3000);
        CHECK(w.p[0].frame > before + 120 && w.same());
        w.cut = true; w.run(9000);
        CHECK(w.p[0].s->bye() == Bye::lost && w.p[1].s->bye() == Bye::lost);
    }
    for (const Line &bad : {Line{220, 20, 0, 0}, Line{30, 6, .25, .1}}) {  // a line nobody can play on is refused
        World w(bad);
        w.start();
        w.run(4000);
        std::printf("  bad line %.0f ms: %d %d, %.0f ms, %.2f lost, %d answers; refusal %s %s\n", bad.one_way, (int)w.p[0].s->phase(), (int)w.p[1].s->phase(), w.p[0].s->line().rtt_ms, w.p[0].s->line().loss, w.p[0].s->line().samples, name(w.p[0].s->refusal()), name(w.p[1].s->refusal()));
        CHECK(w.p[0].s->refusal() == Refusal::connection && w.p[1].s->refusal() == Refusal::connection);
    }
    {   // what a changed program of the other player could write, in its own closed line: noise, pieces, and whole packets with absurd contents
        World w({20, 2, 0, 0}, 6);
        w.start();
        w.run(4000);
        std::mt19937 r(3);
        for (int n = 0; n < 200000; ++n) {
            std::vector<std::uint8_t> d;
            if (n % 2) {
                d.resize(r() % 600);
                for (auto &x : d) x = static_cast<std::uint8_t>(r());
                if (!d.empty() && (d[0] == static_cast<std::uint8_t>(Type::bye) || d[0] == static_cast<std::uint8_t>(Type::refuse))) d[0] = 0;  // these two it may say
            } else {
                Packet p;
                static constexpr Type kTypes[] = {Type::hello, Type::ping, Type::pong, Type::propose, Type::accept, Type::input, Type::want_rematch};
                p.type = kTypes[r() % 7];
                p.host = r() & 1, p.least = static_cast<std::uint8_t>(r()), p.id = w.p[1].set.id;
                p.match = static_cast<std::uint8_t>(r() % 4);
                p.seq = r(); p.ack = r(); p.first = n % 4 ? r() : w.p[0].frame + 500 + r() % 1000; p.hash_frame = ~0u;
                p.lead = static_cast<std::int16_t>(r());
                p.decision = {Method::delay, static_cast<std::uint8_t>(r()), static_cast<std::uint8_t>(r())};
                p.inputs.resize(r() % (kMaxInputs + 1));
                d = encode(p);
            }
            w.p[0].s->receive(w.now, d);
        }
        CHECK(w.p[0].s->rejected() > 90000);
        w.air.clear();  // the answers to all that
        w.run(1000);
        CHECK(w.p[0].s->phase() == Phase::playing);
    }
    // IronNet Adaptive: the line and the slower computer decide
    const Capability fast{6200, 3000, 700}, slow{15000, 9000, 2000}, none{9000, 0, 0};
    struct Case { const char *name; LinkStats l; Capability a, b; bool rb; };
    for (const Case &c : {Case{"LAN", {1, .3, 0, 40}, fast, fast, true}, {"40 ms, two fast ones", {40, 4, 0, 40}, fast, fast, true}, {"100 ms, two fast ones", {100, 8, 0, 40}, fast, fast, true},
                          {"100 ms, one slow", {100, 8, 0, 40}, fast, slow, true}, {"100 ms, no rollback", {100, 8, 0, 40}, fast, none, true}, {"150 ms with losses", {150, 15, .04, 40}, fast, fast, true}, {"300 ms", {300, 30, 0, 40}, fast, slow, true}}) {
        const auto d = decide(c.l, c.a, c.b, 1, c.rb), e = decide(c.l, c.b, c.a, 1, c.rb);
        CHECK(d == e);
        std::printf("  %-24s %s", c.name, d ? "" : "refused\n");
        if (d) std::printf("%s, delay %d, back %d\n", d->method == Method::delay ? "delay" : "rollback", d->delay, d->rollback);
    }
    CHECK(decide({1, .3, 0, 40}, fast, fast)->delay == 1 && decide({1, .3, 0, 40}, fast, fast)->method == Method::delay);
    CHECK(decide({100, 8, 0, 40}, fast, fast)->method == Method::rollback);
    CHECK(decide({100, 8, 0, 40}, fast, slow)->method == Method::delay);
    CHECK(decide({100, 8, 0, 40}, fast, fast, 1, false)->method == Method::delay);
    CHECK(!decide({300, 30, 0, 40}, fast, slow));
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
