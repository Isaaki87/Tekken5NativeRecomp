// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet. The session on a simulated line and clock (delay, jitter, losses, repeats, packets out of order; no waiting); the cryptography
// against published results; the invitation; and the whole line on this computer's own address, 127.0.0.1, with somebody hostile on it.
#include "ironnet/link/link.hpp"
#include "ironnet/server/server.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <random>
#include <thread>
#include <tuple>

using namespace ironnet;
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
            s.id.title = kTekken5;
            s.id.edition = 1;
            s.id.engine = 11;
            s.id.game = 22;
            s.terms = Terms{static_cast<std::uint8_t>(i ? 1 : 3), 1, 1, 9};
            s.fits = [](const Terms &t) { return t[0] < 10; };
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
            if (fights && s.settle(q.frame, q.frame / 600 % 2 == 1)) changes[&q - p].emplace_back(q.frame, s.decision().delay);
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
            if (const auto d = fighting || q.frame % 120 ? std::nullopt : s.better()) s.order(*d);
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

    {   // Noise_IK_25519_AESGCM_SHA256, of the same collection
        KeyPair me, server;
        CHECK(pair_from(block("e61ef9919cde45dd5f82166404bd08e38bceb5dfdfded0a34c8df7ed542214d1"), me) && pair_from(block("4a3acbfdb163dec651dfa3194dece676d437029c62a408b4c5ea9114246e4893"), server));
        CHECK(hex(server.open) == "31e0303fd6418d2f8c0e78b91f22e8caed0fbe48656dcf4767e4834f701b8f62");
        KnownHandshake c(me, server.open, prologue, &i), s(server, prologue, &r);
        const Bytes k1 = c.write(unhex("4c756477696720766f6e204d69736573"));
        CHECK(hex(k1) == "ca35def5ae56cec33dc2036731ab14896bc4c75dbb07a61f879f8e3afa4c79444e417bc55c7a8166c993356c1be41ef67818a292426f301556c7f26b21d25ddb097153891a9a956cff47b83e63ad8d701c1342c209cff1ca5ecd43402762ac249e3bd3a4c0a145fe07cb5dae28ea13a3");
        CHECK(s.read(k1, got) && hex(got) == "4c756477696720766f6e204d69736573" && s.other() == me.open);
        const Bytes k2 = s.write(unhex("4d757272617920526f746862617264"));
        CHECK(hex(k2) == "95ebc60d2b1fa672c1f46a8aa265ef51bfe38e7ccb39ec5be34069f144808843af2ccf9972e22afc67aeafcd25162f7f98c363b7762e3e4cb7d272e39f27a5");
        CHECK(c.read(k2, got) && hex(got) == "4d757272617920526f746862617264");
        CHECK(hex(seal(c.send_key(), 0, {}, unhex("462e20412e20486179656b"))) == "66acfc92e3197de166809e6d4d5d003dcc819a84bc3522ca53c9d9");
        CHECK(hex(seal(s.send_key(), 0, {}, unhex("4361726c204d656e676572"))) == "71f89aa6533a6de70b0826864dd75f60806ee40170c16290189eb3");
        for (std::size_t bit = 0; bit < k1.size() * 8; bit += 9) {  // one bit changed anywhere: it does not enter
            Bytes bad = k1;
            bad[bit / 8] ^= static_cast<std::uint8_t>(1u << (bit % 8));
            KnownHandshake e(server, prologue);
            CHECK(!e.read(bad, got) || bit == 255);  // the highest bit of a key is not looked at, and the hash notices all the same
        }
        KeyPair false_one;
        CHECK(make_pair(false_one));
        KnownHandshake f(false_one, prologue), g(me, server.open, prologue);
        CHECK(!f.read(g.write({}), got));  // who has not the server's key cannot answer for it
    }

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
        i.title = static_cast<std::uint8_t>(1 + r() % 3), i.edition = static_cast<std::uint8_t>(1 + r() % 2);
        for (std::size_t k = 0; k <= r() % kMaxAddresses && k < kMaxAddresses; ++k) i.at.push_back({static_cast<std::uint32_t>(r() % 0xDFFFFFFF) + 1, static_cast<std::uint16_t>(1 + r() % 65535)});
        for (auto &b : i.secret) b = static_cast<std::uint8_t>(r());
        std::string t = write(i);
        CHECK(read(t, o, problem) && o.at == i.at && o.secret == i.secret && o.title == i.title && o.edition == i.edition && o.psk() == i.psk());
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

