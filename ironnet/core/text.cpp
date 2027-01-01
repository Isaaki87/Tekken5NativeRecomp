// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "ironnet/core/text.hpp"

#include <cstdint>

namespace ironnet {
namespace {
bool shown(std::uint32_t c) {
    if (c < 0x20 || (c >= 0x7F && c < 0xA0) || c == 0xAD || c == 0x61C || c == 0x180E) return false;
    if ((c >= 0x200B && c <= 0x200F) || (c >= 0x2028 && c <= 0x202E) || (c >= 0x2060 && c <= 0x206F)) return false;  // unseen, or they turn the line around
    if (c >= 0x300 && c < 0x370) return false;  // marks that pile up over the letter before
    return !(c >= 0xD800 && c < 0xF900) && !(c >= 0xFE00 && c < 0xFE10) && c != 0xFEFF && !(c >= 0xFFF0 && c < 0x10000) && c < 0xE0000;
}
}

std::string clean_name(const std::string &s) {
    std::string out;
    int letters = 0;
    for (std::size_t i = 0; i < s.size() && letters < 20;) {
        const auto b = static_cast<std::uint8_t>(s[i]);
        const int n = b < 0x80 ? 1 : b >= 0xC2 && b < 0xE0 ? 2 : b >= 0xE0 && b < 0xF0 ? 3 : b >= 0xF0 && b < 0xF5 ? 4 : 0;
        std::uint32_t c = n == 1 ? b : n ? b & (0x7Fu >> n) : 0;
        bool good = n && i + static_cast<std::size_t>(n) <= s.size();
        for (int k = 1; good && k < n; ++k) {
            const auto x = static_cast<std::uint8_t>(s[i + static_cast<std::size_t>(k)]);
            good = (x & 0xC0) == 0x80;
            c = c << 6 | (x & 0x3F);
        }
        good = good && !(n == 3 && c < 0x800) && !(n == 4 && c < 0x10000);
        if (!good) { ++i; continue; }
        if (shown(c) && !(c == ' ' && (out.empty() || out.back() == ' ')) && out.size() + static_cast<std::size_t>(n) <= kMostName) out.append(s, i, static_cast<std::size_t>(n)), ++letters;
        i += static_cast<std::size_t>(n);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

std::string clean_version(const std::string &s) {
    std::string out;
    for (const char c : s) if (out.size() < kMostVersion && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_')) out += c;
    return out;
}

}
