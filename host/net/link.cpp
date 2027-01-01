// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "link.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace t5::net {
namespace {
constexpr std::uint8_t kMark[3] = {'T', '5', 'N'};
constexpr std::uint8_t kKnock = 1, kAnswer = 2, kSession = 3, kDoor = 6;  // 4 and 5 are of nearby.hpp
const std::string kPrologue = "T5N IronNet 2";
constexpr double kStraight = 2000;  // how long only the straight way is tried
}

double now_ms() {
    static const auto t0 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

Link::~Link() { stop(); }

void Link::stop() {
    { const std::lock_guard l(m_); end_ = true; }
    if (thread_.joinable()) thread_.join();
    if (dir_) dir_->leave();
    dir_.reset();
}

bool Link::host(const Invite &room, const Settings &s, std::uint32_t bind, std::uint16_t port, std::string &error) {
    host_ = true;
    return start(room, s, bind, port, error);
}
bool Link::join(const Invite &room, const Settings &s, std::uint32_t bind, std::string &error) { return start(room, s, bind, 0, error); }

bool Link::start(const Invite &room, const Settings &s, std::uint32_t bind, std::uint16_t port, std::string &error) {
    room_ = room;
    set_ = s;
    if (!wire_->open(bind, port, error)) return false;
    fresh(host_, room.secret);
    entering_ = !host_ && room.way != Way::direct;  // the addresses come from the meeting server
    if (!host_ && !entering_ && !ring(&error)) return false;
    thread_ = std::thread([this] { run(); });
    return true;
}

bool Link::seek(const Settings &s, const Card &mine, const std::vector<Address> &everyone, std::uint32_t bind, const std::vector<std::uint16_t> &ports, std::string &error) {
    set_ = s;
    set_.neutral = true;
    seek_ = true;
    bool open = false;
    for (const std::uint16_t p : ports) if (wire_->open(bind, p, error)) { open = true; break; }
    if (!open && !wire_->open(bind, 0, error)) return false;
    mine_ = mine.secret;
    std::array<std::uint8_t, 8> r{};
    std::uint64_t who = 0;
    if (!random_bytes(r)) { error = "crypto"; return false; }
    std::memcpy(&who, r.data(), 8);
    near_ = std::make_unique<Nearby>(who ? who : 1, mine, everyone, [this](const Address &to, const Bytes &b) { wire_->send(to, b); });
    fresh(true, mine_);
    thread_ = std::thread([this] { run(); });
    return true;
}

void Link::reach(const Lookup &where, const Block &key, const KeyPair &me, const Report &wish) {
    dir_ = std::make_unique<DirectoryClient>(where, key, me, [this](const Address &to, const Bytes &b) { wire_->send(to, b); });
    dir_->wish = wish;
}

// A session from nothing, with nobody on the other side yet.
void Link::fresh(bool host, const Secret &secret) {
    host_ = set_.host = host;
    room_.secret = secret;
    psk_ = room_.psk();
    open_ = false, connected_ = false, started_ = false;
    peer_ = {};
    connected_at_ = -1;
    knocking_.reset();
    knock_.clear(), heard_.clear(), answer_.clear();
    session_ = std::make_unique<Session>(set_, [this](const Bytes &d) {
        if (open_) send(kSession, channel_.close(d), peer_);
    });
    if (keep_) session_->start();
}

bool Link::ring(std::string *error) {
    ring_since_ = now_ms();
    knocking_.emplace(true, psk_, view(kPrologue));
    knock_ = knocking_->write({});
    if (knock_.empty() && error) *error = "crypto";
    return !knock_.empty();
}

// ---- meetings

void Link::attempt(double now, bool host, const Secret &secret, const std::vector<Address> &at, std::uint32_t token, std::uint64_t who) {
    fresh(host, secret);
    room_.at = at;
    trying_ = true;
    since_ = now, token_ = token, tried_ = who;
    knocked_ = -1e9;
    if (!host) ring();
    else for (const Address &a : at) doors_.push_back({a, now + 8000, token});
}

void Link::allow(const Meeting &m) {
    if (!m.pass) return;
    relay_ = dir_->at();
    if (passes_.size() >= 16) passes_.erase(passes_.begin());
    passes_.push_back(m.pass);
}

// The same meeting, with an address that was not known the first time.
void Link::more(double now, const Meeting &m) {
    if (open_) return;
    for (const Address &a : m.at) {
        if (host_) { if (doors_.size() < 16 && std::none_of(doors_.begin(), doors_.end(), [&](const Door &d) { return d.at == a; })) doors_.push_back({a, now + 8000, m.token}); }
        else if (std::find(room_.at.begin(), room_.at.end(), a) == room_.at.end()) room_.at.push_back(a);
    }
}

void Link::carry(Carry kind, std::uint64_t pass, View body) {
    Bytes p(kCarryHead, kCarryHead + 3);
    p.push_back(static_cast<std::uint8_t>(kind));
    p.resize(kCarryExtra);
    std::memcpy(p.data() + 4, &pass, 8);
    p.insert(p.end(), body.begin(), body.end());
    wire_->send(relay_, p);
}

void Link::directory(double now) {
    if (!dir_) return;
    if (host_ && !seek_ && card_) {  // the room is full while somebody is in it
        const Place p = connected_ ? Place::full : wished_;
        if (p != dir_->wish.place) dir_->wish.place = p, dir_->hurry();
    }
    dir_->tick(now);
    while (const auto m = dir_->meet()) {
        if (m->token == token_ && !entering_ && (!seek_ || trying_)) { more(now, *m); continue; }
        if (seek_) {
            if (trying_) dir_->ended(m->token, How::busy);
            else {
                attempt(now, m->host, m->secret, m->at, m->token, 0);
                allow(*m);
                if (m->pass) room_.at.push_back(carried(m->pass));
            }
        } else if (host_) {
            token_ = m->token;
            allow(*m);
            if (!connected_ && doors_.size() < 16) for (const Address &a : m->at) doors_.push_back({a, now + 10000, m->token});
        } else if (entering_) {
            entering_ = false;
            token_ = m->token;
            if (room_.way == Way::listed) room_.secret = m->secret, psk_ = room_.psk();
            room_.at = m->at;
            allow(*m);
            if (m->pass) room_.at.push_back(carried(m->pass));
            ring();
        }
    }
    if (!host_ && !seek_ && connected_) {  // in the room: the server has nothing more to do here
        dir_->ended(token_, How::playing);
        dir_->leave();
        dir_.reset();
    }
}

void Link::chance(double now) {
    if (!seek_ && !keep_) return;
    const Phase p = session_->phase();
    if (p == Phase::playing) {  // from here on it is a match like any other
        if (dir_) dir_->ended(token_, How::playing), dir_->leave(), dir_.reset();
        near_.reset();
        seek_ = keep_ = trying_ = false;
        return;
    }
    if (connected_ && connected_at_ < 0) connected_at_ = now;
    if (keep_) {
        if (!connected_ && p != Phase::closed) return;
        if (p != Phase::closed && now - connected_at_ < 15000) return;
        session_->leave(now);
        if (dir_ && token_) dir_->ended(token_, How::poor);
        token_ = 0;
        fresh(true, room_.secret);
        ++turn_;
        return;
    }
    if (seeking_since_ < 0) seeking_since_ = now;
    std::erase_if(avoid_, [&](const Avoid &a) { return a.until <= now; });
    if (!trying_) {
        if (open_) {  // somebody of this network has chosen this one
            trying_ = true;
            since_ = now, token_ = 0, tried_ = 0;
            return;
        }
        near_->tick(now);
        for (const Found &f : near_->found()) {
            const bool room = f.card.place == Place::open;
            // Of two who seek, the one with the larger number knocks at the other's door.
            if (!room && !(f.card.place == Place::seeking && f.who < near_->who())) continue;
            if (compare(set_.id, f.card.id) != Refusal::none || std::any_of(avoid_.begin(), avoid_.end(), [&](const Avoid &a) { return a.who == f.who; })) continue;
            return attempt(now, false, f.card.secret, {f.at}, 0, f.who);
        }
        return;
    }
    bool failed = p == Phase::closed || now - since_ > (connected_ ? 16000 : 6000);
    if (!failed && host_ && connected_ && !started_ && session_->measured()) {
        // At the beginning only a good line; the longer it takes, the less it asks for. More than that is for who chooses it, in a room.
        const double waited = now - seeking_since_;
        const int most = waited < 10000 ? 3 : waited < 20000 ? 4 : waited < 35000 ? 5 : waited < 60000 ? 6 : kMaxDelay;
        const auto plan = session_->plan();
        if (plan && plan->delay <= most) session_->start(), started_ = true;
        else failed = true;
    }
    if (!failed) return;
    session_->leave(now);
    if (dir_ && token_) dir_->ended(token_, connected_ ? How::poor : How::no_connection);
    if (tried_) avoid_.push_back({tried_, now + (connected_ ? 60000 : 8000)});
    trying_ = false;
    doors_.clear();
    fresh(true, mine_);
    ++turn_;
}

void Link::announce(const Card &c) {
    card_ = c;
    if (dir_) wished_ = dir_->wish.place;
    std::array<std::uint8_t, 8> r{};
    if (random_bytes(r)) std::memcpy(&who_, r.data(), 8);
}

// Somebody of this network asks who is there.
void Link::answer(const Bytes &d, const Address &from) {
    Notice n;
    const double now = now_ms();
    if (!card_ || !who_ || !is_private(from.ip) || !decode(d, n) || n.kind != kAsk || !quota_.take(now)) { ++count_.rejected; return; }
    n.kind = kHere, n.who = who_, n.card = *card_;
    if (session_->phase() == Phase::playing) n.card.place = Place::playing;
    else if (connected_) n.card.place = Place::full;
    wire_->send(from, encode(n));
}

Address Link::peer() const { const std::lock_guard l(m_); return peer_; }
Link::Counters Link::counters() const {
    const std::lock_guard l(m_);
    Counters c = count_;
    c.rejected += session_->rejected();
    return c;
}

void Link::send(std::uint8_t kind, View body, const Address &to) {
    if (body.empty()) return;
    Bytes p{kMark[0], kMark[1], kMark[2], kind};
    p.insert(p.end(), body.begin(), body.end());
    std::uint64_t pass = 0;
    const bool through = is_carried(to, &pass);
    if (through) carry(Carry::data, pass, p);
    else wire_->send(to, p);
    ++count_.sent, count_.bytes += p.size() + 28 + (through ? kCarryExtra : 0);
}

// The guest does not know which of the host's addresses is good for it: it knocks at all of them until one answers.
void Link::knock(double now) {
    if (!doors_.empty() && now - punched_ >= 250) {
        punched_ = now;
        std::erase_if(doors_, [&](const Door &d) { return d.until <= now || connected_; });
        for (const Door &d : doors_) {
            std::array<std::uint8_t, 4> t;
            std::memcpy(t.data(), &d.token, 4);
            send(kDoor, t, d.at);
        }
    }
    if (host_ || open_ || knock_.empty() || now - knocked_ < 250) return;
    knocked_ = now;
    const bool all = now - ring_since_ > kStraight || std::all_of(room_.at.begin(), room_.at.end(), [](const Address &a) { return is_carried(a); });
    for (const Address &a : room_.at) if (all || !is_carried(a)) send(kKnock, knock_, a);
}

void Link::packet(const Bytes &d, const Address &from) {
    ++count_.received;
    if (dir_ && dir_->receive(now_ms(), d, from)) return;
    if (relay_.port && from == relay_ && d.size() >= kCarryExtra && !std::memcmp(d.data(), kCarryHead, 3)) {
        std::uint64_t pass;
        std::memcpy(&pass, d.data() + 4, 8);
        const View body = View(d).subspan(kCarryExtra);
        if (std::find(passes_.begin(), passes_.end(), pass) == passes_.end()) { ++count_.rejected; return; }
        if (d[3] == static_cast<std::uint8_t>(Carry::cookie) && body.size() == 16) return carry(Carry::bind, pass, body);
        if (d[3] == static_cast<std::uint8_t>(Carry::data) && (body.size() < 4 || body[3] == kKnock || body[3] == kAnswer || body[3] == kSession)) {
            --count_.received;
            return packet(Bytes(body.begin(), body.end()), carried(pass));
        }
        ++count_.rejected;
        return;
    }
    if (d.size() < 5 || std::memcmp(d.data(), kMark, 3)) { ++count_.rejected; return; }
    if (near_ && (d[3] == kHere || (d[3] == kAsk && !trying_))) return near_->receive(now_ms(), d, from);
    if (d[3] == kAsk) return answer(d, from);
    if (d[3] == kDoor) {  // some routers write to each one from a different port: the host is there, and not where the server saw it
        if (!host_ && !open_ && token_ && d.size() == 8 && !std::memcmp(d.data() + 4, &token_, 4) && !is_carried(from) && room_.at.size() < 8 && std::find(room_.at.begin(), room_.at.end(), from) == room_.at.end() &&
            std::any_of(room_.at.begin(), room_.at.end(), [](const Address &a) { return !is_carried(a); })) room_.at.push_back(from), knocked_ = -1e9;
        return;
    }
    const View body = View(d).subspan(4);
    Bytes plain;
    switch (d[3]) {
    case kKnock: {
        // Without the secret of the room this fails at its first step, before any costly one, and nothing is answered.
        if (!host_ || connected_) { ++count_.rejected; return; }
        if (open_ && std::equal(body.begin(), body.end(), heard_.begin(), heard_.end())) return send(kAnswer, answer_, from);  // the answer was lost
        Handshake h(false, psk_, view(kPrologue));
        if (!h.read(body, plain)) { ++count_.rejected; return; }
        answer_ = h.write({});
        if (answer_.empty()) return;
        heard_.assign(body.begin(), body.end());
        channel_ = Channel(h.send_key(), h.receive_key());
        open_ = true;
        peer_ = from;
        send(kAnswer, answer_, from);
        return;
    }
    case kAnswer: {
        if (host_) ++count_.rejected;
        if (host_ || open_ || !knocking_) return;
        Handshake h = *knocking_;  // a copy: a false answer must not spoil it for the true one
        if (!h.read(body, plain)) { ++count_.rejected; return; }
        channel_ = Channel(h.send_key(), h.receive_key());
        knocking_.reset();
        open_ = true;
        peer_ = from;
        return;
    }
    case kSession:
        if (!open_ || !channel_.open(body, plain)) { ++count_.rejected; return; }
        connected_ = true;
        peer_ = from;  // it is the other player, wherever it writes from now: routers change the port sometimes
        session_->receive(now_ms(), plain);
        return;
    default: ++count_.rejected;
    }
}

void Link::run() {
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);  // a few microseconds every two milliseconds
#endif
    Bytes d;
    Address from;
    for (;;) {
        wire_->wait(2);
        const std::lock_guard lock(m_);
        if (end_) return;
        bool any = false;
        for (int n = 0; n < 256 && wire_->receive(d, from); ++n) packet(d, from), any = true;  // a flood does not keep the lock
        const auto before = session_->phase();
        const double now = now_ms();
        knock(now);
        if (open_) session_->tick(now);
        directory(now);
        chance(now);
        if (any || before != session_->phase()) news_.notify_all();
    }
}


bool Link::same_computer(const Hold &) const {
    return !is_carried(peer_) && own_address(peer_);
}

}
