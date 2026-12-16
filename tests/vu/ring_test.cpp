// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The queue between threads must not lose a wake-up. ring_test empty|full
//   empty: the consumer keeps falling asleep; a message seen only when its 2 s timeout ends is a lost wake-up.
//   full:  the producer keeps falling asleep on a full queue, with no timeout; a lost wake-up is a hang.
#include "gs/queue.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

using namespace ps2::gs::queue;

static std::int64_t now_us() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static void spin(std::uint32_t n) { for (volatile std::uint32_t i = 0; i < n; i = i + 1) {} }

int main(int argc, char **argv) {
    const bool full = argc > 1 && !std::strcmp(argv[1], "full");
    constexpr std::uint32_t kMessages = 3000000;
    static Ring ring;
    ring.start(full ? 4096 : 1u << 20);
    std::atomic<std::uint32_t> received{0};
    std::thread([&] {
        for (std::uint32_t last = ~0u;;) {
            std::this_thread::sleep_for(std::chrono::seconds(10));
            const std::uint32_t n = received.load();
            if (n == last) {
                std::printf("ring_test: hung after %u messages\n", n);
                std::fflush(stdout);
                std::_Exit(1);
            }
            last = n;
        }
    }).detach();
    std::thread producer([&] {
        std::vector<std::uint8_t> data(256);
        std::uint32_t r = 1;
        for (std::uint32_t i = 0; i < kMessages; ++i) {
            r = r * 1664525u + 1013904223u;
            const std::int64_t t = now_us();
            std::memcpy(data.data(), &t, sizeof t);
            ring.post(kVif1, i, 0, data.data(), full ? 256 : 16);
            if (!full) spin(r >> 22);
        }
    });
    std::int64_t worst = 0;
    std::uint32_t late = 0, wrong = 0, r = 7;
    for (std::uint32_t next = 0; next < kMessages;) {
        Header h;
        const std::uint8_t *p = nullptr;
        while (ring.peek(h, p)) {
            std::int64_t t;
            std::memcpy(&t, p, sizeof t);
            const std::int64_t age = now_us() - t;
            if (age > worst) worst = age;
            late += age > 1000000;
            wrong += h.arg0 != next++;
            ring.pop(h);
            received.store(next);
            r = r * 1664525u + 1013904223u;
            if (full) spin(r >> 22);
        }
        if (next < kMessages && late < 3) ring.wait_for_work(2000);
        if (late >= 3) {
            std::printf("ring_test: lost wake-ups, %u messages received\n", next);
            std::fflush(stdout);
            std::_Exit(1);
        }
    }
    producer.join();
    std::printf("ring_test %s: %u messages, %u out of order, %u late, worst %.3f ms\n", full ? "full" : "empty", kMessages, wrong, late, static_cast<double>(worst) / 1000);
    return wrong || late ? 1 : 0;
}
