// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "directory.hpp"

#include <algorithm>
#include <cstring>

namespace t5::net {
namespace {
constexpr std::uint8_t kHead[3] = {'T', '5', 'D'};
constexpr std::size_t kName = 60, kVersion = 24;

struct Out {
    Bytes b;
    template <typename T> void operator()(const T &v) { const auto n = b.size(); b.resize(n + sizeof v); std::memcpy(b.data() + n, &v, sizeof v); }
    void text(const std::string &s, std::size_t n) { const auto at = b.size(); b.resize(at + n); std::memcpy(b.data() + at, s.data(), std::min(n, s.size())); }
};
struct In {
    View b;
    bool ok = true;
    template <typename T> void operator()(T &v) {
        if (b.size() < sizeof v) { ok = false; return; }
        std::memcpy(&v, b.data(), sizeof v);
        b = b.subspan(sizeof v);
    }
    std::string text(std::size_t n) {
        if (b.size() < n) { ok = false; return {}; }
        const auto *s = reinterpret_cast<const char *>(b.data());
        b = b.subspan(n);
        return std::string(s, strnlen(s, n));
    }
    template <typename E> void among(E &v, E last) {
        std::uint8_t x = 0;
        (*this)(x);
        if (x > static_cast<std::uint8_t>(last)) ok = false;
        else v = static_cast<E>(x);
    }
    void addresses(std::vector<Address> &a, std::size_t most) {
        std::uint8_t n = 0;
        (*this)(n);
        if (n > most) ok = false;
        for (int i = 0; ok && i < n; ++i) {
            Address x;
            (*this)(x.ip), (*this)(x.port);
            if (!x.ip || !x.port || x.ip >> 28 >= 14) ok = false;
            else a.push_back(x);
        }
    }
};
void addresses(Out &o, const std::vector<Address> &a, std::size_t most) {
    const auto n = static_cast<std::uint8_t>(std::min(a.size(), most));
    o(n);
    for (std::size_t i = 0; i < n; ++i) o(a[i].ip), o(a[i].port);
}
}

std::uint32_t server_mark(const Block &key) { const Block h = sha256(key); return static_cast<std::uint32_t>(h[0]) << 24 | static_cast<std::uint32_t>(h[1]) << 16 | static_cast<std::uint32_t>(h[2]) << 8 | h[3]; }
std::uint32_t player_mark(const Block &key) {
    Bytes b(key.begin(), key.end());
    b.push_back('p');
    std::uint32_t v;
    const Block h = sha256(b);
    std::memcpy(&v, h.data(), 4);
    return v & 0x3FFFFFFF;
}
std::string mark_text(std::uint32_t m) {
    const std::uint8_t b[] = {static_cast<std::uint8_t>(m >> 22), static_cast<std::uint8_t>(m >> 14), static_cast<std::uint8_t>(m >> 6), static_cast<std::uint8_t>(m << 2)};
    const std::string s = letters(b);
    return s.substr(0, 3) + "-" + s.substr(3, 3);
}

std::string write(const ServerLine &s) {
    Bytes b(s.key.begin(), s.key.end());
    const Block h = sha256(b);
    b.insert(b.end(), {h[0], h[1]});
    return s.host + ":" + std::to_string(s.port) + "/" + letters(b);
}

bool read(const std::string &t, ServerLine &out) {
    const auto slash = t.find('/'), colon = t.find(':');
    ServerLine s;
    Bytes b;
    if (slash == std::string::npos || !from_letters(t.substr(slash + 1), 34, b) || b.size() != 34) return false;
    std::copy_n(b.begin(), 32, s.key.begin());
    const Block h = sha256(s.key);
    if (h[0] != b[32] || h[1] != b[33]) return false;
    if (colon < slash) {
        const std::string p = t.substr(colon + 1, slash - colon - 1);
        if (p.empty() || p.size() > 5 || !std::all_of(p.begin(), p.end(), [](char c) { return c >= '0' && c <= '9'; }) || std::stoi(p) < 1 || std::stoi(p) > 65535) return false;
        s.port = static_cast<std::uint16_t>(std::stoi(p));
    }
    s.host = t.substr(0, std::min(colon, slash));
    if (s.host.empty() || s.host.size() > 200 || !std::all_of(s.host.begin(), s.host.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-'; })) return false;
    out = s;
    return true;
}

Bytes encode(const Report &r) {
    Out o;
    o(r.seq), o(r.ping), o(r.want), o(r.id.protocol), o(r.id.edition), o(r.id.engine), o(r.id.game), o(r.place);
    o(r.place == Place::open ? r.secret : Secret{}), o(r.room), o(r.met), o(r.how);
    o.text(r.version, kVersion), o.text(r.name, kName);
    addresses(o, r.local, 3);
    return o.b;
}
bool decode(View d, Report &r) {
    In i{d};
    r = {};
    i(r.seq), i(r.ping), i.among(r.want, Want::leave), i(r.id.protocol), i(r.id.edition), i(r.id.engine), i(r.id.game), i.among(r.place, Place::full);
    i(r.secret), i(r.room), i(r.met), i.among(r.how, How::busy);
    r.version = clean_version(i.text(kVersion)), r.name = clean_name(i.text(kName));
    i.addresses(r.local, 3);
    return i.ok && i.b.empty() && r.id.edition >= 1 && r.id.edition <= 2;
}

Bytes encode(const News &n) {
    Out o;
    o(n.seq), o(n.standing), o(n.online), o(n.seeking), o(n.page), o(n.pages);
    o(static_cast<std::uint8_t>(n.meeting ? 1 : 0));
    if (n.meeting) {
        const Meeting &m = *n.meeting;
        o(m.token), o(static_cast<std::uint8_t>(m.host)), o(m.secret), o(m.mark), o.text(m.name, kName);
        addresses(o, m.at, 4);
    }
    const auto k = static_cast<std::uint8_t>(std::min(n.rooms.size(), kMaxListed));
    o(k);
    for (std::size_t i = 0; i < k; ++i) {
        const Listed &l = n.rooms[i];
        o(l.room), o(l.edition), o(l.match), o(l.ping), o(l.mark), o.text(l.version, kVersion), o.text(l.name, kName);
    }
    return o.b;
}
bool decode(View d, News &n) {
    In i{d};
    n = {};
    std::uint8_t any = 0, k = 0;
    i(n.seq), i.among(n.standing, Standing::wait), i(n.online), i(n.seeking), i(n.page), i(n.pages), i(any);
    if (any) {
        Meeting m;
        std::uint8_t host = 0;
        i(m.token), i(host), i(m.secret), i(m.mark);
        m.name = clean_name(i.text(kName));
        i.addresses(m.at, 4);
        m.host = host == 1;
        if (!m.token || m.at.empty()) return false;
        n.meeting = m;
    }
    i(k);
    if (k > kMaxListed) return false;
    for (int x = 0; i.ok && x < k; ++x) {
        Listed l;
        i(l.room), i(l.edition), i.among(l.match, Refusal::terms), i(l.ping), i(l.mark);
        l.version = clean_version(i.text(kVersion)), l.name = clean_name(i.text(kName));
        if (!l.room || l.edition < 1 || l.edition > 2) return false;
        n.rooms.push_back(l);
    }
    return i.ok && i.b.empty() && n.pages <= kMaxPages && n.page < std::max<int>(1, n.pages);
}

// ---- the player's side

void DirectoryClient::call(double now) {
    if (!calling_) {
        calling_.emplace(me_, server_, view(kDirectoryPrologue));
        first_ = calling_->write({});
        cookie_ = {};
    }
    if (first_.empty()) { state_ = State::unreachable; return; }
    Bytes p{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::call), kDirectoryVersion};
    p.insert(p.end(), cookie_.begin(), cookie_.end());
    p.insert(p.end(), first_.begin(), first_.end());
    send_(where_.address(), p);
    called_ = now;
}

void DirectoryClient::say(double now) {
    ++wish.seq;
    at_[wish.seq % at_.size()] = now;
    Bytes p{kHead[0], kHead[1], kHead[2], static_cast<std::uint8_t>(Dir::talk)};
    const Bytes c = channel_.close(encode(wish));
    p.insert(p.end(), c.begin(), c.end());
    send_(where_.address(), p);
    said_ = now;
}

void DirectoryClient::leave() {
    if (state_ != State::in) return;
    wish.want = Want::leave;
    for (int i = 0; i < 3; ++i) say(said_ + 1);
    state_ = State::calling;
}

void DirectoryClient::tick(double now) {
    if (since_ < 0) since_ = now;
    if (!where_.done()) return;
    if (where_.failed()) { state_ = State::unreachable; return; }
    if (state_ == State::in) {
        if (now - heard_ > kSilence) {  // it has gone, or this computer has another address now: from the beginning
            state_ = State::calling, since_ = now, every_ = 400;
            calling_.reset(), rooms_.clear(), online_ = seeking_ = 0;
        } else if (now - said_ >= kEvery) say(now);
        return;
    }
    if (now - called_ < every_) return;
    if (now - since_ > 4000 && state_ == State::calling) state_ = State::unreachable;  // it goes on trying, each time less often
    call(now);
    every_ = std::min(every_ * 1.5, 8000.0);
}

bool DirectoryClient::receive(double now, View d, const Address &from) {
    if (d.size() < 4 || std::memcmp(d.data(), kHead, 3)) return false;
    if (!where_.done() || where_.failed() || !(from == where_.address())) return true;
    const View body = d.subspan(4);
    Bytes plain;
    switch (static_cast<Dir>(d[3])) {
    case Dir::cookie:  // with the beginning of my own greeting: nobody else has seen it
        if (state_ == State::in || body.size() != 24 || first_.size() < 8 || std::memcmp(body.data(), first_.data(), 8) || !std::memcmp(body.data() + 8, cookie_.data(), 16)) return true;
        std::memcpy(cookie_.data(), body.data() + 8, 16);
        call(now);
        return true;
    case Dir::answer: {
        if (state_ == State::in || !calling_) return true;
        KnownHandshake h = *calling_;  // a copy: a false answer must not spoil it for the true one
        if (!h.read(body, plain)) return true;
        channel_ = Channel(h.send_key(), h.receive_key());
        calling_.reset(), first_.clear();
        state_ = State::in, heard_ = now, refusal_ = 0;
        listing_ = 0, answers_ = 0;
        wish.seq = 0;
        say(now);
        return true;
    }
    case Dir::no:  // not signed: only a hint, the calls go on
        if (state_ != State::in && body.size() == 9 && first_.size() >= 8 && !std::memcmp(body.data(), first_.data(), 8)) state_ = State::refused, refusal_ = body[8];
        return true;
    case Dir::talk: break;
    default: return true;
    }
    News n;
    if (state_ != State::in || !channel_.open(body, plain) || !decode(plain, n)) return true;
    heard_ = now;
    standing_ = n.standing, online_ = n.online, seeking_ = n.seeking;
    if (n.meeting && std::find(met_.begin(), met_.end(), n.meeting->token) == met_.end()) met_[mets_++ % met_.size()] = n.meeting->token, waiting_.push_back(*n.meeting);
    if (!n.seq || n.seq > wish.seq || wish.seq - n.seq >= at_.size()) return true;
    if (n.page == 0) {
        times_[answers_++ % times_.size()] = now - at_[n.seq % at_.size()];
        auto t = times_;
        const auto k = std::min<std::size_t>(answers_, t.size());
        std::sort(t.begin(), t.begin() + static_cast<std::ptrdiff_t>(k));
        wish.ping = static_cast<std::uint16_t>(std::clamp(t[(k - 1) / 2], 1.0, 9999.0));
    }
    if (wish.want == Want::look && n.pages) {  // a list in several packets is shown when all have come
        if (n.seq != listing_) listing_ = n.seq, next_.clear();
        if (next_.size() == n.page * kMaxListed) next_.insert(next_.end(), n.rooms.begin(), n.rooms.end());
        if (n.page + 1 == n.pages && next_.size() == n.page * kMaxListed + n.rooms.size()) rooms_ = next_;
    } else if (wish.want == Want::look) rooms_.clear();
    return true;
}

std::optional<Meeting> DirectoryClient::meet() {
    if (waiting_.empty()) return std::nullopt;
    Meeting m = waiting_.front();
    waiting_.erase(waiting_.begin());
    return m;
}

}
