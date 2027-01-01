// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "server.hpp"

#include <algorithm>
#include <cstring>
#include <unordered_set>

namespace t5::net {
namespace {
constexpr std::uint8_t kHead[3] = {'T', '5', 'D'};
constexpr double kSilence = 8000, kCookie = 30000, kMeeting = 20000, kAvoid = 300000, kFresh = 4000;
constexpr std::size_t kBuckets = 1 << 14;
// The longest a quick match looks for somebody near before somebody farther is good too: both pings to the server, added.
double reach(double waited) { return waited < 4000 ? 90 : waited < 10000 ? 160 : waited < 20000 ? 260 : 450; }
std::uint64_t short_key(const Block &k) { std::uint64_t v; std::memcpy(&v, k.data(), 8); return v; }
}

DirectoryServer::DirectoryServer(const KeyPair &me, const Limits &l, Send send) : me_(me), limits_(l), send_(std::move(send)),
    salt_([] { std::array<std::uint8_t, 8> r{}; random_bytes(r); std::uint64_t v; std::memcpy(&v, r.data(), 8); return v; }()),
    players_(16, Mix{salt_}), rooms_(16, Mix{salt_}), by_address_(16, Mix{salt_}), buckets_(kBuckets, Bucket{l.calls_burst, 0}), all_{l.calls_all, 0} {
    random_bytes(secret_);
}

bool DirectoryServer::take(Bucket &b, double now, double each, double burst) {
    b.left = std::min(burst, b.left + (now - b.at) * each / 1000);
    b.at = now;
    if (b.left < 1) return false;
    b.left -= 1;
    return true;
}

std::array<std::uint8_t, 16> DirectoryServer::cookie(double when, const Address &from, View greeting) const {
    const std::int64_t t = static_cast<std::int64_t>(when / kCookie);
    std::array<std::uint8_t, 8 + 4 + 2 + 32> m{};
    std::memcpy(m.data(), &t, 8), std::memcpy(m.data() + 8, &from.ip, 4), std::memcpy(m.data() + 12, &from.port, 2), std::memcpy(m.data() + 14, greeting.data(), 32);
    const Block h = hmac(secret_, m);
    std::array<std::uint8_t, 16> c;
    std::copy_n(h.begin(), 16, c.begin());
    return c;
}

// Nicknames with a forbidden word, or that are an advertisement, are left empty; the launcher then says "Player".
std::string DirectoryServer::shown(const std::string &name) const {
    std::string low;
    for (const char c : name) if (c != ' ' && c != '.' && c != '-' && c != '_') low += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c == '0' ? 'o' : c == '1' ? 'i' : c == '3' ? 'e' : c == '4' ? 'a' : c == '5' ? 's' : c);
    for (const std::string &w : limits_.words) if (!w.empty() && low.find(w) != std::string::npos) return {};
    for (const char *w : {"http", "www", "discordgg"}) if (low.find(w) != std::string::npos) return {};
    return name;
}

void DirectoryServer::no(const Address &to, View greeting, std::uint8_t why) {
    Bytes p{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::no)};
    p.insert(p.end(), greeting.begin(), greeting.begin() + 8);
    p.push_back(why);
    send_(to, p);
    ++stats_.limited;
}

void DirectoryServer::receive(double now, View d, const Address &from) {
    ++stats_.packets;
    if (d.size() < 5 || std::memcmp(d.data(), kHead, 3) || !from.port) { ++stats_.dropped; return; }
    if (d[3] == static_cast<std::uint8_t>(Dir::call)) {
        if (d.size() != kCallSize) { ++stats_.dropped; return; }
        return call(now, d.subspan(4), from);
    }
    Player *p = d[3] == static_cast<std::uint8_t>(Dir::talk) ? find(place(from)) : nullptr;
    Bytes plain;
    Report r;
    if (!p || !p->line.open(d.subspan(4), plain)) { ++stats_.dropped; return; }
    Bucket b{p->talk, p->talked};
    const bool may = take(b, now, limits_.talk_each, limits_.talk_burst);
    p->talk = b.left, p->talked = b.at;
    p->heard = now;
    if (!may) { ++stats_.limited; return; }
    if (!decode(plain, r)) { ++stats_.dropped; return; }
    talk(now, *p, r);
}

