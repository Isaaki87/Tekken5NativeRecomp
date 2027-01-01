// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// crypto.hpp with the library every Linux has: OpenSSL 3 (libcrypto.so.3, Apache-2.0). For the meeting server.
#include "ironnet/transport/crypto.hpp"

#include <algorithm>
#include <cstring>

#include <sys/random.h>

#if __has_include(<openssl/evp.h>)
#include <openssl/evp.h>
#include <openssl/hmac.h>
#else
// The library is there and its headers are not: what is used of it, as its manual says. These have been the same since version 1.1.1.
extern "C" {
struct EVP_PKEY;
struct EVP_PKEY_CTX;
struct EVP_MD;
struct EVP_CIPHER;
struct EVP_CIPHER_CTX;
struct ENGINE;
const EVP_MD *EVP_sha256(void);
int EVP_Digest(const void *data, std::size_t count, unsigned char *md, unsigned int *size, const EVP_MD *type, ENGINE *impl);
unsigned char *HMAC(const EVP_MD *md, const void *key, int key_len, const unsigned char *data, std::size_t data_len, unsigned char *out, unsigned int *out_len);
EVP_PKEY *EVP_PKEY_new_raw_private_key(int type, ENGINE *e, const unsigned char *key, std::size_t len);
EVP_PKEY *EVP_PKEY_new_raw_public_key(int type, ENGINE *e, const unsigned char *key, std::size_t len);
int EVP_PKEY_get_raw_public_key(const EVP_PKEY *k, unsigned char *pub, std::size_t *len);
void EVP_PKEY_free(EVP_PKEY *k);
EVP_PKEY_CTX *EVP_PKEY_CTX_new(EVP_PKEY *k, ENGINE *e);
void EVP_PKEY_CTX_free(EVP_PKEY_CTX *c);
int EVP_PKEY_derive_init(EVP_PKEY_CTX *c);
int EVP_PKEY_derive_set_peer(EVP_PKEY_CTX *c, EVP_PKEY *peer);
int EVP_PKEY_derive(EVP_PKEY_CTX *c, unsigned char *key, std::size_t *len);
const EVP_CIPHER *EVP_aes_256_gcm(void);
EVP_CIPHER_CTX *EVP_CIPHER_CTX_new(void);
void EVP_CIPHER_CTX_free(EVP_CIPHER_CTX *c);
int EVP_CipherInit_ex(EVP_CIPHER_CTX *c, const EVP_CIPHER *type, ENGINE *impl, const unsigned char *key, const unsigned char *iv, int enc);
int EVP_CipherUpdate(EVP_CIPHER_CTX *c, unsigned char *out, int *outl, const unsigned char *in, int inl);
int EVP_CipherFinal_ex(EVP_CIPHER_CTX *c, unsigned char *out, int *outl);
int EVP_CIPHER_CTX_ctrl(EVP_CIPHER_CTX *c, int type, int arg, void *ptr);
}
#define EVP_PKEY_X25519 1034
#define EVP_CTRL_AEAD_GET_TAG 0x10
#define EVP_CTRL_AEAD_SET_TAG 0x11
#endif

