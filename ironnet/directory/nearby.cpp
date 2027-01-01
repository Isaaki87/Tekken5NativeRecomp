// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/directory/nearby.hpp"

#include <algorithm>
#include <cstring>

namespace ironnet {
namespace {
constexpr std::uint8_t kHead[3] = {'I', 'R', 'N'}, kFormat = 3;
constexpr std::size_t kName = kMostName, kVersion = kMostVersion;

template <typename T> void put(std::uint8_t *&p, const T &v) { std::memcpy(p, &v, sizeof v), p += sizeof v; }
template <typename T> void get(const std::uint8_t *&p, T &v) { std::memcpy(&v, p, sizeof v), p += sizeof v; }
void put_text(std::uint8_t *&p, const std::string &s, std::size_t n) { std::memcpy(p, s.data(), std::min(n, s.size())), p += n; }
std::string get_text(const std::uint8_t *&p, std::size_t n) {
    const auto *s = reinterpret_cast<const char *>(p);
    p += n;
    return std::string(s, strnlen(s, n));
}

}

Bytes encode(const Notice &n) {
    Bytes b(kNoticeSize);
    std::uint8_t *p = b.data();
    const Card &c = n.card;
    put(p, kHead), put(p, n.kind), put(p, kFormat), put(p, n.who), put(p, n.stamp);
    put(p, c.place), put(p, c.id.protocol), put(p, c.id.title), put(p, c.id.edition), put(p, c.id.engine), put(p, c.id.game);
    put(p, c.place == Place::open || c.place == Place::seeking ? c.secret : std::array<std::uint8_t, 16>{});
    put_text(p, c.version, kVersion), put_text(p, c.name, kName);
    return b;
}

bool decode(View d, Notice &n) {
    if (d.size() != kNoticeSize || std::memcmp(d.data(), kHead, 3) || (d[3] != kAsk && d[3] != kHere) || d[4] != kFormat) return false;
    const std::uint8_t *p = d.data() + 3;
    std::uint8_t format, place;
    n = {};
    Card &c = n.card;
    get(p, n.kind), get(p, format), get(p, n.who), get(p, n.stamp), get(p, place);
    get(p, c.id.protocol), get(p, c.id.title), get(p, c.id.edition), get(p, c.id.engine), get(p, c.id.game), get(p, c.secret);
    c.version = clean_version(get_text(p, kVersion));
    c.name = clean_name(get_text(p, kName));
    if (place > static_cast<std::uint8_t>(Place::seeking) || !valid(c.id) || !n.who) return false;
    c.place = static_cast<Place>(place);
    return true;
}

void Nearby::tick(double now) {
    std::erase_if(found_, [&](const Found &f) { return now - f.heard > kForget; });
    if (now - asked_ < kEvery) return;
    asked_ = now;
    Notice n{kAsk, who_, static_cast<std::uint32_t>(static_cast<std::int64_t>(now * 100)), mine_};  // hundredths of a millisecond
    const Bytes b = encode(n);
    for (const Address &a : everyone_) send_(a, b);
    for (const Found &f : found_) if (std::find(everyone_.begin(), everyone_.end(), f.at) == everyone_.end()) send_(f.at, b);  // wireless networks lose what is for everybody
}

void Nearby::receive(double now, View d, const Address &from) {
    Notice n;
    if (!is_private(from.ip) || !decode(d, n)) { ++dropped_; return; }
    if (n.who == who_) return;  // my own question
    auto f = std::find_if(found_.begin(), found_.end(), [&](const Found &x) { return x.who == n.who; });
    if (f == found_.end()) {
        if (found_.size() >= kMost) { ++dropped_; return; }
        found_.push_back({n.who, from, n.card, -1, now});
        f = found_.end() - 1;
    } else if (!(f->at == from)) {  // the same by another of its addresses: the first stays while it answers
        if (now - f->heard < 2 * kEvery) return;
        f->at = from, f->asked = 0;
    }
    f->card = n.card;
    f->heard = now;
    if (n.kind == kHere) {
        const double ms = static_cast<std::uint32_t>(static_cast<std::uint32_t>(static_cast<std::int64_t>(now * 100)) - n.stamp) / 100.0;
        if (ms < 3000) {
            f->times[f->asked++ % f->times.size()] = ms;
            auto t = f->times;
            const auto k = std::min<std::size_t>(f->asked, t.size());
            std::sort(t.begin(), t.begin() + static_cast<std::ptrdiff_t>(k));
            f->ping = t[(k - 1) / 2];
        }
    } else if (quota_.take(now)) send_(from, encode({kHere, who_, n.stamp, mine_}));
}

}
