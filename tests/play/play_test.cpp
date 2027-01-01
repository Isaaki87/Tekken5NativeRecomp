// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The memory card file and the configuration file of the playable host: what is read back, and what happens to damaged,
// missing and half-written files; and how many frames may wait for a stopped graphics card. --write <card>: stores cards without end, for kill_test.py to stop at any moment;
// --check <card>: recovers as the host does at start-up and says which card came out.
#include "play/backlog.hpp"
#include "play/card_store.hpp"
#include "play/settings.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>

namespace fs = std::filesystem;
using namespace t5::play;

namespace {

int failures = 0;
void check(bool ok, const char *what) {
    if (!ok) ++failures, std::fprintf(stderr, "FAIL %s\n", what);
}

std::vector<std::uint8_t> card(std::uint32_t n) {
    std::vector<std::uint8_t> v(kCardBytes);
    for (std::size_t i = 0; i < v.size(); i += 4) std::memcpy(&v[i], &n, 4);
    std::memcpy(v.data(), "Sony PS2 Memory Card Format 1.2.0.0", 35);
    return v;
}

std::vector<std::uint8_t> read(const fs::path &p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

void write(const fs::path &p, const std::vector<std::uint8_t> &v) {
    std::ofstream(p, std::ios::binary).write(reinterpret_cast<const char *>(v.data()), static_cast<std::streamsize>(v.size()));
}

// The number of the card, or 0 when it is not exactly one of card()'s.
std::uint32_t number_of(const fs::path &p) {
    const auto v = read(p);
    std::uint32_t n = 0;
    if (v.size() != kCardBytes) return 0;
    std::memcpy(&n, &v[kCardBytes - 4], 4);
    return v == card(n) ? n : 0;
}

void cards(const fs::path &dir) {
    const fs::path f = dir / "card.ps2", bak = dir / "card.ps2.bak", part = dir / "card.ps2.part";
    std::string note, error;
    check(recover_card(f, note) && note.empty() && !fs::exists(f), "first run: nothing to recover, nothing created");
    check(store_card(f, card(1).data(), kCardBytes, error) && number_of(f) == 1, "first store");
    check(store_card(f, card(2).data(), kCardBytes, error) && number_of(f) == 2 && number_of(bak) == 1, "second store keeps the first as backup");
    check(!fs::exists(part), "no temporary file left");
    check(!store_card(f, card(3).data(), kCardBytes - 1, error) && number_of(f) == 2, "a short image is refused");
    check(!store_card(f, std::vector<std::uint8_t>(kCardBytes, 7).data(), kCardBytes, error) && number_of(f) == 2, "an image that is no card is refused");
    check(store_card(dir / "blank.ps2", std::vector<std::uint8_t>(kCardBytes, 0xFF).data(), kCardBytes, error), "an unformatted card is a card");
    auto half = card(4);
    half.resize(kCardBytes / 2);
    write(part, half);
    note.clear();
    check(recover_card(f, note) && number_of(f) == 2, "stopped while writing: the old card stays");
    write(f, half);
    note.clear();
    check(recover_card(f, note) && !note.empty() && number_of(f) == 1 && read(dir / "card.ps2.damaged") == half, "damaged: backup used, damaged file kept");
    fs::remove(f);
    write(part, card(5));
    note.clear();
    check(recover_card(f, note) && !note.empty() && number_of(f) == 5, "stopped between the renames: the new card is finished");
    write(f, half);
    write(bak, half);
    note.clear();
    check(!recover_card(f, note) && read(f) == half, "damaged without backup: refused and untouched");
    check(store_card(dir / "no" / "card.ps2", card(6).data(), kCardBytes, error) == false, "a folder that is not there: reported");
    const fs::path t = dir / "thread.ps2";
    {
        CardStore s;
        s.open(t);
        for (std::uint32_t i = 10; i < 20; ++i) s.store(card(i).data(), kCardBytes);
        s.close();
        check(number_of(t) == 19 && s.written() >= 1, "closing writes the newest card");
    }
}

void settings(const fs::path &dir) {
    const fs::path f = dir / "t.ini";
    Settings a, b;
    check(!load(f, b).existed, "no file yet");
    a.iso = "D:\\juegos\\Tekken 5 = ñandú.iso";
    a.window = "fullscreen", a.scale = "1.75", a.api = "d3d11", a.profile = true, a.aspect = "16:9", a.present = "fifo", a.isa = "sse41", a.volume = 35, a.rumble = false;
    a.player[1].key[kCross] = "Keypad 0", a.player[0].pad[kL1] = "";
    check(save(f, a), "save");
    const LoadReport r = load(f, b);
    check(r.existed && r.problems.empty(), "read without problems");
    check(b.iso == a.iso && b.window == a.window && b.scale == "1.75" && b.api == "d3d11" && b.profile && b.aspect == a.aspect && b.present == a.present && b.isa == a.isa && b.volume == 35 && !b.rumble, "values come back");
    check(b.player[0].key == a.player[0].key && b.player[0].pad == a.player[0].pad && b.player[1].key == a.player[1].key && b.player[1].pad == a.player[1].pad, "bindings come back");
    std::ofstream(f, std::ios::binary) << "scale = 99\nscale = 2.5\napi = metal\nisa = avx512\nvolume = 12x\n\x01\xff garbage\np3.key.cross = A\np1.key.jump = A\nvolume = 50\r\n";
    Settings c;
    const LoadReport bad = load(f, c);
    check(bad.problems.size() == 8 && c.scale == "2" && c.api == "auto" && c.isa == "auto" && c.volume == 50, "bad lines reported, defaults kept, the rest read");

    check(scale_value("1.25") == 1.25 && scale_value("2") == 2.0 && scale_value("2.5") == 1.0 && scale_value("") == 1.0, "internal scales");

    // File format coverage only. This does not establish guest mode support.
    for (const char *aspect : {"4:3", "16:9"}) {
        for (const char *video : {"pal50", "pal60", "525p"}) {
            Settings saved;
            saved.aspect = aspect;
            saved.video = video;
            for (int pass = 0; pass < 2; ++pass) {
                saved.output = pass ? "native" : "720";
                saved.scale = pass ? "4" : "1.25";
                saved.present = pass ? "fifo" : "mailbox";
                Settings restored;
                check(save(f, saved) && load(f, restored).problems.empty() &&
                      restored.aspect == aspect && restored.video == video &&
                      restored.output == saved.output && restored.scale == saved.scale &&
                      restored.present == saved.present, "video and presentation round trip independently");
            }
        }
    }

    Settings d, e;
    check(d.window == "fullscreen" && d.video == "525p" && d.threads == "ee-vu-gs" && d.isa == "auto" && d.fast_boot && d.memory_card && profile_of(d) == 1, "first start: whole screen, progressive, three threads, the balanced profile");
    for (std::size_t i = 0; i < kProfiles.size(); ++i) {
        apply_profile(d, kProfiles[i]);
        d.video = i ? "525p" : "pal60", d.monitor = "full", d.window = "borderless";
        check(save(f, d) && load(f, e).problems.empty() && profile_of(e) == static_cast<int>(i) && e.video == d.video && e.monitor == "full" && e.window == "borderless", "a profile and the video mode come back");
        int w = 0, h = 0;
        check(output_size(e, w, h) && w * 9 == h * 16 && h == (i ? 1080 : 720), "its output");
    }
    e.fxaa = !e.fxaa;
    check(profile_of(e) < 0 && needs_restart(d, e), "any other value is nobody's profile");
    e = d, e.monitor = "off", e.volume = 10, e.window = "window", e.output = "900", e.aspect = "16:9";
    check(!needs_restart(d, e), "what changes while playing");
    std::ofstream(f, std::ios::binary) << "filter = sharp\nvideo = 576p\noutput = 1440\n";
    Settings old;
    check(load(f, old).problems.size() == 2 && old.video == "525p" && old.output == "1080", "the old filter is passed over, unknown modes are reported");
    std::ofstream(f, std::ios::binary) << "video = pal50\nupscale = fsr\n";
    check(load(f, old).problems.empty() && old.video == "525p", "interlaced without having been asked becomes progressive");
    old.video = "pal50";
    check(save(f, old) && load(f, e).problems.empty() && e.video == "pal50", "interlaced, asked for, stays");
}

// The graphics card that stops for a moment, and the one that is always late.
void backlog() {
    Backlog b;
    for (int i = 0; i < 100; ++i) b.seen(0);
    check(b.most() == 12, "twelve frames may wait at rest");
    for (const std::uint32_t w : {1u, 2u, 3u, 4u, 5u, 3u, 1u, 0u}) b.seen(w);
    check(b.most() == 12, "a short stop is let through");
    for (int i = 0; i < 31; ++i) b.seen(12);
    check(b.most() == 2, "a card always behind gets the usual two frames");
    b.seen(2), b.seen(1);
    check(b.most() == 2, "still behind");
    b.seen(0);
    check(b.most() == 12, "caught up");
}

}

int main(int argc, char **argv) {
    if (argc == 3 && std::strcmp(argv[1], "--write") == 0) {
        std::string error;
        for (std::uint32_t n = 1;; ++n)
            if (store_card(argv[2], card(n).data(), kCardBytes, error)) std::printf("%u\n", n), std::fflush(stdout);
    }
    if (argc == 3 && std::strcmp(argv[1], "--check") == 0) {
        std::string note;
        const bool ok = recover_card(argv[2], note);
        std::printf("%u %s\n", ok ? number_of(argv[2]) : 0, note.c_str());
        return ok ? 0 : 1;
    }
    if (argc != 2) return 2;
    const fs::path dir = argv[1];
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    cards(dir);
    settings(dir);
    backlog();
    std::printf("play_test: %d failures\n", failures);
    return failures ? 1 : 0;
}