namespace ironnet {
namespace {
struct Key { EVP_PKEY *k; ~Key() { EVP_PKEY_free(k); } };
struct Cipher {
    EVP_CIPHER_CTX *c = EVP_CIPHER_CTX_new();
    ~Cipher() { EVP_CIPHER_CTX_free(c); }
};
std::array<std::uint8_t, 12> number(std::uint64_t nonce) {
    std::array<std::uint8_t, 12> iv{};
    for (int i = 0; i < 8; ++i) iv[static_cast<std::size_t>(11 - i)] = static_cast<std::uint8_t>(nonce >> (8 * i));
    return iv;
}
EVP_CIPHER_CTX *ready(const Block &key, std::uint64_t nonce, View extra, int enc) {
    thread_local Cipher c;
    const auto iv = number(nonce);
    int n = 0;
    if (!c.c || EVP_CipherInit_ex(c.c, EVP_aes_256_gcm(), nullptr, key.data(), iv.data(), enc) != 1) return nullptr;
    if (!extra.empty() && EVP_CipherUpdate(c.c, nullptr, &n, extra.data(), static_cast<int>(extra.size())) != 1) return nullptr;
    return c.c;
}
}

bool random_bytes(std::span<std::uint8_t> out) {
    for (std::size_t at = 0; at < out.size();) {
        const auto n = getrandom(out.data() + at, out.size() - at, 0);
        if (n <= 0) return false;
        at += static_cast<std::size_t>(n);
    }
    return true;
}

Block sha256(View d) {
    Block h{};
    EVP_Digest(d.data(), d.size(), h.data(), nullptr, EVP_sha256(), nullptr);
    return h;
}

Block hmac(View key, View d) {
    Block h{};
    HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()), d.data(), d.size(), h.data(), nullptr);
    return h;
}

bool pair_from(const Block &secret, KeyPair &out) {
    out.secret = secret;
    out.secret[0] &= 248, out.secret[31] = static_cast<std::uint8_t>((out.secret[31] & 127) | 64);
    const Key k{EVP_PKEY_new_raw_private_key(EVP_PKEY_X25519, nullptr, out.secret.data(), 32)};
    std::size_t n = 32;
    return k.k && EVP_PKEY_get_raw_public_key(k.k, out.open.data(), &n) == 1 && n == 32;
}

bool make_pair(KeyPair &out) {
    Block s;
    return random_bytes(s) && pair_from(s, out);
}

bool agree(const KeyPair &mine, const Block &theirs, Block &shared) {
    const Key a{EVP_PKEY_new_raw_private_key(EVP_PKEY_X25519, nullptr, mine.secret.data(), 32)}, b{EVP_PKEY_new_raw_public_key(EVP_PKEY_X25519, nullptr, theirs.data(), 32)};
    if (!a.k || !b.k) return false;
    EVP_PKEY_CTX *c = EVP_PKEY_CTX_new(a.k, nullptr);
    std::size_t n = 32;
    const bool ok = c && EVP_PKEY_derive_init(c) == 1 && EVP_PKEY_derive_set_peer(c, b.k) == 1 && EVP_PKEY_derive(c, shared.data(), &n) == 1 && n == 32;
    EVP_PKEY_CTX_free(c);
    std::uint8_t any = 0;
    for (const std::uint8_t v : shared) any |= v;
    return ok && any;
}

Bytes seal(const Block &key, std::uint64_t nonce, View extra, View plain) {
    Bytes out(plain.size() + 16);
    EVP_CIPHER_CTX *c = ready(key, nonce, extra, 1);
    int n = 0;
    if (!c || (!plain.empty() && EVP_CipherUpdate(c, out.data(), &n, plain.data(), static_cast<int>(plain.size())) != 1)) return {};
    if (EVP_CipherFinal_ex(c, out.data() + n, &n) != 1 || EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_AEAD_GET_TAG, 16, out.data() + plain.size()) != 1) return {};
    return out;
}

bool unseal(const Block &key, std::uint64_t nonce, View extra, View sealed, Bytes &plain) {
    plain.clear();
    if (sealed.size() < 16) return false;
    const std::size_t size = sealed.size() - 16;
    Bytes out(size + 1), tag(sealed.end() - 16, sealed.end());
    EVP_CIPHER_CTX *c = ready(key, nonce, extra, 0);
    int n = 0;
    if (!c || (size && EVP_CipherUpdate(c, out.data(), &n, sealed.data(), static_cast<int>(size)) != 1)) return false;
    if (EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_AEAD_SET_TAG, 16, tag.data()) != 1 || EVP_CipherFinal_ex(c, out.data() + n, &n) != 1) return false;  // nothing is given before it is known to be whole
    out.resize(size);
    plain = std::move(out);
    return true;
}

}
