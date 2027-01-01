// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/session/session.hpp"
#include "ironnet/core/text.hpp"

#include <algorithm>
#include <cstring>
#include <cmath>

namespace ironnet {

Session::Session(const Settings &s, Send send) : s_(s), send_(std::move(send)) {}

void Session::send(const Packet &p) { send_(encode(p)); }

std::optional<Decision> Session::plan() const {
    if (!s_.host) return host_plan_.delay != kUnknown ? std::optional(host_plan_) : std::nullopt;
    const int least = std::max(s_.least_delay, peer_least_);
    if (s_.fixed_delay >= 0) return Decision{Method::delay, static_cast<std::uint8_t>(std::clamp(std::max(s_.fixed_delay, least), 0, kMaxDelay)), 0};
    return decide(line_, s_.cap, peer_cap_, least, allowed());
}

void Session::hello(double now) {
    Packet p;
    p.type = Type::hello;
    p.host = s_.host;
    p.heard = known_;
    p.id = s_.id;
    p.cap = s_.cap;
    p.terms = s_.terms;
    std::copy_n(s_.name.begin(), std::min(s_.name.size(), p.name.size()), p.name.begin());
    p.wish = s_.wish;
    p.least = static_cast<std::uint8_t>(std::clamp(s_.least_delay, 0, kMaxDelay));
    if (s_.host && known_ && measured()) p.plan = plan().value_or(Decision{Method::delay, kUnknown, 0});
    send(p);
    last_sent_ = now;
}

void Session::refuse(Refusal r) {
    Packet p;
    p.type = Type::refuse;
    p.reason = static_cast<std::uint8_t>(r);
    for (int i = 0; i < 3; ++i) send(p);
    refusal_ = r;
    close(Bye::refused, false);
}

void Session::close(Bye reason, bool other) {
    if (phase_ == Phase::closed) return;
    phase_ = Phase::closed;
    bye_ = reason;
    bye_other_ = other;
}

void Session::leave(double, Bye reason) {
    if (phase_ == Phase::closed) return;
    Packet p;
    p.type = Type::bye;
    p.reason = static_cast<std::uint8_t>(reason);
    for (int i = 0; i < 5; ++i) send(p);
    close(reason, false);
}

// The last pings, with their answers. Losses are counted only among those of more than half a second ago, answered or not: a newer one may
// still be on its way, and counting just the quick answers among the new would make the line look better than it is.
void Session::measure() {
    std::vector<double> v;
    int asked = 0, came = 0;
    for (const Ping &p : pings_) {
        if (p.seq == ~0u) continue;
        if (p.rtt >= 0) v.push_back(p.rtt);
        if (last_ping_ - p.at >= 500) ++asked, came += p.rtt >= 0;
    }
    line_.samples = static_cast<int>(v.size());
    line_.loss = asked ? 1.0 - static_cast<double>(came) / asked : 0.0;
    if (v.empty()) return;
    std::sort(v.begin(), v.end());
    line_.rtt_ms = v[v.size() / 2];
    line_.jitter_ms = v[static_cast<std::size_t>(0.95 * static_cast<double>(v.size() - 1))] - line_.rtt_ms;
}

void Session::ping(double now) {
    Packet p;
    p.type = Type::ping;
    p.cap = s_.cap;
    p.seq = pings_sent_++;
    pings_[p.seq % kPings] = {p.seq, now, -1};
    last_ping_ = now;
    send(p);
    measure();
}

void Session::propose(double now, int match) {
    if (proposed_match_ != match) {
        const std::optional<Decision> d = plan();
        if (!d) { refuse(Refusal::connection); return; }
        proposed_ = *d;
        proposed_match_ = match;
    }
    Packet p;
    p.type = Type::propose;
    p.match = static_cast<std::uint8_t>(match);
    p.decision = proposed_;
    send(p);
    last_sent_ = now;
}

void Session::begin(int match, const Decision &d) {
    match_ = match;
    decision_ = d;
    my_.fill({});
    their_.fill({});
    have_.fill(false);
    my_hash_.fill({});
    their_hash_.fill({});
    last_hash_ = ~0u;
    for (std::uint32_t i = 0; i < d.delay; ++i) have_[i] = true;  // nobody has pressed anything yet
    mine_ = theirs_ = acked_ = d.delay;
    want_ = other_wants_ = false;
    order_ = 0;
    settled_ = 0;
    tried_ = false;
    changes_ = {}, counted_ = 0, busiest_ = 0;
    top_ = -1;
    my_lead_ = their_lead_ = 0;
    phase_ = Phase::playing;
}

void Session::tick(double now) {
    if (phase_ == Phase::closed) return;
    if (last_heard_ >= 0 && now - last_heard_ > s_.lost_after_ms) { leave(now, Bye::lost); return; }
    switch (phase_) {
    case Phase::greeting:
        if (now - last_sent_ >= 200 && (known_ || !s_.host || !s_.neutral)) hello(now);  // the neutral host has to hear first what the other would like
        break;
    case Phase::lobby:
        if (now - last_sent_ >= 200) hello(now);
        if (now - last_ping_ >= (measured() ? 100 : 25)) ping(now);
        // A line with losses never gives every answer: after enough questions it is judged by what came.
        if (s_.host && start_ && (measured() || pings_sent_ >= static_cast<std::uint32_t>(s_.pings) * 3)) phase_ = Phase::agreeing, last_sent_ = -1e9;
        break;
    case Phase::agreeing:
        if (s_.host && now - last_sent_ >= 100) propose(now, match_ + 1);
        break;
    case Phase::playing:
        if (now - last_sent_ >= 8) send_inputs(now);
        if (now - last_ping_ >= 100) ping(now);
        if (want_ && other_wants_ && s_.host) phase_ = Phase::agreeing, last_sent_ = -1e9;
        break;
    case Phase::closed: break;
    }
}

void Session::send_inputs(double now) {
    Packet p;
    p.type = Type::input;
    p.match = static_cast<std::uint8_t>(match_);
    p.ack = theirs_;
    p.first = acked_;
    const std::uint32_t n = std::min<std::uint32_t>(mine_ - acked_, kMaxInputs);
    for (std::uint32_t i = 0; i < n; ++i) p.inputs.push_back(my_[(acked_ + i) % kRing]);
    if (last_hash_ != ~0u) p.hash_frame = last_hash_, p.hash = my_hash_[last_hash_ % kRing].value;
    else p.hash_frame = ~0u;
    p.lead = static_cast<std::int16_t>(std::clamp(my_lead_ * 100, -30000.0, 30000.0));
    send(p);
    if (want_) {
        Packet w;
        w.type = Type::want_rematch;
        w.match = static_cast<std::uint8_t>(match_ + 1);
        send(w);
    }
    last_sent_ = now;
}

void Session::put(double now, std::uint32_t frame, const Input &mine) {
    // Normally one frame more. After a change of delay, either several (these buttons are held for the new frames) or none, until the frames
    // already sent have been played.
    if (phase_ != Phase::playing || frame + decision_.delay < mine_ || frame + decision_.delay - mine_ > kMaxDelay) return;
    Input in = mine;
    in.order = order_;
    order_ = 0;
    while (mine_ <= frame + decision_.delay) {
        my_[mine_ % kRing] = in;
        ++mine_;
        in.order = 0;
    }
    send_inputs(now);
}

std::optional<Decision> Session::better() const {
    if (!s_.host || phase_ != Phase::playing || s_.fixed_delay >= 0 || line_.samples < 20) return std::nullopt;
    const int least = std::max(s_.least_delay, peer_least_);
    const Decision now = decision_;
    const auto asks = [&](const LinkStats &l) {
        const auto d = decide(l, s_.cap, peer_cap_, least, allowed());
        return d ? *d : l.loss > 0.25 ? now : Decision{Method::delay, kMaxDelay, 0};  // a bad moment is not a reason to end the session
    };
    Decision want = asks(line_);
    if (want == now) return std::nullopt;
    // Something lighter only when there is room to spare, or it would go up and down all the time.
    const auto covers = [&](const Decision &d) { return d.delay + d.rollback + (d.method == Method::rollback ? s_.grace : 0); };
    if (covers(want) < covers(now) || want.delay < now.delay) {
        LinkStats l = line_;
        l.rtt_ms += kFrameMs / 2;
        want = asks(l);
        if (covers(want) >= covers(now) && want.delay >= now.delay) return std::nullopt;
    }
    return want;
}

// Of the frames whose buttons are known from both.
void Session::count(std::uint32_t known) {
    for (; counted_ + 1 < known; ++counted_) {
        for (int p = 0; p < 2; ++p) {
            const auto &in = p ? their_ : my_;
            const Input &a = in[counted_ % kRing], &b = in[(counted_ + 1) % kRing];
            changes_[static_cast<std::size_t>(p)] += a.buttons != b.buttons || a.axes != b.axes;
        }
        if (counted_ % kBusy == kBusy - 1) busiest_ = std::max<double>({busiest_, static_cast<double>(changes_[0]), static_cast<double>(changes_[1])}), changes_ = {};
    }
}

bool Session::settle(std::uint32_t sure, bool allowed) {
    if (phase_ != Phase::playing) return false;
    count(std::min({sure, mine_, theirs_}));
    Decision d = decision_;
    for (; settled_ < sure && settled_ < (s_.host ? mine_ : theirs_); ++settled_) {
        Decision o;
        if (read_order((s_.host ? my_ : their_)[settled_ % kRing].order, o) && allowed && o.delay <= kMaxDelay) d = o;
    }
    if (d == decision_ || (d.method == Method::rollback && !can_roll_back())) return false;
    tried_ |= decision_.method == Method::rollback && d.method == Method::delay;
    decision_ = d;
    top_ = -1;
    my_lead_ = their_lead_ = 0;
    return true;
}

std::array<Input, 2> Session::guess(std::uint32_t f) const {
    if (f < theirs_) return take(f);
    Input t = theirs_ ? their_[(theirs_ - 1) % kRing] : Input{};
    t.order = 0;
    return s_.host ? std::array{my_[f % kRing], t} : std::array{t, my_[f % kRing]};
}

std::array<Input, 2> Session::take(std::uint32_t f) const {
    const Input &m = my_[f % kRing], &t = their_[f % kRing];
    return s_.host ? std::array{m, t} : std::array{t, m};
}

void Session::state_hash(std::uint32_t frame, std::uint64_t hash) {
    my_hash_[frame % kRing] = {frame, hash};
    last_hash_ = frame;
    check(frame);
}

void Session::check(std::uint32_t f) {
    const Hash &m = my_hash_[f % kRing], &t = their_hash_[f % kRing];
    if (m.frame != f || t.frame != f || m.value == t.value || phase_ != Phase::playing) return;
    desync_frame_ = f;
    leave(0, Bye::desync);
}

// What one side sees is off by the same amount on both (when in the frame it looks, how long a packet waits): half the difference is not.
double Session::lead(double now, std::uint32_t frame) {
    if (top_ < 0 || phase_ != Phase::playing) return 0;
    my_lead_ += 0.1 * (static_cast<double>(frame) - (top_ + (now - top_at_ + line_.rtt_ms / 2) / kFrameMs) - my_lead_);
    return (my_lead_ - their_lead_) / 2;
}

void Session::want_rematch(double now) {
    if (phase_ != Phase::playing) return;
    want_ = true;
    send_inputs(now);
}

void Session::receive(double now, std::span<const std::uint8_t> data) {
    Packet p;
    if (phase_ == Phase::closed || !decode(data, p)) { ++rejected_; return; }
    if (p.type == Type::hello) {
        if (p.host == s_.host) { ++rejected_; return; }
        last_heard_ = now;
        if (!known_) {
            if (const Refusal r = compare(s_.id, p.id); r != Refusal::none) { refuse(r); return; }
            if (!s_.host && (s_.fits && !s_.fits(p.terms))) { refuse(Refusal::terms); return; }
            known_ = true;
            peer_cap_ = p.cap;
            peer_name_ = clean_name(std::string(p.name.data(), strnlen(p.name.data(), p.name.size())));
            if (!s_.host) s_.terms = p.terms;
            else if (s_.neutral && s_.agree) s_.terms = s_.agree(s_.terms, p.terms);
            hello(now);
        }
        peer_wish_ = p.wish;
        peer_least_ = std::clamp<int>(p.least, 0, kMaxDelay);
        if (!s_.host) host_plan_ = p.plan;
        if (p.heard && phase_ == Phase::greeting) phase_ = Phase::lobby;
        return;
    }
    if (p.type == Type::refuse) {
        if (phase_ == Phase::playing) { ++rejected_; return; }
        refusal_ = p.reason >= 1 && p.reason <= static_cast<std::uint8_t>(Refusal::terms) ? static_cast<Refusal>(p.reason) : Refusal::protocol;
        close(Bye::refused, true);
        return;
    }
    if (p.type == Type::bye) { close(p.reason >= 1 && p.reason <= static_cast<std::uint8_t>(Bye::mode) ? static_cast<Bye>(p.reason) : Bye::left, true); return; }
    if (!known_) { ++rejected_; return; }
    last_heard_ = now;
    if (phase_ == Phase::greeting) phase_ = Phase::lobby;  // only who has read my greeting goes on to this
    switch (p.type) {
    case Type::ping: {
        peer_cap_ = p.cap;
        p.type = Type::pong;
        send(p);
        break;
    }
    case Type::pong:
        if (Ping &q = pings_[p.seq % kPings]; q.seq == p.seq && q.rtt < 0) q.rtt = now - q.at;
        else ++rejected_;
        break;
    case Type::propose:
        if (s_.host || p.decision.delay > kMaxDelay || p.decision.rollback > 7) { ++rejected_; break; }
        if (p.decision.method == Method::rollback && !can_roll_back()) { refuse(Refusal::connection); break; }
        if (p.match == static_cast<std::uint8_t>(match_ + 1) && (phase_ != Phase::playing || want_)) {
            begin(match_ + 1, p.decision);
        }
        if (phase_ == Phase::playing && p.match == static_cast<std::uint8_t>(match_)) {  // also when the answer was lost
            p.type = Type::accept;
            p.decision = decision_;
            send(p);
        }
        break;
    case Type::accept:
        if (s_.host && phase_ == Phase::agreeing && p.match == static_cast<std::uint8_t>(proposed_match_) && p.decision == proposed_) begin(proposed_match_, proposed_);
        break;
    case Type::want_rematch:
        if (phase_ == Phase::playing && p.match == static_cast<std::uint8_t>(match_ + 1)) other_wants_ = true;
        break;
    case Type::input: {
        // The other side is already playing what was agreed: its "yes" was lost on the way.
        if (s_.host && phase_ == Phase::agreeing && proposed_match_ == match_ + 1 && p.match == static_cast<std::uint8_t>(proposed_match_)) begin(proposed_match_, proposed_);
        if (phase_ != Phase::playing || p.match != static_cast<std::uint8_t>(match_)) break;
        their_lead_ = p.lead / 100.0;
        if (const double top = static_cast<double>(p.first) + static_cast<double>(p.inputs.size()) - decision_.delay - 1; !p.inputs.empty() && top > top_ && top < theirs_ + kRing) top_ = top, top_at_ = now;
        if (p.ack > acked_ && p.ack <= mine_) acked_ = p.ack;
        for (std::uint32_t i = 0; i < p.inputs.size(); ++i) {
            const std::uint32_t f = p.first + i;
            if (f < theirs_ || f >= theirs_ + kRing / 2 || have_[f % kRing]) continue;
            their_[f % kRing] = p.inputs[i];
            have_[f % kRing] = true;
        }
        while (have_[theirs_ % kRing]) { have_[(theirs_ + kRing / 2) % kRing] = false; ++theirs_; }
        if (p.hash_frame != ~0u) {
            their_hash_[p.hash_frame % kRing] = {p.hash_frame, p.hash};
            check(p.hash_frame);
        }
        break;
    }
    default: ++rejected_;
    }
}

}
