// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "noise.hpp"

#include <cstring>
#include <tuple>

namespace t5::net {

Handshake::Handshake(bool initiator, const Block &psk, View prologue, const KeyPair *fixed) : initiator_(initiator), psk_(psk) {
    static constexpr char kName[] = "Noise_NNpsk0_25519_AESGCM_SHA256";
    static_assert(sizeof kName == 33);  // 32 letters: the first hash is the name itself
    std::memcpy(hash_.data(), kName, 32);
    chain_ = hash_;
    hash(prologue);
    if (fixed) fixed_ = *fixed;
}

void Handshake::hash(View v) {
    Bytes b(hash_.begin(), hash_.end());
    b.insert(b.end(), v.begin(), v.end());
    hash_ = sha256(b);
}
void Handshake::key(View material) {
    std::tie(chain_, key_) = hkdf2(chain_, material);
    nonce_ = 0;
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
    const Bytes c = seal(key_, nonce_++, hash_, payload);
    if (c.empty()) return {};
    hash(c);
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
    const View c = m.subspan(32);
    if (!unseal(key_, nonce_++, hash_, c, payload)) return false;
    hash(c);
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
