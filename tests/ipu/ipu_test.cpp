// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The video decoder's arithmetic against its plain definition: bit reads, inverse transform and colour conversion.
// ipu_test [--inject]: the second form breaks one sample, which must be noticed.
#include "ipu/kernels.hpp"

#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

namespace k = ps2::ipu::kernels;

int main(int argc, char **argv) {
    const bool inject = argc > 1 && std::strcmp(argv[1], "--inject") == 0;
    std::mt19937_64 r(5);
    const auto upto = [&r](std::uint64_t n) { return static_cast<int>(r() % n); };
    std::uint64_t cases = 0, wrong = 0;

    std::vector<std::uint8_t> in(40);
    for (int round = 0; round < 20000; ++round) {
        for (auto &b : in) b = static_cast<std::uint8_t>(r());
        const std::size_t size = r() % (in.size() + 1);
        for (std::size_t bit = 0; bit < size * 8 + 70; bit += 1 + r() % 5) {
            const unsigned n = static_cast<unsigned>(upto(33));
            ++cases, wrong += k::bits_at(in.data(), size, bit, n) != k::reference::bits_at(in.data(), size, bit, n);
        }
    }
    const std::uint64_t bits = cases;

    // Every single coefficient at its limits, then blocks as sparse or as full as they come, up to the saturated ones.
    const auto block = [&](const int *f) {
        std::int16_t a[64], b[64];
        k::idct(f, a), k::reference::idct(f, b);
        if (inject && cases % 1000 == 0) a[7] ^= 1;
        ++cases, wrong += std::memcmp(a, b, sizeof a) != 0;
    };
    for (int at = 0; at < 64; ++at)
        for (int v = -2048; v < 2048; ++v) {
            int f[64] = {};
            f[at] = v;
            block(f);
        }
    for (int round = 0; round < 1500000; ++round) {
        int f[64] = {};
        const int filled = round % 5 == 4 ? 64 : 1 + upto(12), range = 1 << (1 + upto(11));
        for (int i = 0; i < filled; ++i) f[filled == 64 ? i : upto(64)] = round % 97 == 0 ? (r() & 1 ? 2047 : -2048) : upto(static_cast<std::uint64_t>(range) * 2) - range;
        block(f);
    }
    const std::uint64_t blocks = cases - bits;

    for (int round = 0; round < 300000; ++round) {
        std::uint8_t raw[384], a[1024], b[1024];
        for (auto &v : raw) v = round % 3 == 0 ? (r() & 1 ? 255 : 0) : static_cast<std::uint8_t>(r());
        const int th0 = upto(512), th1 = upto(512);
        for (const bool narrow : {false, true}) {
            const std::size_t n = k::convert(raw, narrow, th0, th1, a), m = k::reference::convert(raw, narrow, th0, th1, b);
            ++cases, wrong += n != m || std::memcmp(a, b, n) != 0;
        }
    }
    std::printf("ipu_test: %llu bit reads, %llu blocks, %llu conversions, %llu different\n", static_cast<unsigned long long>(bits), static_cast<unsigned long long>(blocks), static_cast<unsigned long long>(cases - bits - blocks), static_cast<unsigned long long>(wrong));

    // A typical block has few coefficients, near the first one.
    int f[64] = {300, -40, 12, 0, 0, 0, 0, 0, 25, -7};
    std::uint8_t raw[384] = {}, out[1024];
    std::int16_t o[64];
    const auto time = [&](const char *what, auto plain, auto fast) {
        double ns[2];
        int i = 0;
        const auto one = [&](auto &&body) {
            const auto from = std::chrono::steady_clock::now();
            for (int n = 0; n < 200000; ++n) f[0] = n & 255, raw[n % 384] = static_cast<std::uint8_t>(n), body();
            ns[i++] = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - from).count() / 200000;
        };
        one(plain), one(fast);
        std::printf("  %s: %.0f -> %.0f ns\n", what, ns[0], ns[1]);
    };
    time("idct", [&] { k::reference::idct(f, o); }, [&] { k::idct(f, o); });
    time("convert", [&] { k::reference::convert(raw, false, 0, 0, out); }, [&] { k::convert(raw, false, 0, 0, out); });
    return wrong ? 1 : 0;
}
