// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronCheats without the game: the rules of Tekken 5's cheats, values and their file, SaveGuard's copies and restore.
#include "ironcheats/core/cheats.hpp"
#include "ironcheats/core/saveguard.hpp"
#include "ironcheats/t5/t5_rules.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

namespace {

int g_failed = 0, g_checks = 0;
#define CHECK(x) (++g_checks, (x) ? void() : (++g_failed, void(std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x))))

using namespace ironcheats;
namespace fs = std::filesystem;

std::vector<CheatInfo> sample() {
    const std::vector<std::int64_t> presets{250, 500, 1000, 1500, 2000, 3000, 5000, 10000};
    return {
        {"p1.damage", "", "", Kind::multiplier, Scope::player1, 100, 10000, 1000, presets, true},
        {"p2.damage", "", "", Kind::multiplier, Scope::player2, 100, 10000, 1000, presets, true},
        {"p1.infinite_health", "", "", Kind::toggle, Scope::player1, 0, 1, 0, {}, true},
        {"money", "", "", Kind::amount, Scope::game, 0, 99999999, 0, {}, false},
    };
}

void rules() {
    using namespace ironcheats::t5;
    Combat off;
    // Off: nothing changes, whatever the damage.
    for (int victim = 0; victim < 2; ++victim)
        for (std::int32_t s4 : {0, 5, 40})
            for (std::int32_t s5 : {0, 1, 12, 300}) {
                const Damage d = decide_damage(off, victim, s4, s5, 0x910000);
                CHECK(!d.changed && d.s4 == s4 && d.s5 == s5 && d.a2 == s4 + s5);
            }
    CHECK(!skip_damage(off, 0) && !skip_damage(off, 1) && !freeze_timer(off));
    // Multipliers: what P1 deals is P2's damage taken, and the other way round.
    Combat c;
    c.multiplier[0] = 2000;
    Damage d = decide_damage(c, 1, 0, 12, 0x910000);
    CHECK(d.changed && d.s5 == 24 && d.a2 == 24);
    d = decide_damage(c, 0, 0, 12, 0x910000);  // P1 being hit: P2's multiplier, x1
    CHECK(!d.changed && d.a2 == 12);
    c.multiplier[1] = 250;
    d = decide_damage(c, 0, 4, 10, 0x910000);
    CHECK(d.s4 == 1 && d.s5 == 3 && d.a2 == 4);  // 4 x 0.25 = 1; 10 x 0.25 = 2.5, rounded to 3
    d = decide_damage(c, 0, 0, 1, 0x910000);
    CHECK(d.a2 == 1);  // a hit that counts still counts
    CHECK(scale_part(0, 10000) == 0 && scale_part(-3, 10000) == -3);  // nothing taken, recovery: never touched
    CHECK(scale_part(5000, 10000) == 0x3FFF);  // inside the game's fields
    CHECK(scale_part(12, 1500) == 18 && scale_part(7, 3000) == 21 && scale_part(9, 5000) == 45 && scale_part(3, 10000) == 30 && scale_part(10, 500) == 5);
    // One-hit KO: the whole health, at least what the hit already did.
    Combat k;
    k.one_hit_ko[0] = true;
    d = decide_damage(k, 1, 0, 12, 0x910000);
    CHECK(d.changed && d.a2 == 145 && d.s5 == 145);
    d = decide_damage(k, 1, 0, 1, 0x00018000);  // 1.5 left: 2
    CHECK(d.a2 == 2 && d.s4 == 0 && d.s5 == 2);
    d = decide_damage(k, 1, 3, 1, 0x00018000);  // the hit already does more: kept as it is
    CHECK(d.a2 == 4 && d.s4 == 3 && d.s5 == 1);
    d = decide_damage(k, 1, 0, 0, 0x910000);  // no damage this frame: no KO from nothing
    CHECK(!d.changed);
    d = decide_damage(k, 0, 0, 12, 0x910000);  // P2 has no one-hit KO
    CHECK(!d.changed);
    k.multiplier[0] = 250;  // the KO wins over the multiplier
    d = decide_damage(k, 1, 0, 12, 0x910000);
    CHECK(d.a2 == 145);
    // Infinite health wins over everything: the damage point is never reached (the game's own no-damage path).
    Combat h;
    h.infinite_health[1] = true;
    h.one_hit_ko[0] = true;
    CHECK(skip_damage(h, 1) && !skip_damage(h, 0));
    CHECK(decide_damage(h, 7, 0, 12, 0x910000).changed == false);  // an unknown fighter: nothing
}

void values() {
    Values v(sample());
    CHECK(!v.enabled() && !v.any_active() && v.active().empty());
    CHECK(v.set(0, 1500) && v.get(0) == 1500 && v.active().size() == 1);
    CHECK(!v.any_active());  // the general switch is still off
    v.set_enabled(true);
    CHECK(v.any_active());
    CHECK(!v.set(0, 99) && !v.set(0, 10001) && v.get(0) == 1500);
    CHECK(!v.set(2, 2) && !v.set(9, 0) && !v.set(-1, 0));
    v.reset();
    CHECK(v.active().empty() && v.enabled());
    // Text: written and read back the same; bad lines keep the standard value and are reported.
    v.set(0, 2500), v.set(2, 1), v.set(3, 123456);
    Values w(sample());
    LoadReport r = parse(serialize(v), w);
    CHECK(r.problems.empty() && w.enabled() && w.get(0) == 2500 && w.get(1) == 1000 && w.get(2) == 1 && w.get(3) == 123456);
    Values x(sample());
    r = parse("enabled = 2\np1.damage = 0.05\np2.damage = 1.2345\np1.infinite_health = yes\nmoney = -1\nnothing = 1\np2.damage\n p1.damage = 3 # comment\n", x);
    CHECK(r.problems.size() == 7 && !x.enabled() && x.get(0) == 3000 && x.get(1) == 1000 && x.get(2) == 0 && x.get(3) == 0);
    std::int64_t out = 0;
    CHECK(parse_value(sample()[0], "0.25", out) && out == 250 && parse_value(sample()[0], "10", out) && out == 10000);
    CHECK(!parse_value(sample()[0], "nan", out) && !parse_value(sample()[0], "inf", out) && !parse_value(sample()[0], "", out) && !parse_value(sample()[0], "1e400", out));
    CHECK(format_value(sample()[0], 1500) == "1.5" && format_value(sample()[0], 10000) == "10" && format_value(sample()[0], 250) == "0.25");
}

bool whole(const fs::path &p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec) && fs::file_size(p, ec) == 64;
}
void write(const fs::path &p, char c, std::size_t n = 64) {
    std::ofstream(p, std::ios::binary) << std::string(n, c);
}
char first(const fs::path &p) {
    std::ifstream in(p, std::ios::binary);
    return static_cast<char>(in.get());
}

