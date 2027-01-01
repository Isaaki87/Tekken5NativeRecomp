// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The line between the two players, closed to everybody else: Noise_NNpsk0_25519_AESGCM_SHA256 (noiseprotocol.org, revision 34).
// The secret of the invitation is the pre-shared key: who does not have it can neither enter, nor read, nor change anything. The keys of
// each session are new and are never written anywhere, so an invitation that leaks later does not open what was already played.
#pragma once

#include "crypto.hpp"

#include <optional>

namespace t5::net {

class Handshake {
public:
    Handshake(bool initiator, const Block &psk, View prologue, const KeyPair *fixed = nullptr);  // fixed: tests
    Bytes write(View payload);                 // the initiator's first message, or the answer
    bool read(View message, Bytes &payload);   // false: not with this secret, or damaged; the object is then of no more use
    bool done() const { return turn_ == 2; }
    Block send_key() const { return initiator_ ? a_ : b_; }
    Block receive_key() const { return initiator_ ? b_ : a_; }

private:
    void hash(View v);
    void key(View material);
    bool initiator_;
    int turn_ = 0;
    Block chain_, hash_, key_{}, psk_, a_{}, b_{}, other_{};
    std::uint64_t nonce_ = 0;
    std::optional<KeyPair> fixed_;
    KeyPair mine_;
};

// After it: numbered packets that may be lost, repeated or arrive in any order. Each number is accepted once.
class Channel {
public:
    Channel() = default;
    Channel(const Block &out, const Block &in) : out_(out), in_(in) {}
    Bytes close(View plain);                 // 8 bytes of number, the text and 16 of signature
    bool open(View packet, Bytes &plain);
    static constexpr std::size_t kExtra = 24;
    static constexpr std::uint64_t kWindow = 1024;

private:
    Block out_{}, in_{};
    std::uint64_t next_ = 0, top_ = 0;
    std::array<std::uint64_t, kWindow / 64> seen_{};
};

}