// A meeting server and its players on a network of paper: each has its own distance to the server, and packets may be lost.
struct Town {
    struct Someone { Address at; KeyPair key; std::unique_ptr<DirectoryClient> c; double way = 10; bool here = true; };
    KeyPair key;
    std::unique_ptr<DirectoryServer> server;
    std::vector<std::unique_ptr<Someone>> p;
    std::multimap<double, std::tuple<Address, Address, Bytes>> air;
    Address home{0xCB007101, kDirectoryPort};
    double now = 0, loss = 0;
    std::uint64_t to_strangers = 0;
    std::mt19937_64 r{4};
    explicit Town(Limits l = {}) { make_pair(key); server = std::make_unique<DirectoryServer>(key, l, [this](const Address &to, const Bytes &b) { send(home, to, b); }); }
    double way(const Address &a) { for (const auto &x : p) if (x->at == a) return x->way; return 1; }
    void send(const Address &from, const Address &to, const Bytes &b) {
        if (std::uniform_real_distribution<double>(0, 1)(r) < loss) return;
        air.emplace(now + way(from == home ? to : from), std::tuple{from, to, b});
    }
    Someone &add(std::uint32_t ip, std::uint16_t port, double distance, const std::string &name, int edition = 1, const Block *pinned = nullptr) {
        p.push_back(std::make_unique<Someone>());
        Someone &s = *p.back();
        s.at = {ip, port}, s.way = distance;
        make_pair(s.key);
        again(s, name, edition, pinned);
        return s;
    }
    void again(Someone &s, const std::string &name, int edition = 1, const Block *pinned = nullptr) {
        const Address at = s.at;
        s.c = std::make_unique<DirectoryClient>(Lookup(text(home).substr(0, text(home).find(':')), home.port), pinned ? *pinned : key.open, s.key, [this, at](const Address &to, const Bytes &b) { send(at, to, b); });
        s.c->wish.id.title = kTekken5, s.c->wish.id.edition = static_cast<std::uint8_t>(edition), s.c->wish.id.engine = static_cast<std::uint64_t>(edition), s.c->wish.name = name, s.c->wish.version = "1.0";
    }
    void run(double ms) {
        for (const double end = now + ms; now < end; now += 5) {
            for (const auto &x : p) if (x->here) x->c->tick(now);
            server->tick(now);
            while (!air.empty() && air.begin()->first <= now) {
                const auto [from, to, b] = std::move(air.extract(air.begin()).mapped());
                if (to == home) { server->receive(now, b, from); continue; }
                bool known = false;
                for (const auto &x : p) if (x->here && x->at == to) known = true, x->c->receive(now, b, from);
                if (!known) ++to_strangers;
            }
        }
    }
};
using In = DirectoryClient::State;

// One server for several games: nobody sees, enters, is paired with or is counted among the players of another one.
void several_games() {
    Town t;
    auto &five = t.add(0x51000001, 5001, 12, "Ana"), &tag = t.add(0x52000001, 5002, 20, "Beto"), &four = t.add(0x53000001, 5003, 30, "Carla"), &tag2 = t.add(0x54000001, 5004, 15, "Dani");
    tag.c->wish.id.title = tag2.c->wish.id.title = kTekkenTag, four.c->wish.id.title = kTekken4;
    Secret secret;
    random_bytes(secret);
    Report &room = five.c->wish;
    room.want = Want::room, room.place = Place::open, room.secret = secret, room.room = room_of(secret);
    t.run(6000);
    CHECK(five.c->online() == 1 && tag.c->online() == 2 && four.c->online() == 1 && tag.c->rooms().empty() && four.c->rooms().empty());
    tag.c->wish.want = Want::enter, tag.c->wish.room = room.room, tag.c->hurry();  // knowing its name does not help
    t.run(400);
    CHECK(!tag.c->meet() && !five.c->meet() && tag.c->standing() == Standing::no_room);
    for (auto *x : {&five, &tag, &four}) x->c->wish.want = Want::quick, x->c->hurry();
    t.run(15000);
    CHECK(!five.c->meet() && !tag.c->meet() && !four.c->meet());
    tag2.c->wish.want = Want::quick, tag2.c->hurry();
    t.run(4000);
    const auto a = tag.c->meet(), b = tag2.c->meet();
    CHECK(a && b && a->token == b->token && !five.c->meet() && !four.c->meet());
    Limits only;
    only.titles = {kTekken5, kTekken4};
    Town u(only);
    auto &yes = u.add(0x51000001, 5001, 12, "Ana"), &no = u.add(0x52000001, 5002, 20, "Beto");
    no.c->wish.id.title = kTekkenTag, no.c->wish.want = Want::quick;
    u.run(3000);
    CHECK(yes.c->standing() == Standing::fine && no.c->standing() == Standing::other_game && yes.c->online() == 1);
}

