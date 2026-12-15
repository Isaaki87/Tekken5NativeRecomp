// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Clocks, VU registry, CPU decision, disc code. Synthetic data only.
#include "core/timebase.hpp"
#include "disc/disc.hpp"
#include "simd/kernels.hpp"
#include "vu/program_registry.hpp"

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace t5::vu {
struct State {
    int ran;
};
}

namespace {

int failures = 0;
void check(bool ok, const char *what) {
    if (!ok) ++failures;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
}

template <typename F>
bool throws(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return true;
    }
    return false;
}

// The whole guest run as one hash: what the simulation did at each field and how much audio existed then.
std::uint64_t guest_run(std::uint64_t step, std::uint64_t host_hz, bool stall, t5::PresentationClock &screen) {
    using namespace t5;
    GuestTimeline guest(kPal);
    std::uint64_t h = 1, presents = 0;
    const std::uint64_t end = kEeHz * 20;
    for (std::uint64_t at = 0; at < end;) {
        at = std::min(end, at + step);
        guest.advance_to(at, [&](std::uint64_t k) { h = (h * 0x100000001B3ull) ^ (guest.cycles() * 31 + guest.samples() * 7 + k); });
        if (!host_hz || (stall && at > kEeHz * 5 && at < kEeHz * 7)) continue;  // no presentation at all
        for (; presents * kEeHz / host_hz <= at; ++presents) screen.present(guest.fields());
    }
    return h ^ guest.fields() ^ (guest.samples() << 20);
}

