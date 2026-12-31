// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronRegion: everything that is of one edition of the game and not of the other. Chosen when the program is compiled
// (T5_EDITION_US, from -DT5_EDITION=us), never while it runs: one program for each edition, no question in any loop.
//   PAL     SCES-53202 v1.00, 50 and 60 Hz. The reference.
//   NTSC-U  SLUS-21059 v1.00, 60 Hz. Its main program keeps small variables behind $gp, so its code is laid out
//           differently: every address here was found with tools/region_map.py and seen in the game's memory.
#pragma once

#include <cstdint>

#ifdef T5_EDITION_US
#define T5_EDITION_NAME "Tekken 5 NTSC-U"
#define T5_EDITION_ID "SLUS-21059"
#define T5_EDITION_DISC_DE "Tekken-5-NTSC-U-Disc"
#else
#define T5_EDITION_NAME "Tekken 5 PAL"
#define T5_EDITION_ID "SCES-53202"
#define T5_EDITION_DISC_DE "Tekken-5-PAL-Disc"
#endif

namespace t5::region {

// The program on the disc, what this project translates.
struct Disc {
    const char *name, *id;             // for people
    const char *boot;                  // the boot file's name
    const char *iso_sha, *boot_sha, *main_sha, *second_sha;
    std::uint32_t main_address, second_address;    // where modules 5 and 6 go
    std::uint32_t main_code_end, second_code_end;  // the last "jr ra" and its delay slot, padding included
    std::uint32_t unpacker_from, unpacker_to;      // TK5DATA4.BIN's routine: enciphered, and where it runs
};
inline constexpr Disc kPalDisc = {
    "Tekken 5 PAL", "SCES-53202", "SCES_532.02",
    "aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce",
    "bcbd96495f5cfe677ca9b17b75b959912755d54a03c3aed9ecb5d0290c4fc236",
    "6bbf1ddd3c38b3f27493bb16862c1fbbc57edda84986247ffd57216966d8b0d2",
    "534afab7e1930017d0708a76020ad47b355c67b9281bd39c781a927c17427291",
    0x1F9F80, 0x4A8200, 0x38A890, 0x536CB0, 0x01E1D2C0, 0x01E93480};
inline constexpr Disc kUsDisc = {
    "Tekken 5 NTSC-U", "SLUS-21059", "SLUS_210.59",
    "a4bf7db314137b8238578a544fe960221da3040f3f4fd4f493de4bb7ef24d7fc",
    "3ac56eda66cbd0b3fff22ccac961449a4f2690842c6c0b9839ab450c206fc7df",
    "fae1888fd9519670739b503da3c74025d61201667216e0a7075d525cd7147726",
    "56572146b01505830ba2a07bdb2f590a124105b9fd3d67c8f2385d42c72caeab",
    0x1F0180, 0x488000, 0x376760, 0x515A40, 0x01E1C740, 0x01E73800};

// A program Tekken 5 changes itself for: its entry and the hash of the 32 KiB there (host/modes.cpp).
struct Mode {
    std::uint32_t entry;
    std::uint64_t code;
    const char *name;
};

#ifdef T5_EDITION_US
inline constexpr bool kPal = false;
inline constexpr const Disc &kDisc = kUsDisc;
inline constexpr Mode kModes[] = {
    {0x00100134u, 0x5384249E634DE3F6ull, "T1.BIN"},
    {0x00100134u, 0x64CBCFC9507AB42Cull, "T2.BIN"},
    {0x0016F61Cu, 0x9CBDE7140DA58D12ull, "T3.BIN"},
    {0x0010069Cu, 0xD053AA8D490FEF5Aull, "DW.BIN"},
};
inline constexpr Mode kStarBlade = {0x0010001Cu, 0x1BA1757DB90EA2CFull, "StarBlade"};
inline constexpr std::uint32_t kLoadingState = 0x72D688;  // read by its loop at 0x4881A4
// The aspect ratio: pointer to the option, the option, and the two ratios made from it.
inline constexpr std::uint32_t kAspectPointer = 0x3EF4DC, kAspectOption = 0x3E453B, kAspectFirst = 0x15D11C, kAspectSecond = 0x15D330;
// Only the PAL edition changes between 50 and 60 Hz.
inline constexpr std::uint32_t kScreen = 0, kSystem = 0;
#else
inline constexpr bool kPal = true;
inline constexpr const Disc &kDisc = kPalDisc;
inline constexpr Mode kModes[] = {
    {0x00100134u, 0xDAEFFBE9D4DF6D5Dull, "T1.BIN"},
    {0x00100134u, 0x5D8513763B6A06BDull, "T2.BIN"},
    {0x0016F61Cu, 0x20971CE4AE068BD2ull, "T3.BIN"},
    {0x00100904u, 0xA2392B3D256C650Aull, "DW.BIN"},
};
inline constexpr Mode kStarBlade = {0x0010001Cu, 0xFB8C0DAC0E0B28D9ull, "StarBlade"};
inline constexpr std::uint32_t kLoadingState = 0x756C8C;  // read by its loop at 0x4A83F4
inline constexpr std::uint32_t kAspectPointer = 0x403A7C, kAspectOption = 0x3F8ADB, kAspectFirst = 0x15B7F4, kAspectSecond = 0x15BA10;
// The screen object as 0x2F05A8 (change mode) and 0x2F0768 (apply it, from the main loop) use it.
inline constexpr std::uint32_t kScreen = 0x3F7E2C;  // its address, then the number it must carry
inline constexpr std::uint32_t kSystem = 0x403B78;  // address of the menu's value: 0 is 50 Hz, 1 is 60 Hz, 2 is progressive
#endif

}