void meetings() {
    {   // the line that says where a server is, and the three kinds of invitation
        ServerLine s, t;
        s.host = "meet.example.org", s.port = 6000;
        random_bytes(s.key);
        std::string w = write(s);
        CHECK(read(w, t) && t.host == s.host && t.port == 6000 && t.key == s.key);
        CHECK(!read("meet.example.org:6000", t) && !read("a b/" + w.substr(w.find('/') + 1), t) && !read("x:0/" + w.substr(w.find('/') + 1), t));
        w[w.size() - 20] = w[w.size() - 20] == 'A' ? 'B' : 'A';
        CHECK(!read(w, t));
        CHECK(mark_text(0) == "000-000" && mark_text(0x3FFFFFFF) == "ZZZ-ZZZ");
        Invite i, o;
        std::string problem;
        i.way = Way::meeting, i.title = kTekkenTag, i.edition = 2, i.server = 0xDEADBEEF;
        random_bytes(i.secret);
        CHECK(read(write(i), o, problem) && o.way == Way::meeting && o.title == kTekkenTag && o.edition == 2 && o.server == i.server && o.secret == i.secret && o.room == room_of(i.secret));
        i.way = Way::listed, i.room = 0x123456789ABCDEFull;
        CHECK(read(write(i), o, problem) && o.way == Way::listed && o.room == i.room && o.secret == Secret{});
    }
    Town t;
    auto &ana = t.add(0x51000001, 5001, 12, "Ana"), &beto = t.add(0x52000001, 5002, 20, "Beto"), &caro = t.add(0x53000001, 5003, 30, "Carla", 2);
    Secret secret;
    random_bytes(secret);
    Report &room = ana.c->wish;
    room.want = Want::room, room.place = Place::open, room.secret = secret, room.room = room_of(secret), room.local = {{0xC0A80105, 5305}};
    t.run(3000);
    CHECK(ana.c->state() == In::in && beto.c->state() == In::in && beto.c->online() == 3);
    CHECK(beto.c->rooms().size() == 1 && beto.c->rooms()[0].name == "Ana" && beto.c->rooms()[0].match == Refusal::none && std::abs(beto.c->rooms()[0].ping - 64) < 25);
    CHECK(caro.c->rooms().size() == 1 && caro.c->rooms()[0].match == Refusal::edition);
    CHECK(beto.c->rooms()[0].mark == player_mark(ana.key.open) && ana.c->rooms().empty());
    const std::uint64_t listed = beto.c->rooms()[0].room;
    beto.c->wish.want = Want::enter, beto.c->wish.room = listed, beto.c->hurry();
    t.run(400);
    const auto mb = beto.c->meet(), ma = ana.c->meet();
    CHECK(mb && ma && ma->host && !mb->host && mb->secret == secret && mb->at == std::vector<Address>{ana.at} && ma->at == std::vector<Address>{beto.at} && mb->name == "Ana" && ma->token == mb->token);  // her home address is not for somebody from outside
    beto.c->ended(mb->token, How::poor);
    t.run(200);
    room.place = Place::closed, ana.c->hurry();  // private: it is not in the list, and who enters gets no secret from here
    beto.c->wish.want = Want::look, beto.c->hurry();
    t.run(2500);
    CHECK(beto.c->rooms().empty());
    t.run(4000);
    beto.c->wish.want = Want::enter, beto.c->hurry();
    t.run(400);
    const auto mp = beto.c->meet();
    CHECK(mp && mp->secret == Secret{});
    beto.c->wish.room = 12345, beto.c->ended(mp->token, How::no_connection);
    t.run(300);
    CHECK(beto.c->standing() == Standing::no_room);
    // Somebody else says the room is theirs: it goes on being of its owner.
    auto &eva = t.add(0x54000001, 5004, 5, "Eva");
    eva.c->wish.want = Want::room, eva.c->wish.place = Place::open, eva.c->wish.room = listed;
    t.run(1500);
    CHECK(eva.c->standing() == Standing::taken && ana.c->standing() == Standing::fine);
    ana.c->leave(), ana.here = false;
    beto.c->wish.want = Want::look, beto.c->hurry();
    eva.c->wish.want = Want::look;
    t.run(3500);
    CHECK(t.server->stats().rooms == 0 && beto.c->online() == 3);
    beto.here = false;  // without a word
    t.run(13500);
    CHECK(eva.c->online() == 2);

    // Another program in the place of the server: nobody takes it for it.
    Block other = t.key.open;
    other[3] ^= 1;
    auto &wary = t.add(0x55000001, 5005, 5, "Wary", 1, &other);
    t.run(6000);
    CHECK(wary.c->state() == In::unreachable);
}