void DirectoryServer::call(double now, View body, const Address &from) {
    const View greeting = body.subspan(17);
    if (body[0] != kDirectoryVersion) return no(from, greeting, 2);
    const View given = body.subspan(1, 16);
    bool good = false;
    for (const double t : {now, now - kCookie}) good = good || (t >= 0 && !std::memcmp(given.data(), cookie(t, from, greeting).data(), 16));
    if (!good) {  // 28 bytes for 117: nobody can use this to shout at another
        Bytes p{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::cookie)};
        p.insert(p.end(), greeting.begin(), greeting.begin() + 8);
        const auto c = cookie(now, from, greeting);
        p.insert(p.end(), c.begin(), c.end());
        return send_(from, p);
    }
    // From here on it is really who is at that address; what follows costs something, so it is counted.
    if (!take(buckets_[Mix{salt_}(from.ip) % kBuckets], now, limits_.calls_each, limits_.calls_burst) || !take(all_, now, limits_.calls_all, limits_.calls_all)) { ++stats_.limited; return; }
    const std::uint64_t where = place(from);
    if (!find(where)) {
        if (players_.size() >= limits_.clients) return no(from, greeting, 1);
        if (const auto i = by_address_.find(from.ip); i != by_address_.end() && i->second >= limits_.per_address) return no(from, greeting, 3);
    }
    KnownHandshake h(me_, view(kDirectoryPrologue));
    Bytes plain;
    if (!h.read(greeting, plain)) { ++stats_.dropped; return; }
    const Bytes m = h.write({});
    if (m.empty()) return;
    std::uint64_t oldest = 0;
    int same = 0;
    double when = 1e300;
    for (const auto &[w, p] : players_) if (p->key == h.other() && w != where) if (++same; p->since < when) when = p->since, oldest = w;
    if (same >= limits_.per_player) forget(oldest);
    forget(where);
    auto p = std::make_unique<Player>();
    p->at = from, p->key = h.other(), p->mark = player_mark(p->key), p->line = Channel(h.send_key(), h.receive_key());
    p->since = p->heard = p->talked = now, p->talk = limits_.talk_burst;
    players_[where] = std::move(p);
    ++by_address_[from.ip];
    ++stats_.calls;
    Bytes a{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::answer)};
    a.insert(a.end(), m.begin(), m.end());
    send_(from, a);
}

void DirectoryServer::forget(std::uint64_t who) {
    const auto i = players_.find(who);
    if (i == players_.end()) return;
    const Player *gone = i->second.get();
    if (const auto r = rooms_.find(i->second->is.room); r != rooms_.end() && r->second == who) rooms_.erase(r);
    if (const auto a = by_address_.find(i->second->at.ip); a != by_address_.end() && --a->second <= 0) by_address_.erase(a);
    std::erase_if(mets_, [&](const Met &m) { return m.a == who || m.b == who; });
    std::erase(order_, gone);
    players_.erase(i);
}

bool DirectoryServer::met(std::uint64_t who) const { return std::any_of(mets_.begin(), mets_.end(), [&](const Met &m) { return m.a == who || m.b == who; }); }

void DirectoryServer::say(Player &p, const News &n) {
    Bytes b{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::talk)};
    const Bytes c = p.line.close(encode(n));
    b.insert(b.end(), c.begin(), c.end());
    send_(p.at, b);
}

void DirectoryServer::talk(double now, Player &p, const Report &r) {
    const std::uint64_t who = place(p.at);
    if (r.want == Want::leave) {
        if (r.met) ended(now, p, r.met, r.how);
        return forget(who);
    }
    if (p.spoken && r.seq <= p.is.seq) return;  // an older one that has come late
    if (p.is.room && (r.want != Want::room || r.room != p.is.room))
        if (const auto i = rooms_.find(p.is.room); i != rooms_.end() && i->second == who) rooms_.erase(i);
    p.spoken = true;
    p.is = r;
    p.is.name = shown(r.name);
    if (r.met) ended(now, p, r.met, r.how);
    p.standing = Standing::fine;
    if (r.want == Want::room) {
        if (!r.room) p.standing = Standing::taken;
        else if (const auto [i, mine] = rooms_.try_emplace(r.room, who); !mine && i->second != who) p.standing = Standing::taken, p.is.want = Want::look, p.is.room = 0;  // its first owner keeps it
    }
    if (r.want == Want::quick) {
        if (p.seeking < 0) p.seeking = now;
        if (now < p.wait_until) p.standing = Standing::wait;
    } else p.seeking = -1;
    if (r.want == Want::enter && !met(who)) {  // with a meeting already, they are on their way
        const auto i = rooms_.find(r.room);
        Player *host = i == rooms_.end() ? nullptr : find(i->second);
        if (!host || host == &p || host->is.place == Place::full || compare(host->is.id, r.id) != Refusal::none) p.standing = Standing::no_room;
        else if (!(p.entered_room == r.room && now - p.entered < 5000)) {  // once every five seconds, and the host never has more than four at the door
            if (!meet(now, *host, p, host->is.place == Place::open ? host->is.secret : Secret{}, false)) p.standing = Standing::wait;
            else p.entered = now, p.entered_room = r.room;
        }
    }
    answer(now, p);
}

