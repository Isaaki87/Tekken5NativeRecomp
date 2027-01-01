// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "crypto.hpp"

#include <algorithm>
#include <cstring>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>

namespace t5::net {
namespace {

// One handle for each algorithm, opened the first time and kept.
BCRYPT_ALG_HANDLE open(const wchar_t *name, ULONG flags = 0) {
    BCRYPT_ALG_HANDLE h = nullptr;
    return BCryptOpenAlgorithmProvider(&h, name, nullptr, flags) >= 0 ? h : nullptr;
}
BCRYPT_ALG_HANDLE curve() {
    static const BCRYPT_ALG_HANDLE h = [] {
        BCRYPT_ALG_HANDLE a = open(BCRYPT_ECDH_ALGORITHM);
        if (a && BCryptSetProperty(a, BCRYPT_ECC_CURVE_NAME, reinterpret_cast<PUCHAR>(const_cast<wchar_t *>(BCRYPT_ECC_CURVE_25519)), sizeof BCRYPT_ECC_CURVE_25519, 0) < 0) {
            BCryptCloseAlgorithmProvider(a, 0);
            a = nullptr;
        }
        return a;
    }();
    return h;
}
BCRYPT_ALG_HANDLE gcm() {
    static const BCRYPT_ALG_HANDLE h = [] {
        const BCRYPT_ALG_HANDLE a = open(BCRYPT_AES_ALGORITHM);
        if (a) BCryptSetProperty(a, BCRYPT_CHAINING_MODE, reinterpret_cast<PUCHAR>(const_cast<wchar_t *>(BCRYPT_CHAIN_MODE_GCM)), sizeof BCRYPT_CHAIN_MODE_GCM, 0);
        return a;
    }();
    return h;
}
PUCHAR raw(View v) { return const_cast<PUCHAR>(v.data()); }

struct Key {
    BCRYPT_KEY_HANDLE h = nullptr;
    ~Key() { if (h) BCryptDestroyKey(h); }
};

// The header and three numbers of 32 bytes: x, y (none in this curve) and the secret.
struct Blob {
    BCRYPT_ECCKEY_BLOB head;
    std::uint8_t x[32], y[32], d[32];
};

bool load_secret(const KeyPair &p, Key &k) {
    Blob b{};
    b.head = {BCRYPT_ECDH_PRIVATE_GENERIC_MAGIC, 32};
    std::memcpy(b.x, p.open.data(), 32);
    std::memcpy(b.d, p.secret.data(), 32);
    const bool ok = BCryptImportKeyPair(curve(), nullptr, BCRYPT_ECCPRIVATE_BLOB, &k.h, reinterpret_cast<PUCHAR>(&b), sizeof b, BCRYPT_NO_KEY_VALIDATION) >= 0;
    SecureZeroMemory(&b, sizeof b);
    return ok;
}
bool export_pair(BCRYPT_KEY_HANDLE k, KeyPair &out) {
    Blob b{};
    ULONG n = 0;
    if (BCryptExportKey(k, nullptr, BCRYPT_ECCPRIVATE_BLOB, reinterpret_cast<PUCHAR>(&b), sizeof b, &n, 0) < 0 || n != sizeof b) return false;
    std::memcpy(out.open.data(), b.x, 32);
    std::memcpy(out.secret.data(), b.d, 32);
    SecureZeroMemory(&b, sizeof b);
    return true;
}

BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO gcm_info(std::array<std::uint8_t, 12> &iv, std::uint64_t nonce, View extra, PUCHAR tag) {
    iv.fill(0);
    for (int i = 0; i < 8; ++i) iv[static_cast<std::size_t>(11 - i)] = static_cast<std::uint8_t>(nonce >> (8 * i));
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO a;
    BCRYPT_INIT_AUTH_MODE_INFO(a);
    a.pbNonce = iv.data();
    a.cbNonce = 12;
    a.pbAuthData = raw(extra);
    a.cbAuthData = static_cast<ULONG>(extra.size());
    a.pbTag = tag;
    a.cbTag = 16;
    return a;
}

}

bool random_bytes(std::span<std::uint8_t> out) { return BCryptGenRandom(nullptr, out.data(), static_cast<ULONG>(out.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0; }

Block sha256(View d) {
    static const BCRYPT_ALG_HANDLE a = open(BCRYPT_SHA256_ALGORITHM);
    Block h{};
    BCryptHash(a, nullptr, 0, raw(d), static_cast<ULONG>(d.size()), h.data(), 32);
    return h;
}

bool sha256_file(const std::wstring &path, Block &out) {
    static const BCRYPT_ALG_HANDLE a = open(BCRYPT_SHA256_ALGORITHM);
    const HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    BCRYPT_HASH_HANDLE h = nullptr;
    bool ok = BCryptCreateHash(a, &h, nullptr, 0, nullptr, 0, 0) >= 0;
    Bytes b(1 << 20);
    for (DWORD n = 0; ok;) {
        ok = ReadFile(f, b.data(), static_cast<DWORD>(b.size()), &n, nullptr) != 0;
        if (!ok || !n) break;
        ok = BCryptHashData(h, b.data(), n, 0) >= 0;
    }
    ok = ok && BCryptFinishHash(h, out.data(), 32, 0) >= 0;
    if (h) BCryptDestroyHash(h);
    CloseHandle(f);
    return ok;
}

Block hmac(View key, View d) {
    static const BCRYPT_ALG_HANDLE a = open(BCRYPT_SHA256_ALGORITHM, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    Block h{};
    BCryptHash(a, raw(key), static_cast<ULONG>(key.size()), raw(d), static_cast<ULONG>(d.size()), h.data(), 32);
    return h;
}

void hkdf3(const Block &chain, View material, Block &a, Block &b, Block &c) {
    const Block t = hmac(chain, material);
    std::uint8_t m[33] = {1};
    a = hmac(t, {m, 1});
    std::memcpy(m, a.data(), 32); m[32] = 2;
    b = hmac(t, m);
    std::memcpy(m, b.data(), 32); m[32] = 3;
    c = hmac(t, m);
}
std::pair<Block, Block> hkdf2(const Block &chain, View material) {
    Block a, b, c;
    hkdf3(chain, material, a, b, c);
    return {a, b};
}

bool make_pair(KeyPair &out) {
    Key k;
    return BCryptGenerateKeyPair(curve(), &k.h, 255, 0) >= 0 && BCryptFinalizeKeyPair(k.h, 0) >= 0 && export_pair(k.h, out);
}

bool pair_from(const Block &secret, KeyPair &out) {
    out.secret = secret;
    out.secret[0] &= 248, out.secret[31] = static_cast<std::uint8_t>((out.secret[31] & 127) | 64);
    KeyPair any = out;
    any.open.fill(0);
    any.open[0] = 9;
    Block base{}, x;
    base[0] = 9;
    if (!agree(any, base, x)) return false;  // the public key is the agreement with the curve's base point
    out.open = x;
    return true;
}

bool agree(const KeyPair &mine, const Block &theirs, Block &shared) {
    Key k, t;
    Blob b{};
    b.head = {BCRYPT_ECDH_PUBLIC_GENERIC_MAGIC, 32};
    std::memcpy(b.x, theirs.data(), 32);
    b.x[31] &= 127;
    if (!load_secret(mine, k) || BCryptImportKeyPair(curve(), nullptr, BCRYPT_ECCPUBLIC_BLOB, &t.h, reinterpret_cast<PUCHAR>(&b), sizeof b - 32, BCRYPT_NO_KEY_VALIDATION) < 0) return false;
    BCRYPT_SECRET_HANDLE s = nullptr;
    if (BCryptSecretAgreement(k.h, t.h, &s, 0) < 0) return false;
    ULONG n = 0;
    const bool ok = BCryptDeriveKey(s, BCRYPT_KDF_RAW_SECRET, nullptr, shared.data(), 32, &n, 0) >= 0 && n == 32;
    BCryptDestroySecret(s);
    std::reverse(shared.begin(), shared.end());  // Windows gives it as a number, highest byte first
    std::uint8_t any = 0;
    for (const std::uint8_t v : shared) any |= v;
    return ok && any;
}

Bytes seal(const Block &key, std::uint64_t nonce, View extra, View plain) {
    Key k;
    Bytes out(plain.size() + 16);
    std::array<std::uint8_t, 12> iv;
    auto a = gcm_info(iv, nonce, extra, out.data() + plain.size());
    ULONG n = 0;
    if (BCryptGenerateSymmetricKey(gcm(), &k.h, nullptr, 0, raw(key), 32, 0) < 0 ||
        BCryptEncrypt(k.h, raw(plain), static_cast<ULONG>(plain.size()), &a, nullptr, 0, out.data(), static_cast<ULONG>(plain.size()), &n, 0) < 0) return {};
    return out;
}

bool unseal(const Block &key, std::uint64_t nonce, View extra, View sealed, Bytes &plain) {
    if (sealed.size() < 16) return false;
    Key k;
    const View text = sealed.first(sealed.size() - 16);
    // With no output buffer BCryptDecrypt takes the call as a question about its size and says yes WITHOUT looking at the tag. An empty
    // text has no buffer of its own, so there is always one byte more.
    plain.resize(text.size() + 1);
    std::array<std::uint8_t, 12> iv;
    auto a = gcm_info(iv, nonce, extra, raw(sealed.last(16)));
    ULONG n = 0;
    const bool ok = BCryptGenerateSymmetricKey(gcm(), &k.h, nullptr, 0, raw(key), 32, 0) >= 0 &&
                    BCryptDecrypt(k.h, raw(text), static_cast<ULONG>(text.size()), &a, nullptr, 0, plain.data(), static_cast<ULONG>(text.size()), &n, 0) >= 0 && n == text.size();
    plain.resize(ok ? text.size() : 0);
    return ok;
}

std::string hex(View v) {
    // Without a table of digits: next to another text it can look like the one of the game's own printf, which no package may contain.
    const auto digit = [](int x) { return static_cast<char>(x < 10 ? '0' + x : 'a' + x - 10); };
    std::string s;
    for (const std::uint8_t b : v) s += digit(b >> 4), s += digit(b & 15);
    return s;
}

}
