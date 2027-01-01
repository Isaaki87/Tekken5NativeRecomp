// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The line between the two players, closed to everybody else: Noise_NNpsk0_25519_AESGCM_SHA256 (noiseprotocol.org, revision 34).
// The secret of the invitation is the pre-shared key: who does not have it can neither enter, nor read, nor change anything. The keys of
// each session are new and are never written anywhere, so an invitation that leaks later does not open what was already played.
#pragma once

#include "ironnet/transport/crypto.hpp"

#include <optional>

namespace ironnet {

// What every handshake of Noise carries from one message to the next.
class Transcript {
protected:
    Transcript(const char (&name)[33], View prologue);
    void hash(View v);
    void key(View material);
    Bytes closed(View plain);                  // empty: it could not be done
    bool opened(View sealed, Bytes &plain);
    Block chain_, hash_, key_{};
    std::uint64_t nonce_ = 0;
};

class Handshake : Transcript {
public:
    Handshake(bool initiator, const Block &psk, View prologue, const KeyPair *fixed = nullptr);  // fixed: tests
    Bytes write(View payload);                 // the initiator's first message, or the answer
    bool read(View message, Bytes &payload);   // false: not with this secret, or damaged; the object is then of no more use
    bool done() const { return turn_ == 2; }
    Block send_key() const { return initiator_ ? a_ : b_; }
    Block receive_key() const { return initiator_ ? b_ : a_; }

private:
    bool initiator_;
    int turn_ = 0;
    Block psk_, a_{}, b_{}, other_{};
    std::optional<KeyPair> fixed_;
    KeyPair mine_;
};

// Noise_IK_25519_AESGCM_SHA256: who calls knows beforehand the key of who answers, and proves its own. The line with a meeting server: nobody
// can pass for the server, and nobody can pass for a player it has already seen.
class KnownHandshake : Transcript {
public:
    KnownHandshake(const KeyPair &me, const Block &server, View prologue, const KeyPair *fixed = nullptr);  // the one who calls
    KnownHandshake(const KeyPair &me, View prologue, const KeyPair *fixed = nullptr);                       // the server
    Bytes write(View payload);
    bool read(View message, Bytes &payload);
    const Block &other() const { return theirs_; }  // the key the other has proved to have
    Block send_key() const { return initiator_ ? a_ : b_; }
    Block receive_key() const { return initiator_ ? b_ : a_; }
    static constexpr std::size_t kFirst = 96, kSecond = 48;  // bytes of each message with an empty payload

private:
    bool mix(const KeyPair &mine, const Block &theirs);
    bool initiator_;
    int turn_ = 0;
    KeyPair me_, e_;
    Block theirs_{}, their_e_{}, a_{}, b_{};
    std::optional<KeyPair> fixed_;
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