void DirectoryServer::answer(double now, Player &p) {
    News n;
    n.seq = p.is.seq, n.standing = p.standing, n.online = std::max<std::uint16_t>(1, online_), n.seeking = seeking_;
    if (p.is.want == Want::look) {
        if (now - ordered_ > 1000) {  // one list for everybody, once a second
            ordered_ = now;
            order_.clear();
            for (const auto &[name, who] : rooms_)
                if (Player *h = find(who); h && h->is.place == Place::open && now - h->heard < kFresh) order_.push_back(h);
            std::sort(order_.begin(), order_.end(), [](const Player *a, const Player *b) { return a->is.ping < b->is.ping; });
        }
        return list(p, n);
    }
    say(p, n);
}

// The rooms this player can enter first, then the rest; in each, the nearer to the server first.
void DirectoryServer::list(Player &p, News &n) {
    std::vector<Listed> l;
    for (const bool fits : {true, false})
        for (const Player *h : order_) {
            if (l.size() >= kMaxListed * kMaxPages) break;
            const Refusal m = compare(h->is.id, p.is.id);
            if ((m == Refusal::none) != fits || h->key == p.key) continue;
            l.push_back({h->is.room, h->is.id.edition, m, static_cast<std::uint16_t>(std::min(9999, h->is.ping + p.is.ping)), h->mark, h->is.version, h->is.name});
        }
    n.pages = static_cast<std::uint8_t>((l.size() + kMaxListed - 1) / kMaxListed);
    for (n.page = 0; n.page < std::max<int>(1, n.pages); ++n.page) {
        const auto from = l.begin() + static_cast<std::ptrdiff_t>(n.page * kMaxListed);
        n.rooms.assign(from, l.begin() + static_cast<std::ptrdiff_t>(std::min(l.size(), (n.page + 1u) * kMaxListed)));
        say(p, n);
    }
}

bool DirectoryServer::meet(double now, Player &host, Player &guest, const Secret &secret, bool quick) {
    const std::uint64_t a = place(host.at), b = place(guest.at);
    if (std::count_if(mets_.begin(), mets_.end(), [&](const Met &m) { return m.a == a; }) >= 4) return false;
    std::array<std::uint8_t, 4> r{};
    random_bytes(r);
    Met m{0, a, b, secret, now, -1e9, quick};
    std::memcpy(&m.token, r.data(), 4);
    if (!m.token) m.token = 1;
    mets_.push_back(m);
    ++stats_.meetings;
    tell(now, mets_.back());
    return true;
}

// Both at once: each one's first packet opens the way in its own router for the other's.
void DirectoryServer::tell(double now, Met &m) {
    Player *side[2] = {find(m.a), find(m.b)};
    if (!side[0] || !side[1]) return;
    m.told = now;
    for (int i = 0; i < 2; ++i) {
        Player &p = *side[i], &o = *side[1 - i];
        News n;
        n.standing = p.standing, n.online = online_, n.seeking = seeking_;
        Meeting e;
        e.token = m.token, e.host = i == 0, e.secret = m.secret, e.mark = o.mark, e.name = o.is.name;
        e.at.push_back(o.at);
        if (o.at.ip == p.at.ip) for (const Address &l : o.is.local) if (e.at.size() < 4 && is_private(l.ip) && !(l == o.at)) e.at.push_back(l);
        n.meeting = e;
        say(p, n);
    }
}

