// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The cryptography IronNet uses, all of it Windows' own (CNG): X25519, AES-256-GCM, SHA-256, HMAC and the system's random numbers.
// Nothing is implemented here but the calls.
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace t5::net {

using Bytes = std::vector<std::uint8_t>;
using View = std::span<const std::uint8_t>;
using Block = std::array<std::uint8_t, 32>;

bool random_bytes(std::span<std::uint8_t> out);
Block sha256(View data);
bool sha256_file(const std::wstring &path, Block &out);
Block hmac(View key, View data);
std::pair<Block, Block> hkdf2(const Block &chain, View material);                 // Noise's HKDF, two outputs
void hkdf3(const Block &chain, View material, Block &a, Block &b, Block &c);

struct KeyPair { Block secret{}, open{}; };
bool make_pair(KeyPair &out);
bool pair_from(const Block &secret, KeyPair &out);       // tests: a known secret
bool agree(const KeyPair &mine, const Block &theirs, Block &shared);  // false also when the result is all zeros

Bytes seal(const Block &key, std::uint64_t nonce, View extra, View plain);          // AES-256-GCM, Noise's nonce; the tag goes last
bool unseal(const Block &key, std::uint64_t nonce, View extra, View sealed, Bytes &plain);

inline View view(const std::string &s) { return {reinterpret_cast<const std::uint8_t *>(s.data()), s.size()}; }
std::string hex(View v);

}