// Quick matches: near ones first, each with its own game, the same player never twice, and no end to trying when a line is bad.
void quick_ones() {
    Town t;
    t.loss = .1;
    std::mt19937 r(8);
    std::vector<Town::Someone *> all;
    for (int i = 0; i < 60; ++i) {
        auto &s = t.add(0x60000000u + static_cast<std::uint32_t>(i), 5000, 5 + r() % 60, "P" + std::to_string(i), 1 + i % 2);
        s.c->wish.want = Want::quick;
        all.push_back(&s);
    }
    std::map<std::uint32_t, std::vector<std::pair<int, Meeting>>> by;
    std::vector<int> times(60), playing(60);
    double last = 0;
    for (int step = 0; step < 300; ++step) {
        t.run(100);
        for (int i = 0; i < 60; ++i)
            while (const auto m = all[static_cast<std::size_t>(i)]->c->meet()) {
                by[m->token].emplace_back(i, *m);
                auto &x = *all[static_cast<std::size_t>(i)];
                ++times[static_cast<std::size_t>(i)];
                CHECK(!playing[static_cast<std::size_t>(i)]);
                if (times[static_cast<std::size_t>(i)] == 1 && i < 20) { x.c->ended(m->token, How::poor); continue; }  // some do not like the first
                last = t.now;
            }
        for (auto &[token, two] : by)
            if (two.size() == 2 && times[static_cast<std::size_t>(two[0].first)] && !(playing[static_cast<std::size_t>(two[0].first)] || playing[static_cast<std::size_t>(two[1].first)])) {
                const auto liked = [&](int i) { return !(i < 20 && by[token].size() && times[static_cast<std::size_t>(i)] == 1); };
                if (!liked(two[0].first) || !liked(two[1].first)) continue;
                for (const auto &[i, m] : two) playing[static_cast<std::size_t>(i)] = 1, all[static_cast<std::size_t>(i)]->c->ended(token, How::playing), all[static_cast<std::size_t>(i)]->c->leave(), all[static_cast<std::size_t>(i)]->here = false;
            }
    }
    std::map<std::pair<int, int>, int> again;
    for (const auto &[token, two] : by) {
        CHECK(two.size() <= 2);
        if (two.size() != 2) continue;
        const auto &[i, a] = two[0];
        const auto &[j, b] = two[1];
        CHECK(i % 2 == j % 2 && a.host != b.host && a.secret == b.secret && a.secret != Secret{} && a.at[0] == all[static_cast<std::size_t>(j)]->at && b.at[0] == all[static_cast<std::size_t>(i)]->at);
        CHECK(++again[std::minmax(i, j)] == 1);  // not again with who has just failed
    }
    const int play = static_cast<int>(std::count(playing.begin(), playing.end(), 1));
    std::printf("  quick: %d of 60 playing, the last pair after %.1f s, %zu meetings\n", play, last / 1000, by.size());
    CHECK(play >= 54);

    Town u;  // one person with both editions looking at once, two who have one each: a single meeting for that person
    auto &a1 = u.add(0x70000001, 1, 10, "Ana", 1);
    auto &a2 = u.add(0x70000001, 2, 10, "Ana", 2);
    a2.key = a1.key, u.again(a2, "Ana", 2);
    auto &b = u.add(0x70000002, 1, 10, "B", 1), &c = u.add(0x70000003, 1, 10, "C", 2);
    for (auto *x : {&a1, &a2, &b, &c}) x->c->wish.want = Want::quick;
    u.run(4000);
    const bool one = a1.c->meet().has_value(), two = a2.c->meet().has_value();
    CHECK(one != two && b.c->meet().has_value() == one && c.c->meet().has_value() == two);
    u.run(1000);
    CHECK(b.c->online() == 3);

    Town v;  // far ones wait for somebody nearer, but not for ever; and a public room is good for who wants a quick match
    auto &f = v.add(0x71000001, 1, 90, "F"), &g = v.add(0x71000002, 1, 90, "G");
    f.c->wish.want = g.c->wish.want = Want::quick;
    v.run(9000);
    CHECK(!f.c->meet());
    v.run(25000);
    CHECK(f.c->meet().has_value() && g.c->meet().has_value());
    Town w;
    auto &h = w.add(0x72000001, 1, 10, "H"), &i = w.add(0x72000002, 1, 10, "I");
    h.c->wish.want = Want::room, h.c->wish.place = Place::open, h.c->wish.secret.fill(7), h.c->wish.room = room_of(h.c->wish.secret);
    i.c->wish.want = Want::quick;
    w.run(4500);
    const auto mh = h.c->meet(), mi = i.c->meet();
    CHECK(mh && mi && mh->host && !mi->host && mi->secret == h.c->wish.secret);
}