void DirectoryServer::ended(double now, Player &p, std::uint32_t token, How how) {
    const std::uint64_t who = place(p.at);
    const auto m = std::find_if(mets_.begin(), mets_.end(), [&](const Met &x) { return x.token == token && (x.a == who || x.b == who); });
    if (m == mets_.end() || how == How::none) return;
    Player *o = find(m->a == who ? m->b : m->a);
    if (how == How::playing) ++stats_.played;
    else if (how != How::busy && o) {
        ++stats_.failed;
        for (Player *x : {&p, o}) {  // who of the two has the bad line, or the bad will, cannot be known here: both wait a little when it happens often
            Player *y = x == &p ? o : &p;
            if (x->avoid.size() >= 16) x->avoid.erase(x->avoid.begin());
            x->avoid.push_back({short_key(y->key), now + kAvoid});
            if (++x->fails % 5 == 0) x->wait_until = now + 20000;
        }
    }
    mets_.erase(m);
}

// Quick matches: whoever has waited longest chooses first, and takes the nearest of those with the same game.
void DirectoryServer::pair(double now) {
    std::unordered_set<std::uint64_t> busy;  // players with a meeting, in any of their connections
    for (const Met &m : mets_) if (m.quick) for (const std::uint64_t w : {m.a, m.b}) if (const Player *p = find(w)) busy.insert(short_key(p->key));
    std::vector<Player *> q;
    for (const auto &[w, p] : players_) if (p->seeking >= 0 && now >= p->wait_until && now - p->heard < kFresh && p->is.ping && !busy.count(short_key(p->key))) q.push_back(p.get());
    if (q.empty()) return;
    std::sort(q.begin(), q.end(), [](const Player *a, const Player *b) { return a->seeking != b->seeking ? a->seeking < b->seeking : place(a->at) < place(b->at); });
    std::vector<Player *> open;
    for (const auto &[name, who] : rooms_) if (Player *h = find(who); h && h->is.place == Place::open && now - h->heard < kFresh && open.size() < 512 && !met(who)) open.push_back(h);
    std::size_t looked = 0;
    for (Player *p : q) {
        if (++looked > 256) break;  // the rest, next time: a crowd does not stop the server
        if (busy.count(short_key(p->key))) continue;
        const double waited = now - p->seeking, far = reach(waited);
        Player *best = nullptr;
        bool room = false;
        double least = 1e9;
        const auto look = [&](Player *o, bool is_room) {
            if (o == p || o->key == p->key || busy.count(short_key(o->key)) || compare(o->is.id, p->is.id) != Refusal::none) return;
            const double both = o->at.ip == p->at.ip ? 1 : o->is.ping + p->is.ping;
            if (both > std::max(far, is_room ? 0.0 : reach(now - o->seeking)) || both >= least) return;
            for (const auto &[x, y] : {std::pair{p, o}, std::pair{o, p}}) for (const auto &v : x->avoid) if (v.who == short_key(y->key) && v.until > now) return;
            best = o, least = both, room = is_room;
        };
        for (Player *o : q) look(o, false);
        if (!best && waited > 1500) for (Player *o : open) look(o, true);  // a public room is as good when nobody else is looking
        if (!best) continue;
        Secret s{};
        if (room) s = best->is.secret;
        else random_bytes(s);
        if (room ? meet(now, *best, *p, s, true) : meet(now, *p, *best, s, true)) busy.insert(short_key(p->key)), busy.insert(short_key(best->key));
    }
}

void DirectoryServer::tick(double now) {
    if (now - counted_ >= 500) {
        counted_ = now;
        std::vector<std::uint64_t> gone;
        std::unordered_set<std::uint64_t> people, want;
        for (const auto &[w, p] : players_) {
            if (now - p->heard > kSilence || (!p->spoken && now - p->since > 3000)) { gone.push_back(w); continue; }
            people.insert(short_key(p->key));
            if (p->seeking >= 0) want.insert(short_key(p->key));
            std::erase_if(p->avoid, [&](const Player::Avoid &v) { return v.until <= now; });
        }
        for (const std::uint64_t w : gone) forget(w);
        online_ = static_cast<std::uint16_t>(std::min<std::size_t>(65535, people.size())), seeking_ = static_cast<std::uint16_t>(std::min<std::size_t>(65535, want.size()));
        std::erase_if(mets_, [&](const Met &m) { return now - m.at > kMeeting; });
    }
    if (now - paired_ < 250) return;
    paired_ = now;
    for (Met &m : mets_) if (now - m.at < 3000 && now - m.told >= 500) tell(now, m);  // it may have been lost
    pair(now);
}

DirectoryServer::Stats DirectoryServer::stats() const {
    Stats s = stats_;
    s.clients = players_.size(), s.players = online_, s.seeking = seeking_, s.rooms = rooms_.size();
    return s;
}

}
