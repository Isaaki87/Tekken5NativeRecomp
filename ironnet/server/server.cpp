// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/server/server.hpp"

#include <algorithm>
#include <cstring>
#include <unordered_set>

namespace ironnet {
namespace {
constexpr std::uint8_t kHead[3] = {'I', 'R', 'D'};
constexpr double kSilence = 10500, kCookie = 30000, kMeeting = 20000, kAvoid = 300000, kFresh = 4000, kQuiet = 15000;
constexpr std::size_t kBuckets = 1 << 14;
// The longest a quick match looks for somebody near before somebody farther is good too: both pings to the server, added.
double reach(double waited) { return waited < 4000 ? 90 : waited < 10000 ? 160 : waited < 20000 ? 260 : 450; }
std::uint64_t chance() { std::uint64_t v = 0; std::array<std::uint8_t, 8> r{}; while (!v) { random_bytes(r); std::memcpy(&v, r.data(), 8); } return v; }
std::uint64_t short_key(const Block &k) { std::uint64_t v; std::memcpy(&v, k.data(), 8); return v; }
}

DirectoryServer::DirectoryServer(const KeyPair &me, const Limits &l, Send send) : me_(me), limits_(l), send_(std::move(send)),
    salt_([] { std::array<std::uint8_t, 8> r{}; random_bytes(r); std::uint64_t v; std::memcpy(&v, r.data(), 8); return v; }()),
    players_(16, Mix{salt_}), where_(16, Mix{salt_}), tickets_(16, Mix{salt_}), relays_(16, Mix{salt_}), passes_(16, Mix{salt_}), relays_of_(16, Mix{salt_}), relay_all_{l.relay_total, 0}, rooms_(16, Mix{salt_}), by_address_(16, Mix{salt_}), buckets_(kBuckets, Bucket{l.calls_burst, 0}), all_{l.calls_all, 0} {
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
    std::array<std::uint8_t, 8 + 4 + 2 + 32 + 16> m{};
    std::memcpy(m.data(), &t, 8), std::memcpy(m.data() + 8, &from.ip, 4), std::memcpy(m.data() + 12, &from.port, 2), std::memcpy(m.data() + 14, greeting.data(), std::min<std::size_t>(32, greeting.size())), std::memcpy(m.data() + 46, from.six.data(), 16);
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
    if (d.size() >= kCarryExtra && from.port && !std::memcmp(d.data(), kCarryHead, 3)) return carry(now, d, from);
    if (d.size() < 5 || std::memcmp(d.data(), kHead, 3) || !from.port) { ++stats_.dropped; return; }
    if (d[3] == static_cast<std::uint8_t>(Dir::call)) {
        if (d.size() != kCallSize) { ++stats_.dropped; return; }
        return call(now, d.subspan(4), from);
    }
    if (d[3] == static_cast<std::uint8_t>(Dir::path)) return path(now, d.subspan(4), from);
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
    if (!take(buckets_[Mix{salt_}(from.network()) % kBuckets], now, limits_.calls_each, limits_.calls_burst) || !take(all_, now, limits_.calls_all, limits_.calls_all)) { ++stats_.limited; return; }
    const std::uint64_t where = place(from);
    if (!find(where)) {
        if (players_.size() >= limits_.clients) return no(from, greeting, 1);
        if (const auto i = by_address_.find(from.network()); i != by_address_.end() && i->second >= limits_.per_address) return no(from, greeting, 3);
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
    p->id = ++last_, p->ticket = chance();
    p->at = from, p->key = h.other(), p->mark = player_mark(p->key), p->line = Channel(h.send_key(), h.receive_key());
    p->since = p->heard = p->talked = now, p->talk = limits_.talk_burst;
    tickets_[p->ticket] = p->id, where_[from] = p->id;
    players_[p->id] = std::move(p);
    ++by_address_[from.network()];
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
    if (const auto a = by_address_.find(i->second->at.network()); a != by_address_.end() && --a->second <= 0) by_address_.erase(a);
    std::erase_if(mets_, [&](const Met &m) { return m.a == who || m.b == who; });
    std::erase(order_, gone);
    where_.erase(gone->at), tickets_.erase(gone->ticket);
    players_.erase(i);
}

// A player in the other kind of address: first it has to read a cookie there, like in a call.
void DirectoryServer::path(double now, View body, const Address &from) {
    std::uint64_t ticket = 0;
    if (body.size() != 24) { ++stats_.dropped; return; }
    std::memcpy(&ticket, body.data(), 8);
    const auto i = tickets_.find(ticket);
    Player *p = i == tickets_.end() ? nullptr : find(i->second);
    if (!p || from.is_six() == p->at.is_six()) { ++stats_.dropped; return; }
    for (const double t : {now, now - kCookie})
        if (t >= 0 && !std::memcmp(body.data() + 8, cookie(t, from, body.first(8)).data(), 16)) { p->also = from, p->also_at = now; return; }
    Bytes b{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::cookie)};
    b.insert(b.end(), body.begin(), body.begin() + 8);
    const auto c = cookie(now, from, body.first(8));
    b.insert(b.end(), c.begin(), c.end());
    send_(from, b);  // 28 bytes for 28
}

// One packet of a match, from a side to the other, as it came. What goes out is never more than what came in.
void DirectoryServer::carry(double now, View d, const Address &from) {
    std::uint64_t pass = 0;
    std::memcpy(&pass, d.data() + 4, 8);
    const auto i = passes_.find(pass);
    if (i == passes_.end()) { ++stats_.dropped; return; }
    Relay &r = relays_.find(i->second >> 1)->second;
    const int k = static_cast<int>(i->second & 1);
    Side &me = r.side[k], &other = r.side[1 - k];
    const View body = d.subspan(kCarryExtra), name = d.subspan(4, 8);
    if (d[3] == static_cast<std::uint8_t>(Carry::bind)) {
        if (body.size() != 16) { ++stats_.dropped; return; }
        for (const double t : {now, now - kCookie}) if (t >= 0 && !std::memcmp(body.data(), cookie(t, from, name).data(), 16)) { me.at = from; return; }
        ++stats_.dropped;
        return;
    }
    if (d[3] != static_cast<std::uint8_t>(Carry::data) || body.size() < 5 || body.size() > kCarryMost || std::memcmp(body.data(), kLinkHead, 3)) { ++stats_.dropped; return; }
    if (!take(me.packets, now, limits_.relay_packets, limits_.relay_packets)) { ++stats_.limited; return; }
    if (!(from == me.at)) {
        if (d.size() < kCarryExtra + 16) return;
        Bytes b(d.begin(), d.begin() + kCarryExtra);
        b[3] = static_cast<std::uint8_t>(Carry::cookie);
        const auto c = cookie(now, from, name);
        b.insert(b.end(), c.begin(), c.end());
        return send_(from, b);
    }
    if (!r.active) {
        const auto of = [&](int s) { const auto x = relays_of_.find(r.net[s]); return x == relays_of_.end() ? 0 : x->second; };
        if (!can_carry() || of(0) >= limits_.relays_each || of(1) >= limits_.relays_each) { ++stats_.refused; return; }
        r.active = true, r.made = now;
        r.side[0].heard = r.side[1].heard = now;
        ++relays_on_, ++stats_.carried;
        for (const std::uint64_t n : r.net) ++relays_of_[n];
    }
    me.heard = now;
    const double size = static_cast<double>(d.size() + 28);  // what it takes on the line
    const auto pay = [&](Bucket &b, double each) { b.left = std::min(each, b.left + (now - b.at) * each / 1000), b.at = now; return b.left >= size ? b.left -= size, true : false; };
    if (!pay(me.bytes, limits_.relay_bytes) || !pay(relay_all_, limits_.relay_total)) { ++stats_.limited; return; }
    Bytes b(d.begin(), d.end());
    std::memcpy(b.data() + 4, &r.pass[1 - k], 8);
    send_(other.at, b);
    stats_.carried_bytes += static_cast<std::uint64_t>(size);
}

void DirectoryServer::drop(std::uint64_t id) {
    const auto i = relays_.find(id);
    if (i == relays_.end()) return;
    for (const std::uint64_t p : i->second.pass) passes_.erase(p);
    if (i->second.active) {
        --relays_on_;
        for (const std::uint64_t n : i->second.net) if (const auto x = relays_of_.find(n); x != relays_of_.end() && --x->second <= 0) relays_of_.erase(x);
    }
    relays_.erase(i);
}

bool DirectoryServer::met(std::uint64_t who) const { return std::any_of(mets_.begin(), mets_.end(), [&](const Met &m) { return m.a == who || m.b == who; }); }

void DirectoryServer::say(Player &p, const News &news) {
    News n = news;
    n.relay = can_carry(), n.ticket = p.ticket;
    Bytes b{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::talk)};
    const Bytes c = p.line.close(encode(n));
    b.insert(b.end(), c.begin(), c.end());
    send_(p.at, b);
}

