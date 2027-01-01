// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/transport/noise.hpp"

#include <cstring>
#include <tuple>

namespace ironnet {

Transcript::Transcript(const char (&name)[33], View prologue) {  // up to 32 letters: the first hash is the name itself, with zeros after it
    std::memcpy(hash_.data(), name, 32);
    chain_ = hash_;
    hash(prologue);
}

void Transcript::hash(View v) {
    Bytes b(hash_.begin(), hash_.end());
    b.insert(b.end(), v.begin(), v.end());
    hash_ = sha256(b);
}
void Transcript::key(View material) {
    std::tie(chain_, key_) = hkdf2(chain_, material);
    nonce_ = 0;
}
Bytes Transcript::closed(View plain) {
    Bytes c = seal(key_, nonce_++, hash_, plain);
    if (!c.empty()) hash(c);
    return c;
}
bool Transcript::opened(View sealed, Bytes &plain) {
    if (!unseal(key_, nonce_++, hash_, sealed, plain)) return false;
    hash(sealed);
    return true;
}

Handshake::Handshake(bool initiator, const Block &psk, View prologue, const KeyPair *fixed) : Transcript("Noise_NNpsk0_25519_AESGCM_SHA256", prologue), initiator_(initiator), psk_(psk) {
    if (fixed) fixed_ = *fixed;
}

// Both messages are [psk,] e [, ee] and a closed payload; only who reads and who writes changes.
Bytes Handshake::write(View payload) {
    if ((turn_ == 0) != initiator_ || turn_ > 1) return {};
    if (turn_ == 0) { Block t; hkdf3(chain_, psk_, chain_, t, key_); nonce_ = 0; hash(t); }
    if (fixed_) mine_ = *fixed_;
    else if (!make_pair(mine_)) return {};
    Bytes out(mine_.open.begin(), mine_.open.end());
    hash(mine_.open);
    key(mine_.open);
    if (turn_ == 1) {
        Block s;
        if (!agree(mine_, other_, s)) return {};
        key(s);
    }
    const Bytes c = closed(payload);
    if (c.empty()) return {};
    out.insert(out.end(), c.begin(), c.end());
    if (++turn_ == 2) std::tie(a_, b_) = hkdf2(chain_, {});
    return out;
}

bool Handshake::read(View m, Bytes &payload) {
    if ((turn_ == 0) == initiator_ || turn_ > 1 || m.size() < 48) return false;
    if (turn_ == 0) { Block t; hkdf3(chain_, psk_, chain_, t, key_); nonce_ = 0; hash(t); }
    std::memcpy(other_.data(), m.data(), 32);
    hash(other_);
    key(other_);
    if (turn_ == 1) {
        Block s;
        if (!agree(mine_, other_, s)) return false;
        key(s);
    }
    if (!opened(m.subspan(32), payload)) return false;
    if (++turn_ == 2) std::tie(a_, b_) = hkdf2(chain_, {});
    return true;
}

// The name has 28 letters; the rest are zeros, as Noise says.
static constexpr char kKnown[33] = "Noise_IK_25519_AESGCM_SHA256";
KnownHandshake::KnownHandshake(const KeyPair &me, const Block &server, View prologue, const KeyPair *fixed) : Transcript(kKnown, prologue), initiator_(true), me_(me), theirs_(server) {
    if (fixed) fixed_ = *fixed;
    hash(server);
}
KnownHandshake::KnownHandshake(const KeyPair &me, View prologue, const KeyPair *fixed) : Transcript(kKnown, prologue), initiator_(false), me_(me) {
    if (fixed) fixed_ = *fixed;
    hash(me.open);
}

bool KnownHandshake::mix(const KeyPair &mine, const Block &theirs) {
    Block s;
    if (!agree(mine, theirs, s)) return false;
    key(s);
    return true;
}

// First e, es, s, ss and a payload; then e, ee, se and a payload.
Bytes KnownHandshake::write(View payload) {
    if ((turn_ == 0) != initiator_ || turn_ > 1) return {};
    if (fixed_) e_ = *fixed_;
    else if (!make_pair(e_)) return {};
    Bytes out(e_.open.begin(), e_.open.end());
    hash(e_.open);
    if (turn_ == 0) {
        if (!mix(e_, theirs_)) return {};
        const Bytes s = closed(me_.open);
        if (s.empty() || !mix(me_, theirs_)) return {};
        out.insert(out.end(), s.begin(), s.end());
    } else if (!mix(e_, their_e_) || !mix(e_, theirs_)) return {};
    const Bytes c = closed(payload);
    if (c.empty()) return {};
    out.insert(out.end(), c.begin(), c.end());
    if (++turn_ == 2) std::tie(a_, b_) = hkdf2(chain_, {});
    return out;
}

bool KnownHandshake::read(View m, Bytes &payload) {
    if ((turn_ == 0) == initiator_ || turn_ > 1 || m.size() < (turn_ ? kSecond : kFirst)) return false;
    std::memcpy(their_e_.data(), m.data(), 32);
    hash(their_e_);
    m = m.subspan(32);
    if (turn_ == 0) {
        Bytes s;
        if (!mix(me_, their_e_) || !opened(m.first(48), s)) return false;
        std::memcpy(theirs_.data(), s.data(), 32);
        if (!mix(me_, theirs_)) return false;
        m = m.subspan(48);
    } else if (!mix(e_, their_e_) || !mix(me_, their_e_)) return false;
    if (!opened(m, payload)) return false;
    if (++turn_ == 2) std::tie(a_, b_) = hkdf2(chain_, {});
    return true;
}

Bytes Channel::close(View plain) {
    Bytes p(8);
    const std::uint64_t n = next_++;
    std::memcpy(p.data(), &n, 8);
    const Bytes c = seal(out_, n, View(p).first(8), plain);
    if (c.empty()) return {};
    p.insert(p.end(), c.begin(), c.end());
    return p;
}

bool Channel::open(View p, Bytes &plain) {
    if (p.size() < kExtra) return false;
    std::uint64_t n;
    std::memcpy(&n, p.data(), 8);
    if (n == ~0ull || n + kWindow <= top_) return false;
    const auto word = [this](std::uint64_t x) -> std::uint64_t & { return seen_[x / 64 % seen_.size()]; };
    if (n < top_ && (word(n) >> (n % 64) & 1)) return false;
    if (!unseal(in_, n, p.first(8), p.subspan(8), plain)) return false;  // nothing is remembered of a packet that is not genuine
    if (n >= top_) {
        if (n - top_ >= kWindow) seen_.fill(0);
        else for (std::uint64_t i = top_; i <= n; ++i) word(i) &= ~(1ull << (i % 64));
        top_ = n + 1;
    }
    word(n) |= 1ull << (n % 64);
    return true;
}

}
