// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronCheats for Tekken 5, PAL and NTSC-U: the cheats the menu offers, and the runtime that applies them at the
// game's own points (probes the translator puts in the code: data/ironcheats/*.probes). Every point checks
// the original instructions around it first; any difference (another edition, other code) and that point does
// nothing. With the general switch off, every point only returns.
#pragma once

#include "ironcheats/core/cheats.hpp"
#include "ironcheats/core/saveguard.hpp"
#include "ironcheats/t5/t5_rules.hpp"
#include "region/edition.hpp"

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace ps2 { struct Cpu; }

namespace ironcheats::t5 {

// Cheat ids, in menu order.
inline constexpr const char *kP1Damage = "p1.damage", *kP2Damage = "p2.damage";
inline constexpr const char *kP1Infinite = "p1.infinite_health", *kP2Infinite = "p2.infinite_health";
inline constexpr const char *kP1OneHit = "p1.one_hit_ko", *kP2OneHit = "p2.one_hit_ko";
inline constexpr const char *kInfiniteTime = "infinite_time";

std::vector<CheatInfo> cheats();
inline constexpr std::int64_t kMultiplierPresets[] = {250, 500, 1000, 1500, 2000, 3000, 5000, 10000};

// The progress block (the game's save data, a copy of the memory card file BESCES-53202 or BASLUS-21059): fight money and the count
// that opens the hidden fighters, one per completion, all at 9.
inline constexpr std::uint32_t kProgressBlock = ::t5::region::kPal ? 0x003F8AD0u : 0x003E4530u, kProgressSize = 0x5780u;
inline constexpr std::uint32_t kMoneyAt = kProgressBlock + 0x108u, kUnlockCountAt = kProgressBlock + 0x24u;
inline constexpr std::uint32_t kAllFighters = 9u;
inline constexpr std::uint32_t kMaxMoney = 99'999'999u;  // the screen's eight digits

struct Progress {
    std::uint32_t money = 0, unlock_count = 0;
};

class Runtime {
public:
    static Runtime &get();
    Values &values() { return values_; }
    // Installs the probe handler (once). Without probes in the translated code nothing ever calls it.
    void install();
    Combat combat() const;  // the values as the rules want them; all off when the switch is off
    // Counters for the menu, the tests and SaveGuard.
    std::uint64_t effects() const { return effects_.load(std::memory_order_relaxed); }  // times a cheat changed the game
    std::uint64_t refused() const { return refused_.load(std::memory_order_relaxed); }  // points whose code was not the expected one
    std::uint64_t calls() const { return calls_.load(std::memory_order_relaxed); }

    // Progress, in guest memory (call while the emulation waits: the menu, or between frames). A temporary change
    // marks the session as using cheats (SaveGuard then holds the card); a permanent one is the player's own choice,
    // made after a copy of the card, and is meant to be saved by the game.
    bool read_progress(Progress &p) const;
    bool write_progress(const Progress &p, bool permanent);
    // Something a cheat did, or a temporary change, has reached the game this session: its saves are not the player's.
    bool used() const { return effects() > 0 || temporary_.load(std::memory_order_relaxed) > 0; }

    bool on_probe(ps2::Cpu &c, std::uint32_t pc);  // public for the watch tool to chain to

    // The card writer's rule, the same in the game and in t5run: once something of IronCheats has acted (or while a
    // cheat is on), SaveGuard holds the card for the session. true: this image may go to disk.
    bool may_store(SaveGuard &guard) const {
        if (used() || values_.any_active()) guard.hold("trucos");
        return guard.may_store();
    }

    // Tests: told of every change to a damage (victim, s4 + s5 before, a2 after) and every skipped one (after = -1).
    using Trace = void (*)(int victim, std::int32_t before, std::int32_t after);
    void set_trace(Trace t) { trace_ = t; }

private:
    Runtime();
    Values values_;
    std::atomic<std::uint64_t> effects_{0}, refused_{0}, calls_{0}, temporary_{0};
    std::atomic<bool> installed_{false};
    Trace trace_ = nullptr;
};

}  // namespace ironcheats::t5