void saveguard(const fs::path &dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const fs::path card = dir / "memcard1.ps2", folder = dir / "ironcheats";
    SaveGuard g;
    g.open(card, folder, whole);
    CHECK(g.may_store() && !g.holding());
    std::string name, error;
    CHECK(!g.backup(name, error));  // no card yet
    write(card, 'A');
    CHECK(g.backup(name, error) && whole(folder / name) && first(folder / name) == 'A');
    CHECK(g.backups().size() == 1 && g.backups()[0] == name);
    std::string second;
    CHECK(g.backup(second, error) && second != name && g.backups().size() == 2);
    g.hold("trucos");
    CHECK(g.holding() && !g.may_store() && !g.may_store() && g.held() == 2 && g.why() == "trucos");
    g.hold("otro");
    CHECK(g.why() == "trucos");
    // A restore waits for the next start and keeps the card it replaces.
    write(card, 'B');
    CHECK(!g.request_restore("../memcard1.ps2", error) && !g.request_restore("missing.ps2", error));
    CHECK(g.request_restore(name, error));
    std::string pending;
    CHECK(g.restore_pending(pending) && pending == name && first(card) == 'B');
    std::string note;
    CHECK(SaveGuard::apply_pending(card, folder, whole, note) && first(card) == 'A' && !note.empty());
    CHECK(!g.restore_pending(pending) && g.backups().size() == 3);  // the 'B' card was kept
    bool kept_b = false;
    for (const std::string &b : g.backups()) kept_b |= b.find("antes-de-restaurar") != std::string::npos && first(folder / b) == 'B';
    CHECK(kept_b);
    note.clear();
    CHECK(SaveGuard::apply_pending(card, folder, whole, note) && note.empty());  // nothing pending: nothing done
    // A copy damaged after the request: the card is not touched.
    CHECK(g.request_restore(name, error));
    write(folder / name, 'C', 10);
    CHECK(!SaveGuard::apply_pending(card, folder, whole, note) && first(card) == 'A' && !g.restore_pending(pending));
    // Cancelled: nothing happens at the next start.
    CHECK(g.request_restore(second, error));
    g.cancel_restore();
    CHECK(!g.restore_pending(pending));
    fs::remove_all(dir, ec);
}

}  // namespace

int main(int argc, char **argv) {
    rules();
    values();
    saveguard(argc > 1 ? fs::path(argv[1]) : fs::temp_directory_path() / "ironcheats_test");
    std::printf("ironcheats: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