void DirectoryServer::talk(double now, Player &p, const Report &r) {
    const std::uint64_t who = p.id;
    if (r.want == Want::leave) {
        if (r.met) ended(now, p, r.met, r.how);
        return forget(who);
    }
    if (p.spoken && r.seq <= p.is.seq) return;  // an older one that has come late
    if (!limits_.titles.empty() && std::find(limits_.titles.begin(), limits_.titles.end(), r.id.title) == limits_.titles.end()) {
        News n;  // told, and nothing of it is kept; it goes when it stops talking
        n.seq = r.seq, n.standing = Standing::other_game;
        return say(p, n);
    }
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
        else if ((host->is.hide || r.hide) && !can_carry()) p.standing = Standing::no_relay;
        else if (!(p.entered_room == r.room && now - p.entered < 5000)) {  // once every five seconds, and the host never has more than four at the door
            if (!meet(now, *host, p, host->is.place == Place::open ? host->is.secret : Secret{}, false)) p.standing = Standing::wait;
            else p.entered = now, p.entered_room = r.room;
        }
    }
    if (r.hide && r.want != Want::look && p.standing == Standing::fine && !can_carry()) p.standing = Standing::no_relay;
    answer(now, p);
}

void DirectoryServer::answer(double now, Player &p) {
    News n;
    n.seq = p.is.seq, n.standing = p.standing, n.online = std::max<std::uint16_t>(1, crowd_[p.is.id.title].online), n.seeking = crowd_[p.is.id.title].seeking;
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
            if ((m == Refusal::none) != fits || h->key == p.key || h->is.id.title != p.is.id.title) continue;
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
    const std::uint64_t a = host.id, b = guest.id;
    if (std::count_if(mets_.begin(), mets_.end(), [&](const Met &m) { return m.a == a; }) >= 4) return false;
    std::array<std::uint8_t, 4> r{};
    random_bytes(r);
    Met m{0, a, b, secret, now, -1e9, quick};
    std::memcpy(&m.token, r.data(), 4);
    if (!m.token) m.token = 1;
    if (can_carry()) {  // its place is kept for when it is needed; until then it costs nothing
        Relay r{{chance(), chance()}, {}, now};
        const std::uint64_t id = ++last_;
        for (int i = 0; i < 2; ++i) {
            const Player &p = i ? guest : host;
            r.side[i].at = p.at, r.net[i] = p.at.network();
            r.side[i].packets = {limits_.relay_packets, now}, r.side[i].bytes = {limits_.relay_bytes, now};
            passes_[r.pass[i]] = id << 1 | static_cast<std::uint64_t>(i);
            m.pass[i] = r.pass[i];
        }
        relays_.emplace(id, std::move(r));
    }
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
        n.standing = p.standing, n.online = crowd_[p.is.id.title].online, n.seeking = crowd_[p.is.id.title].seeking;
        Meeting e;
        e.token = m.token, e.host = i == 0, e.secret = m.secret, e.mark = o.mark, e.name = o.is.name;
        e.pass = m.pass[i];
        if (!o.is.hide && !p.is.hide) {
            e.at.push_back(o.at);
            if (o.also.port && now - o.also_at < 60000) e.at.push_back(o.also);
            if (o.at.network() == p.at.network()) for (const Address &l : o.is.local) if (e.at.size() < 5 && l.ip && is_private(l.ip) && !(l == o.at)) e.at.push_back(l);
        }
        n.meeting = e;
        say(p, n);
    }
}

