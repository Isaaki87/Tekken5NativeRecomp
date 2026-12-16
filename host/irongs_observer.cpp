// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 4 Native Recomp contributors
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "irongs_observer.hpp"

#include "threads.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace t5 {

void set_renderer_switches() {
    static constexpr const char *kSwitches[][2] = {
        // Merging small texture uploads over a drawn target bit by bit was made for another game's few small ones.
        // Tekken 5 streams about thirty per frame over its 256x256 target at block 11552: the older path, which stores
        // the target once, gives the same pixels for a third of the time.
        {"COREGS_CORE2_PATCH_BITS", "0"},
        // A fill of a whole target turned into a clear of its image leaves every texture black from then on, once the
        // sun of the city stage has drawn its 128x128 target over the texture memory. The fill as a draw is right.
        {"COREGS_CORE2_CLEAR_WHOLE", "0"},
    };
    for (const auto &[name, value] : kSwitches) {
        if (std::getenv(name)) continue;
#ifdef _WIN32
        _putenv_s(name, value);
#else
        setenv(name, value, 1);
#endif
    }
}

namespace {

constexpr std::uint32_t kSmode1 = 0x12000010u, kSmode2 = 0x12000020u, kSyncv = 0x12000060u;

struct Timed {
    explicit Timed(double &total) : total_(total) {}
    ~Timed() { total_ += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start_).count(); }
    double &total_;
    std::chrono::steady_clock::time_point start_ = std::chrono::steady_clock::now();
};

}

void IronGsObserver::gif(int path, const std::uint8_t *data, std::size_t bytes) {
    const Timed timed(t_.host_us);
    r_.gif_transfer(path, data, bytes);
    ++t_.gif_calls;
    t_.gif_bytes += bytes;
}

void IronGsObserver::privileged(std::uint32_t address, std::uint64_t value) {
    const Timed timed(t_.host_us);
    if ((address & ~7u) == kSmode2) smode2_ = value;
    r_.write_privileged(address & ~7u, value);
    ++t_.privileged;
}

// The BIOS programs the video clock from SetGsCrt and the game never writes SMODE1 nor SYNCV: these are the BIOS's values
// (of SYNCV IronGS reads bit 0 only: set when the signal is interlaced; without it fields are never deinterlaced).
void IronGsObserver::set_crt(std::uint32_t interlace, std::uint32_t mode, std::uint32_t field) {
    std::uint64_t smode1 = 0, syncv = 0;
    const bool laced = interlace & 1u;
    switch (mode) {
    case 0x02: smode1 = 0x740834504ull, syncv = laced ? 0x00C7800601A01801ull : 0x00C7800601A01802ull; break;   // NTSC
    case 0x03: smode1 = 0x740836504ull, syncv = laced ? 0x00A9000502101401ull : 0x00A9000502101404ull; break;   // PAL
    case 0x50: smode1 = 0x1742890504ull, syncv = 0x00C78C0001E00006ull; break;  // 720x480p
    default:
        ++t_.crt_unknown;
        std::fprintf(stderr, "[irongs] SetGsCrt mode 0x%X is not known here; display left unchanged\n", mode);
        return;
    }
    smode2_ = mode == 0x50 ? 0 : (interlace & 1u) | ((field & 1u) << 1);
    r_.write_privileged(kSmode1, smode1);
    r_.write_privileged(kSmode2, smode2_);
    r_.write_privileged(kSyncv, syncv);
}

void IronGsObserver::vblank(bool odd_field) {
    const Timed timed(t_.host_us);
    r_.flush();
    // `odd_field` is the field that starts now. The game copies its picture into the shown buffer first thing after a
    // VBlank, so what is composed here is what the field that just ended was showing.
    const bool shown_odd = !odd_field;
    r_.set_display_field(shown_odd);
    r_.next_frame();
    ++t_.vblanks;
    const std::uint64_t frame = ps2::gs::observed_frame();
    Runner::drawn(frame);
    const auto phase = !(smode2_ & 1u) ? coregs::PresentPhase::progressive
                       : shown_odd     ? coregs::PresentPhase::field_odd
                                       : coregs::PresentPhase::field_even;
    if (!dir_.empty() && every_ && frame % every_ == 0) dump(frame, phase);
    if (after_) after_(frame, phase);
}

void IronGsObserver::dump(std::uint64_t frame, coregs::PresentPhase phase) {
    coregs::ScanoutRequest req;
    req.phase = phase;
    if (!r_.scanout(req) || !req.width || !req.height) return;
    char name[32];
    std::snprintf(name, sizeof name, "/frame_%05llu.ppm", static_cast<unsigned long long>(frame));
    std::FILE *f = std::fopen((dir_ + name).c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%u %u\n255\n", req.width, req.height);
    std::vector<std::uint8_t> rgb;
    rgb.reserve(static_cast<std::size_t>(req.width) * req.height * 3);
    for (const std::uint32_t p : req.pixels)
        for (int shift : {0, 8, 16}) rgb.push_back(static_cast<std::uint8_t>(p >> shift));
    std::fwrite(rgb.data(), 1, rgb.size(), f);
    std::fclose(f);
    ++t_.dumps;
}

bool IronGsObserver::read_image(std::uint8_t *data, std::uint32_t qwords) {
    const Timed timed(t_.host_us);
    r_.read_transfer_fifo(data, static_cast<std::size_t>(qwords) * 16);
    ++t_.downloads;
    return true;
}

}
