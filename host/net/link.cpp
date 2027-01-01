// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "link.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace t5::net {
namespace {
constexpr std::uint8_t kMark[3] = {'T', '5', 'N'};
constexpr std::uint8_t kKnock = 1, kAnswer = 2, kSession = 3;
const std::string kPrologue = "T5N IronNet 2";
}

double now_ms() {
    static const auto t0 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

Link::~Link() { stop(); }

void Link::stop() {
    { const std::lock_guard l(m_); end_ = true; }
    if (thread_.joinable()) thread_.join();
}

bool Link::host(const Invite &room, const Settings &s, std::uint32_t bind, std::uint16_t port, std::string &error) {
    host_ = true;
    return start(room, s, bind, port, error);
}
bool Link::join(const Invite &room, const Settings &s, std::uint32_t bind, std::string &error) { return start(room, s, bind, 0, error); }

bool Link::start(const Invite &room, const Settings &s, std::uint32_t bind, std::uint16_t port, std::string &error) {
    room_ = room;
    psk_ = room.psk();
    if (!udp_.open(bind, port, error)) return false;
    session_ = std::make_unique<Session>(s, [this](const Bytes &d) {
        if (open_) send(kSession, channel_.close(d), peer_);
    });
    if (!host_) {
        knocking_.emplace(true, psk_, view(kPrologue));
        knock_ = knocking_->write({});
        if (knock_.empty()) { error = "crypto"; return false; }
    }
    thread_ = std::thread([this] { run(); });
    return true;
}

void Link::announce(const Card &c) {
    card_ = c;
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
    udp_.send(from, encode(n));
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
    udp_.send(to, p);
    ++count_.sent, count_.bytes += p.size() + 28;
}

// The guest does not know which of the host's addresses is good for it: it knocks at all of them until one answers.
void Link::knock(double now) {
    if (host_ || open_ || now - knocked_ < 250) return;
    knocked_ = now;
    for (const Address &a : room_.at) send(kKnock, knock_, a);
}

void Link::packet(const Bytes &d, const Address &from) {
    ++count_.received;
    if (d.size() < 5 || std::memcmp(d.data(), kMark, 3)) { ++count_.rejected; return; }
    if (d[3] == kAsk) return answer(d, from);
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
        if (host_ || open_) return;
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
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);  // a few microseconds every two milliseconds
    Bytes d;
    Address from;
    for (;;) {
        udp_.wait(2);
        const std::lock_guard lock(m_);
        if (end_) return;
        bool any = false;
        for (int n = 0; n < 256 && udp_.receive(d, from); ++n) packet(d, from), any = true;  // a flood does not keep the lock
        const auto before = session_->phase();
        const double now = now_ms();
        knock(now);
        if (open_) session_->tick(now);
        if (any || before != session_->phase()) news_.notify_all();
    }
}


bool Link::same_computer(const Hold &) const {
    if (peer_.ip >> 24 == 127) return true;
    const auto own = local_addresses();
    return std::find(own.begin(), own.end(), peer_.ip) != own.end();
}
}
