// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "cheats_cli.hpp"

#include "ironcheats/t5/t5_cheats.hpp"
#include "play/card_store.hpp"

#include "ps2/memory.hpp"
#include "ps2/system.hpp"

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace t5::cheats_cli {
namespace {

namespace fs = std::filesystem;
using ironcheats::t5::Runtime;

bool g_on = false;
std::FILE *g_log = nullptr, *g_trace = nullptr;
std::uint64_t g_progress_at = 0;
ironcheats::t5::Progress g_progress;
bool g_permanent = false, g_progress_done = true;
std::vector<std::pair<std::uint64_t, std::string>> g_at;  // values read again from a file at a frame: the menu, in a test
std::size_t g_next_at = 0;
ironcheats::SaveGuard g_guard;
bool g_card = false;

std::uint32_t word(std::uint32_t a) {
    std::uint32_t w = 0;
    std::memcpy(&w, ps2::g_ram + a, 4);
    return w;
}

void trace(int victim, std::int32_t before, std::int32_t after) {
    if (g_trace && before > 0) std::fprintf(g_trace, "%" PRIu64 " %d %d %d\n", ps2::frame_count(), victim, before, after);
}

void load_values(const char *file) {
    Runtime &r = Runtime::get();
    r.values().reset();
    r.values().set_enabled(false);
    const ironcheats::LoadReport report = ironcheats::load(file, r.values());
    for (const std::string &p : report.problems) std::fprintf(stderr, "[cheats] %s\n", p.c_str());
    if (!report.existed) std::fprintf(stderr, "[cheats] %s not found: everything stays off\n", file);
    std::string active;
    for (const int i : r.values().active()) active += std::string(" ") + r.values().cheats()[static_cast<std::size_t>(i)].id;
    std::fprintf(stderr, "[cheats] frame %" PRIu64 ": %s, switch %s, active:%s\n", ps2::frame_count(), file, r.values().enabled() ? "on" : "off", active.empty() ? " none" : active.c_str());
}

bool whole(const fs::path &p) { return t5::play::check_card(p) == t5::play::CardFile::good; }

}  // namespace

void install_from_env() {
    if (const char *file = std::getenv("T5_CHEATS"); file && *file) {
        load_values(file);
        Runtime::get().install();
        g_on = true;
    }
    if (const char *list = std::getenv("T5_CHEATS_AT"); list && *list) {
        for (std::string rest = list; !rest.empty();) {
            const auto comma = rest.find(',');
            const std::string one = rest.substr(0, comma);
            rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
            const auto colon = one.find(':');
            if (colon == std::string::npos) continue;
            g_at.emplace_back(std::strtoull(one.c_str(), nullptr, 10), one.substr(colon + 1));
        }
        Runtime::get().install();
        g_on = true;
    }
    if (const char *file = std::getenv("T5_CHEATS_LOG"); file && *file) g_log = std::fopen(file, "w");
    if (const char *file = std::getenv("T5_CHEATS_TRACE"); file && *file) {
        g_trace = std::fopen(file, "w");
        Runtime::get().set_trace(trace);
    }
    if (const char *p = std::getenv("T5_CHEATS_PROGRESS"); p && *p) {
        unsigned long long at = 0;
        unsigned money = 0, count = 0;
        char kind[16] = "";
        if (std::sscanf(p, "%llu:%u:%u:%15s", &at, &money, &count, kind) >= 3) {
            g_progress_at = at, g_progress = {money, count}, g_permanent = std::strcmp(kind, "permanent") == 0, g_progress_done = false;
            Runtime::get().install();
            g_on = true;
        } else std::fprintf(stderr, "[cheats] T5_CHEATS_PROGRESS not understood: %s\n", p);
    }
    // The game's card writer with SaveGuard in front, as tekken5 has it: T5_CHEATS_CARD=1 with --memcard <file>.
    if (const char *card = std::getenv("T5_CHEATS_CARD"); card && *card && !ps2::g_options.memcard_path.empty()) {
        const fs::path file = ps2::g_options.memcard_path, folder = fs::absolute(file).parent_path() / "ironcheats";
        std::string note;
        if (!ironcheats::SaveGuard::apply_pending(file, folder, whole, note) || !note.empty()) std::fprintf(stderr, "[cheats] %s\n", note.c_str());
        g_guard.open(file, folder, whole);
        ps2::g_options.store_memcard = [file](const std::uint8_t *data, std::size_t size) {
            if (!Runtime::get().may_store(g_guard)) {
                std::fprintf(stderr, "[cheats] frame %" PRIu64 ": card save held (%s)\n", ps2::frame_count(), g_guard.why().c_str());
                return true;
            }
            std::string error;
            const bool ok = t5::play::store_card(file, data, size, error);
            std::fprintf(stderr, "[cheats] frame %" PRIu64 ": card saved%s%s\n", ps2::frame_count(), ok ? "" : ": ", error.c_str());
            return ok;
        };
        Runtime::get().install();
        g_card = true;
        g_on = true;
        if (const char *restore = std::getenv("T5_CHEATS_RESTORE"); restore && *restore) {  // asked now, done at the next start
            std::string error;
            std::fprintf(stderr, "[cheats] restore of %s requested: %s\n", restore, g_guard.request_restore(restore, error) ? "yes" : error.c_str());
        }
    }
}

// Health of P1 and of P2, and the round time.
constexpr std::uint32_t kLogged[] = {region::kPal ? 0x003BD2CCu : 0x003A916Cu, region::kPal ? 0x003BDB9Cu : 0x003A9A3Cu, region::kPal ? 0x003BCA14u : 0x00151F98u};

void vblank() {
    if (!g_on && !g_log) return;
    const std::uint64_t frame = ps2::frame_count();
    while (g_next_at < g_at.size() && frame >= g_at[g_next_at].first) load_values(g_at[g_next_at++].second.c_str());
    if (!g_progress_done && frame >= g_progress_at) {
        g_progress_done = true;
        Runtime &r = Runtime::get();
        ironcheats::t5::Progress before;
        r.read_progress(before);
        bool ok = true;
        std::string copy;
        if (g_permanent) {  // as the menu does it: refused once cheats were used, and only after a copy of the card
            std::string error;
            ok = g_card && !g_guard.holding() && !r.used() && !r.values().any_active() && g_guard.backup(copy, error);
            if (!ok) std::fprintf(stderr, "[cheats] permanent change refused: %s\n", error.empty() ? "cheats used this session, or no card" : error.c_str());
        }
        ok = ok && r.write_progress(g_progress, g_permanent);
        if (ok && !g_permanent && g_card) g_guard.hold("cambio temporal");
        std::fprintf(stderr, "[cheats] frame %" PRIu64 ": progress %u G, count %u -> %u G, count %u (%s)%s%s\n", frame, before.money, before.unlock_count, g_progress.money, g_progress.unlock_count,
                     g_permanent ? "permanent" : "temporary", ok ? "" : " REFUSED", copy.empty() ? "" : (", copy " + copy).c_str());
    }
    if (g_log)  // health of P1 and P2 (16.16), P1's maximum, round time, money, unlock count
        std::fprintf(g_log, "%" PRIu64 " %08X %08X %08X %08X %u %u\n", frame, word(kLogged[0]), word(kLogged[1]), word(kLogged[0] + 4), word(kLogged[2]), word(ironcheats::t5::kMoneyAt),
                     word(ironcheats::t5::kUnlockCountAt));
}

void report() {
    if (g_log) std::fclose(g_log), g_log = nullptr;
    if (g_trace) std::fclose(g_trace), g_trace = nullptr;
    if (!g_on) return;
    const auto &r = Runtime::get();
    std::fprintf(stderr, "[cheats] probe calls %" PRIu64 ", effects %" PRIu64 ", refused %" PRIu64 ", card saves held %" PRIu64 "\n", r.calls(), r.effects(), r.refused(), g_guard.held());
    if (!r.calls()) std::fputs("[cheats] no probe was reached: the translated code has no IronCheats points (data/ironcheats/*.probes)\n", stderr);
}

}  // namespace t5::cheats_cli