// Who wants to do harm: false addresses, floods, rubbish, repeated packets, thousands of connections, somebody else's line.
void hostile() {
    Limits l;
    l.clients = 50, l.words = {"badword"};
    Town t(l);
    auto &ana = t.add(0x51000001, 5001, 1, "Ana");
    t.run(1000);
    std::mt19937_64 r(3);
    std::size_t out = 0, in = 0;
    KeyPair k;
    make_pair(k);
    DirectoryServer s(t.key, l, [&](const Address &, const Bytes &b) { out += b.size(); });
    for (int n = 0; n < 100000; ++n) {  // greetings with false addresses: less comes out than goes in, and nobody is kept
        Bytes d(n % 3 ? kCallSize : r() % 300);
        for (auto &x : d) x = static_cast<std::uint8_t>(r());
        if (n % 3 && d.size() > 4) d[0] = 'I', d[1] = 'R', d[2] = 'D', d[3] = static_cast<std::uint8_t>(n % 7 ? 1 : 4), d[4] = n % 50 ? kDirectoryVersion : 9;
        in += d.size();
        s.receive(n * .01, d, {static_cast<std::uint32_t>(r()), static_cast<std::uint16_t>(1 + r() % 60000)});
    }
    std::printf("  flood: %zu KB in, %zu KB out, %zu kept\n", in / 1024, out / 1024, s.stats().clients);
    CHECK(out * 3 < in && s.stats().clients == 0 && s.stats().calls == 0);

    // A true greeting, heard by another and sent again from its own address: the cookie is not for it.
    std::vector<Bytes> sent;
    DirectoryClient spy(Lookup("203.0.113.1", kDirectoryPort), t.key.open, k, [&](const Address &, const Bytes &b) { sent.push_back(b); });
    const Address mine{0x50000001, 9}, his{0x50000002, 9};
    std::vector<std::pair<Address, Bytes>> said;
    DirectoryServer q(t.key, l, [&](const Address &to, const Bytes &b) { said.emplace_back(to, b); });
    spy.tick(0);
    q.receive(1, sent.back(), mine);
    spy.receive(2, said.back().second, t.home);
    const Bytes good = sent.back();
    q.receive(3, good, his);
    CHECK(q.stats().clients == 0 && said.back().first == his && said.back().second.size() == 28);
    q.receive(4, good, mine);
    CHECK(q.stats().clients == 1 && said.back().second[3] == static_cast<std::uint8_t>(Dir::answer));
    q.receive(70000, good, mine);  // and it gets old
    CHECK(said.back().second.size() == 28);

    // One address with many players, and a full house.
    int inside = 0;
    for (int i = 0; i < 20; ++i) t.add(0x52000001, static_cast<std::uint16_t>(6000 + i), 1, "X");
    t.run(25000);
    for (const auto &x : t.p) if (x->at.ip == 0x52000001) inside += x->c->state() == In::in;
    CHECK(inside == l.per_address);
    for (std::uint32_t i = 0; i < 60; ++i) t.add(0x53000000 + i, 7000, 1, "Y");
    t.run(6000);
    CHECK(t.server->stats().clients == 50 && ana.c->state() == In::in);  // who was inside is still there
    bool told = false;
    for (const auto &x : t.p) told = told || (x->c->state() == In::refused && x->c->refusal() == 1);
    CHECK(told);

    // One who talks without end is listened to five times a second; and one who knows a player's address cannot talk for it.
    const auto before = t.server->stats();
    for (int i = 0; i < 2000; ++i) { ana.c->hurry(); ana.c->tick(t.now); t.run(0); }
    t.run(1000);
    CHECK(t.server->stats().limited > before.limited + 1500 && ana.c->state() == In::in);
    for (int i = 0; i < 20000; ++i) {
        Bytes d(4 + r() % 400);
        for (auto &x : d) x = static_cast<std::uint8_t>(r());
        d[0] = 'I', d[1] = 'R', d[2] = 'D', d[3] = static_cast<std::uint8_t>(1 + r() % 5);
        t.server->receive(t.now, d, ana.at);
        ana.c->receive(t.now, d, t.home);
    }
    t.run(2000);
    CHECK(ana.c->state() == In::in);

    // What a changed program could say, well closed.
    Report p;
    News n;
    for (int i = 0; i < 200000; ++i) {
        Bytes d = i % 2 ? encode(Report{}) : encode(News{1, Standing::fine, 1, 1, 0, 1, true, 5, Meeting{1, true, {}, {{1, 1}}, 7, 1, "x"}, {Listed{1, 1, Refusal::none, 1, 1, "1", "x"}}});
        for (int c = 0; c < 4; ++c) d[r() % d.size()] = static_cast<std::uint8_t>(r());
        if (i % 5 == 0) d.resize(r() % (d.size() + 20));
        if (decode(d, p)) CHECK(p.local.size() <= 3 && p.name.size() <= 60 && p.place <= Place::full);
        if (decode(d, n)) CHECK(n.rooms.size() <= kMaxListed && (!n.meeting || n.meeting->at.size() <= 5));
    }
    Town z(l);  // nicknames
    auto &a = z.add(0x51000001, 1, 1, "B4d W0rd"), &b = z.add(0x51000002, 1, 1, "www.x.com"), &c = z.add(0x51000003, 1, 1, "Looker"), &d = z.add(0x51000004, 1, 1, "\xC3\x91o\xC3\xB1o");
    for (auto *x : {&a, &b, &d}) { Report &w = x->c->wish; w.want = Want::room, w.place = Place::open; random_bytes(w.secret); w.room = room_of(w.secret); }
    z.run(3000);
    CHECK(c.c->rooms().size() == 3);
    for (const Listed &x : c.c->rooms()) CHECK(x.name.empty() || x.name == "\xC3\x91o\xC3\xB1o");
    for (int i = 0; i < 50; ++i) {  // rooms have an end for each one's screen
        auto &x = z.add(0x51000100u + static_cast<std::uint32_t>(i), 1, 1, "R" + std::to_string(i));
        Report &w = x.c->wish; w.want = Want::room, w.place = Place::open; random_bytes(w.secret); w.room = room_of(w.secret);
    }
    z.run(5000);
    CHECK(c.c->rooms().size() == kMaxListed * kMaxPages);
}

