// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The player's own disc image: which edition it is, and the boot program taken out of it.
#pragma once

#include <filesystem>
#include <string>

namespace t5::play {

struct DiscCheck {
    bool ok = false;
    std::string message;  // for the player
};
// The edition of this build only (src/region/edition.hpp): the executable and the two code modules are compared by SHA-256 with the ones this
// program was translated from, and the data files must be there. Reads a few megabytes, never writes.
DiscCheck check_disc(const std::filesystem::path &iso);
// The whole image against the known dump: it takes a while.
DiscCheck check_whole_disc(const std::filesystem::path &iso);
// The boot executable, from the disc into cache_dir (again only if it is missing or not the expected one).
bool extract_boot(const std::filesystem::path &iso, const std::filesystem::path &cache_dir, std::filesystem::path &file, std::string &error);

}