void DirectoryServer::ended(double now, Player &p, std::uint32_t token, How how) {
    const std::uint64_t who = p.id;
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
    std::sort(q.begin(), q.end(), [](const Player *a, const Player *b) { return a->seeking != b->seeking ? a->seeking < b->seeking : a->id < b->id; });
    std::vector<Player *> open;
    for (const auto &[name, who] : rooms_) if (Player *h = find(who); h && h->is.place == Place::open && now - h->heard < kFresh && open.size() < 512 && !met(who)) open.push_back(h);
    std::array<std::size_t, 256> looked{};
    for (Player *p : q) {
        if (++looked[p->is.id.title] > 256) continue;  // the rest, next time: a crowd does not stop the server, nor the players of another game
        if (busy.count(short_key(p->key))) continue;
        const double waited = now - p->seeking, far = reach(waited);
        Player *best = nullptr;
        bool room = false;
        double least = 1e9;
        const auto look = [&](Player *o, bool is_room) {
            if (o == p || o->key == p->key || busy.count(short_key(o->key)) || compare(o->is.id, p->is.id) != Refusal::none || ((o->is.hide || p->is.hide) && !can_carry())) return;
            const double both = o->at.network() == p->at.network() ? 1 : o->is.ping + p->is.ping;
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
        std::array<Crowd, 256> now_here{};
        std::unordered_set<std::uint64_t> people, want;  // the same person with two games counts in both
        for (const auto &[w, p] : players_) {
            if (now - p->heard > kSilence || (!p->spoken && now - p->since > 3000)) { gone.push_back(w); continue; }
            const std::uint64_t who = short_key(p->key) * 257 + p->is.id.title;
            if (people.insert(who).second) { auto &n = now_here[p->is.id.title].online; n = static_cast<std::uint16_t>(std::min(65535, n + 1)); }
            if (p->seeking >= 0 && want.insert(who).second) { auto &n = now_here[p->is.id.title].seeking; n = static_cast<std::uint16_t>(std::min(65535, n + 1)); }
            std::erase_if(p->avoid, [&](const Player::Avoid &v) { return v.until <= now; });
        }
        for (const std::uint64_t w : gone) forget(w);
        crowd_ = now_here;
        std::erase_if(mets_, [&](const Met &m) { return now - m.at > kMeeting; });
        std::vector<std::uint64_t> over;
        for (const auto &[id, r] : relays_) if (r.active ? now - std::min(r.side[0].heard, r.side[1].heard) > kQuiet : now - r.made > kMeeting + 5000) over.push_back(id);
        for (const std::uint64_t id : over) drop(id);
    }
    if (now - paired_ < 250) return;
    paired_ = now;
    for (Met &m : mets_) if (now - m.at < 3000 && now - m.told >= 500) tell(now, m);  // it may have been lost
    pair(now);
}

DirectoryServer::Stats DirectoryServer::stats() const {
    Stats s = stats_;
    s.relays = relays_on_;
    for (std::size_t i = 0; i < crowd_.size(); ++i) {
        s.players += crowd_[i].online, s.seeking += crowd_[i].seeking;
        if (crowd_[i].online) s.titles.emplace_back(static_cast<std::uint8_t>(i), crowd_[i].online);
    }
    s.clients = players_.size(), s.rooms = rooms_.size();
    return s;
}

}
