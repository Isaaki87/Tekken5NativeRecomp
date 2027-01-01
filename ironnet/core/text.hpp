// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#pragma once

#include <cstddef>
#include <string>

namespace ironnet {

inline constexpr std::size_t kMostName = 60, kMostVersion = 24;  // bytes
// What a stranger wrote, fit for the screen: whole UTF-8 without control, direction or private characters, at most 20 of them.
std::string clean_name(const std::string &s);
std::string clean_version(const std::string &s);

}