// The whole thing on this computer's own address: a server, and links that find each other by it, or by the local network.
void meeting_on_the_line() {
    constexpr std::uint32_t kHere = 0x7F000001;
    KeyPair key;
    make_pair(key);
    Udp su;
    std::string why;
    CHECK(su.open(kHere, 42320, why));
    DirectoryServer server(key, {}, [&](const Address &to, const Bytes &b) { su.send(to, b); });
    std::atomic<bool> end{false}, deaf{false};
    std::thread th([&] { Bytes d; Address from; while (!end) { su.wait(5); while (su.receive(d, from)) if (!deaf) server.receive(now_ms(), d, from); server.tick(now_ms()); } });
    const ServerLine line{"127.0.0.1", 42320, key.open};
    const auto settings = [](const char *name, std::uint8_t language) { Settings s; s.id.title = kTekken5, s.id.edition = 1, s.name = name, s.pings = 20, s.terms[0] = language, s.agree = [](const Terms &h, const Terms &g) { Terms t{}; t[0] = h[0] == g[0] ? h[0] : 1; return t; }; return s; };
    const auto until = [&](auto &&f, int ms = 9000) { for (int n = 0; n < ms / 5; ++n) { if (f()) return true; std::this_thread::sleep_for(std::chrono::milliseconds(5)); } return false; };
    const auto playing = [](Link &l) { return l.hold()->phase() == Phase::playing; };
    const auto seek = [&](Link &l, const char *name, std::uint8_t language, bool far, const std::vector<Address> &near) {
        Card c;
        c.place = Place::seeking, c.id.title = kTekken5, c.id.edition = 1, c.name = name;
        random_bytes(c.secret);
        KeyPair me;
        make_pair(me);
        Report w;
        w.want = Want::quick, w.id = c.id, w.name = name;
        if (far) l.reach(line, me, w);
        return l.seek(settings(name, language), c, near, kHere, {42331, 42332, 42333}, why);
    };
    {   // by the server alone
        Link a, b;
        CHECK(seek(a, "Ana", 3, true, {}) && seek(b, "Beto", 4, true, {}));
        const double t0 = now_ms();
        CHECK(until([&] { return playing(a) && playing(b); }));
        std::printf("  quick match by the server: %.1f s\n", (now_ms() - t0) / 1000);
        auto x = a.hold();
        auto y = b.hold();
        CHECK(x->hosting() != y->hosting() && x->terms() == y->terms() && x->terms()[0] == 1 && a.secret(x) == b.secret(y) && x->decision() == y->decision());
    }
    if (su.has_six()) {  // the same with true IPv6: the server and the other player, only by ::1
        Link a, b;
        Address one{0, 42320, {}};
        one.six[15] = 1;
        for (Link *l : {&a, &b}) {
            KeyPair me;
            make_pair(me);
            Card c;
            c.place = Place::seeking, c.id.title = kTekken5, c.id.edition = 1;
            random_bytes(c.secret);
            Report w;
            w.want = Want::quick, w.id = c.id;
            l->reach(Lookup(Address{}, one), key.open, me, w);
            CHECK(l->seek(settings("Six", 3), c, {}, kHere, {42331, 42332, 42333}, why));
        }
        CHECK(until([&] { return playing(a) && playing(b); }));
        CHECK(a.peer().is_six() && is_loopback(a.peer()) && is_loopback(b.peer()));
        std::printf("  quick match by IPv6: %s\n", text(a.peer()).c_str());
    }
    for (const bool stops : {false, true}) {  // carried by the server, and what happens if it goes
        Link a, b;
        for (Link *l : {&a, &b}) {
            KeyPair me;
            make_pair(me);
            Card c;
            c.place = Place::seeking, c.id.title = kTekken5, c.id.edition = 1;
            random_bytes(c.secret);
            Report w;
            w.want = Want::quick, w.id = c.id, w.hide = true;
            l->reach(line, me, w);
            CHECK(l->seek(settings("Hidden", 3), c, {}, kHere, {42331, 42332, 42333}, why));
        }
        CHECK(until([&] { return playing(a) && playing(b); }));
        for (Link *l : {&a, &b}) {
            auto h = l->hold();
            CHECK(l->relayed(h) && !l->local_peer(h) && !l->same_computer(h));
        }
        if (!stops) continue;
        deaf = true;
        CHECK(until([&] { const bool x = a.hold()->phase() == Phase::closed; return x && b.hold()->phase() == Phase::closed; }, 20000));
        CHECK(a.hold()->bye() == Bye::lost);
        deaf = false;
    }
    std::vector<Address> near;
    for (std::uint16_t p = 42331; p < 42334; ++p) near.push_back({kHere, p});
    {   // without any server, by the local network; three of them: two play and the other goes on looking
        Link a, b, c;
        CHECK(seek(a, "Ana", 3, false, near) && seek(b, "Beto", 3, false, near) && seek(c, "Carla", 3, false, near));
        const double t0 = now_ms();
        CHECK(until([&] { return playing(a) + playing(b) + playing(c) == 2; }, 20000));
        std::printf("  quick match by the local network: %.1f s\n", (now_ms() - t0) / 1000);
        for (Link *l : {&a, &b, &c}) if (playing(*l)) CHECK(l->hold()->terms()[0] == 3);
        Link d;
        CHECK(seek(d, "Dani", 3, false, near));
        CHECK(until([&] { return playing(a) + playing(b) + playing(c) + playing(d) == 4; }, 25000));
    }
    {   // a public room: who enters and does nothing does not close it, the next one plays; and the server can go in the middle of the match
        Invite room;
        room.title = kTekken5, room.edition = 1;
        random_bytes(room.secret);
        Settings h = settings("Sala", 5);
        h.host = true;
        KeyPair mh, mg;
        make_pair(mh), make_pair(mg);
        Report w;
        w.want = Want::room, w.place = Place::open, w.secret = room.secret, w.room = room_of(room.secret), w.id = h.id, w.name = h.name;
        Link host, bad, good;
        host.reach(line, mh, w);
        Card c;
        c.place = Place::open, c.id = h.id, c.secret = room.secret;
        host.announce(c);
        host.keep();
        CHECK(host.host(room, h, kHere, 42335, why));
        CHECK(until([&] { return server.stats().rooms == 1; }));
        Invite in;
        in.way = Way::listed, in.edition = 1, in.room = w.room;
        const auto enter = [&](Link &l, const char *name, std::uint64_t engine) {
            Settings g = settings(name, 1);
            g.id.engine = engine;
            Report e;
            e.want = Want::enter, e.room = in.room, e.id = h.id, e.name = name;
            KeyPair me;
            make_pair(me);
            l.reach(line, me, e);
            return l.join(in, g, kHere, why);
        };
        CHECK(enter(bad, "Otro", 99));  // it says one thing to the server and is another
        CHECK(until([&] { return bad.hold()->phase() == Phase::closed; }));
        CHECK(until([&] { return host.turn(host.hold()) == 1; }) && !host.connected());
        CHECK(enter(good, "Bueno", 0));
        CHECK(until([&] { return playing(host) && playing(good); }));
        CHECK(good.hold()->terms()[0] == 5);
        CHECK(good.hold()->peer_name() == "Sala");
        deaf = true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1200));
        CHECK(playing(host) && playing(good) && until([&] { return server.stats().rooms == 0; }, 12000));
    }
    end = true;
    th.join();
}