void clocks() {
    using namespace t5;
    PresentationClock none, p30, p60, p144;
    const std::uint64_t reference = guest_run(1000, 0, false, none);
    check(guest_run(1000, 60, false, p60) == reference, "clock: 60 Hz presentation leaves the guest unchanged");
    check(guest_run(77777, 144, false, p144) == reference, "clock: 144 Hz and another slice size leave the guest unchanged");
    check(guest_run(1000, 30, true, p30) == reference, "clock: a 2 s presentation stall leaves the guest unchanged");
    check(p144.repeated() > 0 && p30.skipped() > 0, "clock: the presentation repeats and skips fields");
    check(field_cycle(kNtsc, 60'000) == kEeHz * 1001, "clock: no drift in 60 000 NTSC fields");
    check(field_cycle(kPal, 50 * 3600 * 24) == kEeHz * 3600 * 24, "clock: no drift in a day of PAL fields");
    GuestTimeline g(kPal);
    g.advance_to(kEeHz * 10, [](std::uint64_t) {});
    check(g.fields() == 500 && g.samples() == 480'000, "clock: 10 s of PAL are 500 fields and 480 000 samples");
}

void registry() {
    using namespace t5;
    using simd::Isa;
    const std::uint8_t one[16] = {1}, two[16] = {2}, unknown[16] = {3};
    const vu::ProgramFn s = [](vu::State &v, std::uint32_t) { v.ran = 1; }, sse = [](vu::State &v, std::uint32_t) { v.ran = 2; },
                        avx = [](vu::State &v, std::uint32_t) { v.ran = 3; };
    // the second one claims the first one's hash: a forced collision
    const vu::ProgramDesc list[] = {{vu::content_hash(one), one, {s, sse, avx, nullptr, nullptr}}, {vu::content_hash(one), two, {s, nullptr, nullptr, nullptr, nullptr}}};
    const auto ran = [&](Isa isa, std::span<const std::uint8_t> code) {
        const vu::ProgramRegistry r(list, isa);
        vu::State v{0};
        if (const vu::ProgramFn f = r.resolve(code)) f(v, 0);
        return v.ran;
    };
    check(ran(Isa::Scalar, one) == 1 && ran(Isa::Sse41, one) == 2 && ran(Isa::Avx2, one) == 3, "vu: each ISA gets its variant");
    check(ran(Isa::Avx512, one) == 3 && ran(Isa::Neon, one) == 1, "vu: AVX-512 falls back to AVX2, NEON to scalar");
    check(ran(Isa::Avx2, unknown) == 0, "vu: unknown microcode is not resolved");
    const vu::ProgramDesc collision[] = {{vu::content_hash(two), one, {s, nullptr, nullptr, nullptr, nullptr}}};
    check(vu::ProgramRegistry(collision, Isa::Avx2).resolve(two) == nullptr, "vu: a hash collision does not run the wrong program");
    const vu::ProgramDesc no_reference[] = {{1, one, {nullptr, sse, nullptr, nullptr, nullptr}}};
    check(throws([&] { vu::ProgramRegistry(no_reference, Isa::Sse41); }), "vu: a program without scalar reference is refused");
}

void cpu() {
    using namespace t5::simd;
    [[maybe_unused]] constexpr std::uint32_t sse41 = 1u << 19, osxsave = 1u << 27, avx = 1u << 28, avx2 = 1u << 5, all512 = (1u << 16) | (1u << 17) | (1u << 30) | (1u << 31);
    const auto make = [](RawCpuid r) {
        CpuFeatures f;
        decode(r, f);
        return f;
    };
    check(select(make({1, 0, 0, 0})).isa == Isa::Scalar, "cpu: no SSE4.1 -> scalar");
#if defined(T5_X86)
    check(select(make({7, sse41, 0, 0})).isa == Isa::Sse41, "cpu: SSE4.1 only -> sse41");
    check(select(make({7, sse41 | osxsave | avx, avx2, 7})).isa == Isa::Avx2, "cpu: AVX2 with OS support -> avx2");
    check(select(make({7, sse41 | osxsave | avx, avx2, 3})).isa == Isa::Sse41, "cpu: AVX2 without the OS saving YMM -> sse41");
    check(select(make({7, sse41 | avx, avx2, 7})).isa == Isa::Sse41, "cpu: AVX2 without OSXSAVE -> sse41");
    check(select(make({6, sse41 | osxsave | avx, avx2, 7})).isa == Isa::Sse41, "cpu: leaf 7 above the maximum is ignored");
    const CpuFeatures z = make({7, sse41 | osxsave | avx, avx2 | all512, 0xE7});
    check(z.usable(Isa::Avx512) && select(z).isa == Isa::Avx2 && !table_for(Isa::Avx512, z), "cpu: AVX-512 is detected and never selected");
    check(!make({7, sse41 | osxsave | avx, avx2 | all512, 7}).usable(Isa::Avx512), "cpu: AVX-512 without the OS saving ZMM is not usable");
#endif
}

void disc() {
    using namespace t5::disc;
    const std::string abc = "abc";
    check(sha256({reinterpret_cast<const std::uint8_t *>(abc.data()), 3}) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "disc: SHA-256 of abc");
    check(sha256({}) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "disc: SHA-256 of nothing");
    check(sha256(Bytes(1'000'000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0", "disc: SHA-256 of a million a");
    const auto decode = [](Bytes in, std::size_t limit = 4096) {
        std::size_t used = 0;
        Bytes out = lzss_decode(in, limit, used);
        if (used != in.size()) throw std::runtime_error("trailing bytes");
        return out;
    };
    check(decode({0x0F, 'a', 'b', 'c', 0}) == Bytes({'a', 'b', 'c'}), "lzss: literals");
    check(decode({0x05, 'a', 0x28, 0x01, 0}) == Bytes(6, 'a'), "lzss: overlapping copy");
    check(decode({0x05, 'a', 0x00, 0x01, 0}) == Bytes(33, 'a'), "lzss: length 0 means 32");
    check(throws([&] { decode({0x02, 0x08, 0x05, 0}); }), "lzss: a reference before the start is refused");
    check(throws([&] { decode({0x0F, 'a'}); }), "lzss: a truncated stream is refused");
    check(throws([&] { decode({0x05, 'a', 0x00, 0x01, 0}, 10); }), "lzss: an output over the limit is refused");
    const auto index = [](std::vector<std::uint32_t> words, std::uint64_t size) {
        Bytes b;
        for (const std::uint32_t w : words)
            for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(w >> (8 * i)));
        return read_archive_index(b, size);
    };
    check(index({2, 2048, 10, 4096, 20}, 4116).size() == 2, "archive: valid index");
    check(throws([&] { index({2, 2048, 10, 4096, 21}, 4116); }), "archive: an entry past the end is refused");
    check(throws([&] { index({2, 2048, 4000, 4096, 20}, 9999); }), "archive: overlapping entries are refused");
    check(throws([&] { index({3, 2048, 10}, 9999); }), "archive: a truncated index is refused");
}

}

int main() {
    clocks();
    registry();
    cpu();
    disc();
    std::printf("%d failures\n", failures);
    return failures ? 1 : 0;
}
