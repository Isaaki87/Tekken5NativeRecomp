// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// T5_COP2=check: every COP2 arithmetic operation of the game, vector against reference, and how often each one runs.
#include "ps2/vu.hpp"

#include <cstdio>

namespace {

struct Counts {
    unsigned long long n[5][16]{}, different = 0;
    ~Counts() {
        static constexpr const char *kNames[5] = {"add", "sub", "mul", "madd", "msub"};
        unsigned long long total = 0;
        for (int op = 0; op < 5; ++op)
            for (int d = 0; d < 16; ++d) {
                total += n[op][d];
                if (n[op][d]) std::fprintf(stderr, "[cop2-count] %s dest %X: %llu\n", kNames[op], d, n[op][d]);
            }
        std::fprintf(stderr, "[cop2-check-final] %llu operations, %llu mismatches\n", total, different);
    }
} g_counts;

}

namespace ps2::vu {

void cop2_check(unsigned op, unsigned dest, bool same, const Reg128 &s, const Reg128 &t) {
    ++g_counts.n[op][dest];
    if (!same && ++g_counts.different <= 10) std::fprintf(stderr, "[cop2-check] MISMATCH op %u dest %X s %08X.. t %08X..\n", op, dest, s.w[0], t.w[0]);
}

}
