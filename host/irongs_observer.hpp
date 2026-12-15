// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 4 Native Recomp contributors
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Adapted from Tekken 4 Native Recomp native/irongs_observer.{hpp,cpp}: reduced to what an offscreen run needs.
// IronGS as the GS backend of the runtime, through its public API only. Knows nothing of a window system.
#pragma once

#include "coregs/coregs.h"
#include "ps2/gs_observer.hpp"

#include <cstdint>
#include <string>

namespace t5 {

struct IronGsTotals {
    std::uint64_t gif_calls = 0, gif_bytes = 0, privileged = 0, vblanks = 0, downloads = 0, crt_unknown = 0, dumps = 0;
    double host_us = 0;  // wall time inside IronGS on the calling thread
};

class IronGsObserver final : public ps2::gs::Observer {
public:
    explicit IronGsObserver(coregs::Renderer &renderer) : r_(renderer) {}
    void gif(int path, const std::uint8_t *data, std::size_t bytes) override;
    void privileged(std::uint32_t address, std::uint64_t value) override;
    void set_crt(std::uint32_t interlace, std::uint32_t mode, std::uint32_t field) override;
    void vblank(bool odd_field) override;
    bool read_image(std::uint8_t *data, std::uint32_t qwords) override;
    // Every `every` frames, the composed picture to dir/frame_NNNNN.ppm (same names as the software GS).
    void set_dumps(const std::string &dir, std::uint32_t every) { dir_ = dir, every_ = every; }
    const IronGsTotals &totals() const { return t_; }

private:
    void dump(std::uint64_t frame, coregs::PresentPhase phase);
    coregs::Renderer &r_;
    std::uint64_t smode2_ = 0;
    std::string dir_;
    std::uint32_t every_ = 0;
    IronGsTotals t_;
};

}
