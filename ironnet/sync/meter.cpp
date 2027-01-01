// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/sync/meter.hpp"

#include "ironnet/sync/plan.hpp"

#include <algorithm>

namespace ironnet {

double Meter::Last::of(double p) const {
    if (v.empty()) return 0;
    std::vector<double> s = v;
    const auto k = static_cast<std::ptrdiff_t>(p * static_cast<double>(s.size() - 1) + 0.5);
    std::nth_element(s.begin(), s.begin() + k, s.end());
    return s[static_cast<std::size_t>(k)];
}

void Meter::frame(double ms) { const std::lock_guard l(m_); frame_.add(ms); }
void Meter::asked(bool too_soon) { const std::lock_guard l(m_); ++asked_, soon_ += too_soon; }
void Meter::repeated(double ms) { const std::lock_guard l(m_); repeated_.add(ms); }
void Meter::back(double ms) { const std::lock_guard l(m_); back_.add(ms); }

void Meter::picture(double after, int repeated, double since_last, bool fair, bool fight) {
    const std::lock_guard l(m_);
    const bool clean = fair && !repeated;
    if (clean) {
        usual_.add(after);
        if (fight && clean_) ++pictures_, late_ += since_last > kFrameMs * 1.5;
    } else if (fair && usual_.v.size() >= 30) later_.add(std::max(0.0, after - usual_.of(.5)) / repeated);
    clean_ = clean;
}

Capability Meter::get() const {
    const std::lock_guard l(m_);
    if (frame_.v.size() < kFrames || asked_ < kFrames || pictures_ < kFrames || repeated_.v.size() < kAgain || back_.v.size() < kAgain || later_.v.size() < kAgain) return {};
    const auto us = [](double ms) { return static_cast<std::uint16_t>(std::clamp(ms * 1000, 1.0, 60000.0)); };
    const auto share = [](std::uint64_t n, std::uint64_t of) { return static_cast<std::uint16_t>((n * 1000 + of - 1) / of); };
    // What was repeated may have been in the selection, which is lighter than a fight: never less than a usual frame of one.
    const double usual = frame_.of(.5), back = back_.of(.95);
    Capability c;
    c.frame_us = us(frame_.of(.95));
    c.resim_us = us(std::max(usual, repeated_.of(.5)));
    c.restore_us = us(back);
    c.picture_us = us(std::max(later_.of(.95), back + usual) + card_);
    c.late_pm = share(late_, pictures_), c.looked_pm = share(soon_, asked_);
    return c;
}

}