// Two links, each with its thread, and a third program that has not been invited.
void real_line() {
    constexpr std::uint32_t kHere = 0x7F000001;
    Settings h, g;
    h.host = true;
    h.id.title = g.id.title = kTekken5, h.id.edition = g.id.edition = 1;
    h.pings = g.pings = 20;
    Invite room;
    room.title = kTekken5, room.edition = 1;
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
            Bytes d{'I', 'R', 'N', static_cast<std::uint8_t>(1 + r() % 3)};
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
    n.card.place = Place::closed, n.card.id.title = kTekken5, n.card.id.edition = 1, n.card.secret.fill(9), n.card.name = "Ana", n.card.version = "1.0";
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
        c.place = place, c.id.title = kTekken5, c.id.edition = 1, c.id.engine = 1, c.name = "P" + std::to_string(i);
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
        if (k % 4 == 1) d[0] = 'I', d[1] = 'R', d[2] = 'N', d[3] = static_cast<std::uint8_t>(4 + r() % 2), d[4] = 1;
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
        h.id.title = g.id.title = kTekken5, h.id.edition = g.id.edition = 1;
        h.pings = g.pings = 5;
        Invite room;
        room.title = kTekken5, room.edition = 1;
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
        Nearby look(99, {Place::player, h.id, {}, "1", "x"}, {{kHere_, port}}, [&](const Address &a, const Bytes &b) { u.send(a, b); });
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
        Invite i{Way::direct, kTekken5, 1, {look.found()[0].at}, look.found()[0].card.secret};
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
    room.title = kTekken5, room.edition = 1;
    Link quiet;
    std::string why;
    CHECK(quiet.host(room, h, kHere_, 42315, why));
    Udp u;
    CHECK(u.open(kHere_, 0, why));
    u.send({kHere_, 42315}, encode({kAsk, 5, 5, {Place::player, {kProtocol, kTekken5, 1}, {}, "", ""}}));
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
        w.p[0].s->order({Method::delay, kMaxDelay + 1, 0}); w.p[1].s->order({Method::delay, 3, 0}); w.p[0].s->order({Method::rollback, 1, 2});  // out of range, a guest, and a method nobody has allowed: nothing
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

int main(int c, char **) {
    several_games();
    change_of_delay();
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    cryptography();
    invitations();
    around();
    announced();
    meetings();
    quick_ones();
    hostile();
    meeting_on_the_line();
    if (c > 1) { std::printf("%d checks, %d failed\n", checks, failures); return failures != 0; }  // any argument: without the long ones of the line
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
    for (int what = 0; what < 7; ++what) {  // every difference is refused with its reason
        World w({10, 0, 0, 0});
        Identity &i = w.p[1].set.id;
        const Refusal want[] = {Refusal::protocol, Refusal::edition, Refusal::engine, Refusal::game, Refusal::cheats, Refusal::terms, Refusal::title};
        switch (what) {
        case 0: i.protocol = 9; break; case 1: i.edition = 2; break; case 2: ++i.engine; break; case 3: ++i.game; break; case 4: i.cheats = 1; break;
        case 5: w.p[0].set.terms[0] = 77; break; case 6: i.title = kTekken4; break;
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
        CHECK(g.terms() == h.terms() && g.terms()[0] == 3);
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
    // IronNet Adaptive: the line, the slower computer and how it would be seen decide
    {
        const Capability fast{6200, 3000, 700, 2000, 0, 30}, slow{15000, 9000, 2000, 2000, 0, 30}, none{9000, 0, 0};
        const Capability seen_late{6200, 3000, 700, 9000, 0, 30}, never_looks{6200, 3000, 700, 9000, 0, 0}, tired{6200, 3000, 700, 2000, 40, 0};
        const Allowed delay{Wish::delay, 1}, adaptive{Wish::adaptive, 1}, asked{Wish::rollback, 1};
        const LinkStats lan{1, .3, 0, 40}, far{100, 8, 0, 40}, lossy{150, 15, .04, 40}, awful{300, 30, 0, 40};
        struct Case { const char *name; LinkStats l; Capability a, b; Allowed w; };
        for (const Case &c : {Case{"LAN", lan, fast, fast, adaptive}, {"40 ms", {40, 4, 0, 40}, fast, fast, adaptive}, {"100 ms, two fast ones", far, fast, fast, adaptive}, {"100 ms, one slow", far, fast, slow, adaptive},
                              {"100 ms, one not measured", far, fast, none, adaptive}, {"100 ms, pictures late", far, fast, seen_late, adaptive}, {"100 ms, late but for free", far, never_looks, never_looks, adaptive},
                              {"100 ms, late already", far, fast, tired, adaptive}, {"100 ms, asked for", far, seen_late, seen_late, asked}, {"100 ms, asked, unknown", far, none, none, asked},
                              {"150 ms with losses", lossy, fast, fast, adaptive}, {"300 ms", awful, fast, slow, adaptive}}) {
            const auto d = decide(c.l, c.a, c.b, 1, c.w), e = decide(c.l, c.b, c.a, 1, c.w);
            CHECK(d == e);
            std::printf("  %-28s %s", c.name, d ? "" : "refused\n");
            if (d) std::printf("%s, delay %d, back %d, %.1f jerks a minute\n", d->method == Method::delay ? "delay" : "rollback", d->delay, d->rollback, jerks(c.a, c.b, *d, c.w.changes));
        }
        CHECK(decide(lan, fast, fast, 1, adaptive) == (Decision{Method::delay, 1, 0}));
        CHECK(decide(far, fast, fast, 1, adaptive)->method == Method::rollback);
        for (const Capability &c : {slow, none, tired, seen_late}) CHECK(decide(far, fast, c, 1, adaptive)->method == Method::delay);  // seen_late: nine jerks a minute
        CHECK(decide(far, never_looks, never_looks, 1, adaptive) == (Decision{Method::rollback, 3, 0}));    // one frame less and nothing to see
        CHECK(decide(far, seen_late, seen_late, 1, Allowed{Wish::adaptive, 1, 2, 40})->method == Method::rollback);  // somebody who hardly presses
        CHECK(decide(far, seen_late, seen_late, 1, asked)->method == Method::rollback && decide(far, none, none, 1, asked)->rollback == 1);
        CHECK(decide(far, fast, fast, 1, delay)->method == Method::delay);
        CHECK(!decide(awful, fast, slow, 1, adaptive));
        for (const Wish a : {Wish::delay, Wish::adaptive, Wish::rollback}) for (const Wish b : {Wish::delay, Wish::adaptive, Wish::rollback}) CHECK(together(a, b) == std::min(a, b));
        for (int rtt = 0; rtt < 300; rtt += 5) for (const int grace : {0, 1}) for (const Capability &c : {fast, seen_late, never_looks}) for (const Wish w : {Wish::adaptive, Wish::rollback}) {
            // It always covers the line, never asks for more than the computers can, rollback is never for nothing, and adaptive never jerks.
            const LinkStats l{static_cast<double>(rtt), rtt / 10., 0, 40};
            const auto with = decide(l, fast, c, 0, {w, grace}), without = decide(l, fast, c, 0, {Wish::delay, grace});
            if (with && without) CHECK(with->delay <= without->delay && with->delay + with->rollback + (with->method == Method::rollback ? grace : 0) >= without->delay);
            if (with && with->method == Method::rollback) CHECK(with->rollback <= 2 && with->rollback + grace >= 1 && (!without || with->delay < without->delay) && c.frame_us + c.restore_us + with->rollback * c.resim_us <= kFrameMs * 1000);
            if (with && w == Wish::adaptive) CHECK(jerks(fast, c, *with, 300) <= kJerks);
        }
    }
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
