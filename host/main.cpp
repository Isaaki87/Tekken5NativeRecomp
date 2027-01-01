// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// t5run: the translated game without a window, for diagnosis and for reference runs.
#include "audit.hpp"
#ifdef T5_IRONGS
#include "coregs/coregs.h"
#include "irongs_observer.hpp"
#endif
#ifdef T5_PROFILE
#include "profile_win.hpp"
#endif
#include "isa.hpp"
#include "modes.hpp"
#include "ps2/memory.hpp"
#include "threads.hpp"
#include "video_mode.hpp"
#include "cheats_cli.hpp"
#include "dw_bot.hpp"
#include "watch.hpp"

#include "ps2/system.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <fstream>
#include <map>
#include <string>

#ifdef T5_ROLLBACK_LAB
namespace t5::rollback_lab { void install(); void report(); }
#endif
namespace {

int usage() {
    std::fputs("usage: t5run <boot.elf> --disc <iso> --frames <n> [--gs software|irongs] [--frames-dir <dir>] [--frame-every <n>]\n"
               "             [--press <frame>:<button>[:<frames>]]... [--press-file <file>] [--memcard <file>] [--osd-language <n>] [--trace-iop] [--save-state <frame>:<file>] [--load-state <file>] [--rtc <seconds since 1970>] [--video pal50|pal60|525p]\n"
               "             [--audit <dir> --image <composed.elf> [--corrupt-code <frame>] [--perturb <frame>] [--dump-ram <frame>]]\n"
               "             [--threads 1|ee-gs|ee-vu|ee-vu-gs] [--mark <frame>] [--pace <hz>] [--final-state 1] [--time-vu 1] [--isa auto|sse2|sse41|avx2|ee=<isa>,vu1=<isa>]\n", stderr);
    return 2;
}

}

int main(int argc, char **argv) {
#ifdef T5_IRONGS
    if (argc == 2 && std::string(argv[1]) == "--compile-shaders") return t5::compile_shaders();
#endif
    if (argc < 2) return usage();
    auto &o = ps2::g_options;
    o.rtc = 1104537600;  // 2005-01-01 00:00 UTC: a run never depends on the day it is made
    o.frame_every = 0;
    ps2::time_vu_programs() = false;  // --time-vu 1 to see VU0 and VU1 in the times printed
    t5::AuditOptions audit_options;
    std::string gs = "software";
    t5::RunOptions run_options;
    bool final_state = false;
    std::string load;
    if constexpr (!t5::region::kPal) ps2::g_options.pal = false;  // until the game sets its mode
    t5::VideoMode video;
    std::string isa_request = "auto";
    [[maybe_unused]] std::string profile;
    [[maybe_unused]] std::uint64_t profile_from = 0;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--trace-iop") {
            o.trace_iop_modules = true;
            continue;
        }
        if (i + 1 >= argc) return usage();
        const char *v = argv[++i];
        const auto number = [v] { return std::strtoull(v, nullptr, 10); };
        if (a == "--disc") o.disc_path = v;
        else if (a == "--frames") o.max_frames = number();
        else if (a == "--gs") gs = v;
        else if (a == "--frames-dir") o.frames_dir = v;
        else if (a == "--frame-every") o.frame_every = static_cast<std::uint32_t>(number());
        else if (a == "--memcard") o.memcard_path = v;
        else if (a == "--osd-language") o.osd_language = static_cast<int>(number());  // as the playable host sets it: 1 en, 2 fr, 3 es, 4 de, 5 it
        else if (a == "--rtc") o.rtc = std::strtoll(v, nullptr, 10);
        else if (a == "--audit") audit_options.out = v;
        else if (a == "--image") audit_options.image = v;
        else if (a == "--corrupt-code") audit_options.corrupt_frame = number();
        else if (a == "--perturb") audit_options.perturb_frame = number();
        else if (a == "--isa") isa_request = v;
        else if (a == "--time-vu") ps2::time_vu_programs() = number() != 0;
        else if (a == "--final-state") final_state = number() != 0;
        else if (a == "--threads") {
            if (!t5::parse_threads(v, run_options.threads)) return usage();
        } else if (a == "--mark") run_options.mark = number();
        else if (a == "--pace") run_options.pace_hz = std::strtod(v, nullptr);
        else if (a == "--save-state") o.save_state_frame = std::strtoull(v, nullptr, 10), o.save_state_path = std::string(v).substr(std::string(v).find(':') + 1);  // <frame>:<file>
        else if (a == "--load-state") load = v;
        else if (a == "--video") {
            if (!video.choose(v)) return usage();
        }
        else if (a == "--dump-ram") audit_options.dump_ram_frame = number();
#ifdef T5_PROFILE
        else if (a == "--profile") profile = v;
        else if (a == "--profile-from") profile_from = number();
#endif
        else if (a == "--press") {
            ps2::Press press;
            if (!ps2::parse_press(v, press)) return usage();
            o.presses.push_back(press);
        } else if (a == "--press-file") {  // the same, one per line, for input longer than a command line
            std::ifstream in(v);
            for (std::string line; std::getline(in, line);) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.empty() || line[0] == '#') continue;
                ps2::Press press;
                if (!ps2::parse_press(line, press)) return usage();
                o.presses.push_back(press);
            }
        } else return usage();
    }
    // The base can interpret untranslated EE code when this is set. Here missing code always stops the run.
    if (std::getenv("PS2_INTERP") || std::getenv("PS2_INTERP_RANGE")) {
        std::fputs("[t5] PS2_INTERP is set: refused, this executable never interprets EE code\n", stderr);
        return 2;
    }

#ifdef T5_IRONGS
    std::unique_ptr<coregs::Renderer> renderer;
    std::unique_ptr<t5::IronGsObserver> observer;
#endif
    if (gs == "irongs") {
#ifdef T5_IRONGS
        t5::set_renderer_switches();
        renderer = std::make_unique<coregs::Renderer>();
        coregs::Options options;
        std::string error;
        try {
            options = coregs::parse_options([](const char *name) { return std::getenv(name); });
        } catch (const coregs::OptionError &e) {
            std::fprintf(stderr, "[t5] %s\n", e.what());
            return 1;
        }
        if (!renderer->init(options, error)) {
            std::fprintf(stderr, "[t5] IronGS: %s\n", error.c_str());
            return 1;
        }
        observer = std::make_unique<t5::IronGsObserver>(*renderer);
        observer->set_dumps(o.frames_dir, o.frame_every);
        o.frames_dir.clear();
        ps2::gs::set_observer(observer.get(), true);
        std::fprintf(stderr, "[t5] IronGS on %s, scale %u\n", renderer->device_report().device_name.c_str(), options.scale);
#else
        std::fputs("[t5] this build has no IronGS\n", stderr);
        return 2;
#endif
    } else if (gs != "software") return usage();

    t5::IsaChoice isa;
    std::string isa_error;
    if (!t5::choose_isa(isa_request, isa, isa_error)) {
        std::fprintf(stderr, "[t5] --isa: %s\n", isa_error.c_str());
        return 2;
    }
    t5::register_translated(isa);
    std::fprintf(stderr, "[t5] translated code: %s\n", t5::describe(isa).c_str());
    std::uint32_t entry = 0;
    if (!ps2::load_elf(argv[1], entry)) {
        std::fprintf(stderr, "[t5] cannot load %s\n", argv[1]);
        return 1;
    }
    std::vector<std::string> guest_args = video.arguments();
    guest_args.insert(guest_args.begin(), argv[1]);
    t5::cheats_cli::install_from_env();  // before the boot: the card is read then
    t5::install_modes();
    ps2::boot(entry, guest_args);
    if (!load.empty() && !ps2::load_state(load)) return 1;
    t5::Audit audit;
    t5::Runner runner(run_options);
    const bool auditing = !audit_options.out.empty();
    if (auditing) {
        audit_options.vu_thread = run_options.threads == t5::Threads::ee_vu || run_options.threads == t5::Threads::ee_vu_gs;
        if (!audit.open(audit_options)) {
            std::fputs("[t5] --audit needs an existing folder and --image\n", stderr);
            return 1;
        }
    }
    // Laboratory only (t5run): T5_POKE_AT=<frame>:<address>:<32-bit value>[,...], in hexadecimal but for the frame.
    std::multimap<std::uint64_t, std::pair<std::uint32_t, std::uint32_t>> pokes;
    if (const char *s = std::getenv("T5_POKE_AT"))
        for (unsigned long long frame; *s;) {
            unsigned address = 0, value = 0;
            int used = 0;
            if (std::sscanf(s, "%llu:%x:%x%n", &frame, &address, &value, &used) != 3) return usage();
            pokes.emplace(frame, std::pair{address, value});
            s += used;
            if (*s == ',') ++s;
        }
    // Laboratory only: T5_DUMP_RAM=<first frame>:<step>:<prefix>, the EE's memory to <prefix><frame>.bin; T5_HOLD=<address>:<value>[,...] (hexadecimal,
    // 16 bits), written every VBlank.
    unsigned long long dump_first = 0, dump_step = 0;
    char dump_prefix[400] = "";
    if (const char *s = std::getenv("T5_DUMP_RAM")) std::sscanf(s, "%llu:%llu:%399s", &dump_first, &dump_step, dump_prefix);
    std::vector<std::pair<std::uint32_t, std::uint16_t>> holds;
    if (const char *s = std::getenv("T5_HOLD"))
        for (unsigned address = 0, value = 0; *s; *s == ',' ? ++s : s) {
            int used = 0;
            if (std::sscanf(s, "%x:%x%n", &address, &value, &used) != 2) return usage();
            holds.emplace_back(address & 0x01FFFFFFu, static_cast<std::uint16_t>(value));
            s += used;
        }
    o.on_vblank = [&] {
        for (const auto &[address, value] : holds) {  // an odd address: only down to the value, never up (a hit still ends the round)
            std::uint16_t now;
            std::memcpy(&now, ps2::g_ram + (address & ~1u), 2);
            if (!(address & 1u) || static_cast<std::int16_t>(now) > static_cast<std::int16_t>(value)) std::memcpy(ps2::g_ram + (address & ~1u), &value, 2);
        }
        if (const std::uint64_t f = ps2::frame_count(); dump_step && f >= dump_first && (f - dump_first) % dump_step == 0) {
            const std::string name = dump_prefix + std::to_string(f) + ".bin";
            if (std::FILE *out = std::fopen(name.c_str(), "wb")) std::fwrite(ps2::g_ram, 1, ps2::kRamSize, out), std::fclose(out);
        }
        for (auto [p, end] = pokes.equal_range(ps2::frame_count()); p != end; ++p) std::memcpy(ps2::g_ram + (p->second.first & 0x01FFFFFFu), &p->second.second, 4);
        video.step(ps2::frame_count());
        if (auditing) audit.vblank();
#ifdef T5_PROFILE
        if (!profile.empty() && ps2::frame_count() == std::max<std::uint64_t>(profile_from, 1)) t5::profile::start();
#endif
        t5::cheats_cli::vblank();
        t5::dw_bot::vblank();
        runner.vblank();
    };
    t5::watch::install_from_env();  // IronCheats research
    const auto start = std::chrono::steady_clock::now();
#ifdef T5_ROLLBACK_LAB
    t5::rollback_lab::install();
#endif
    runner.run();
#ifdef T5_ROLLBACK_LAB
    t5::rollback_lab::report();
#endif
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
#ifdef T5_PROFILE
    if (!profile.empty()) t5::profile::write(profile);
#endif
    if (final_state) std::fprintf(stderr, "[t5] final state %s\n", t5::state_line().c_str());
    if (const char *dump = std::getenv("T5_DUMP_RAM")) {  // the main memory where the run ended
        std::ofstream(dump, std::ios::binary).write(reinterpret_cast<const char *>(ps2::g_ram), 0x02000000);
    }
    if (auditing) audit.report();
    t5::cheats_cli::report();
    runner.report();
    std::fprintf(stderr, "[t5] %llu frames in %.2f s; inside: IOP %.0f ms (SPU2 %.0f ms), VU0 %.0f ms, VU1 %.0f ms\n", static_cast<unsigned long long>(ps2::frame_count()),
                 seconds, ps2::subsystem_ms(ps2::Subsystem::iop), ps2::subsystem_ms(ps2::Subsystem::spu2), ps2::subsystem_ms(ps2::Subsystem::vu0_micro),
                 ps2::subsystem_ms(ps2::Subsystem::vu1_micro));
#ifdef T5_IRONGS
    if (observer) {
        const t5::IronGsTotals &t = observer->totals();
        std::fprintf(stderr, "[t5] IronGS: %llu GIF calls, %llu bytes, %llu VBlanks, %llu downloads, %llu pictures, %.0f ms on this thread\n",
                     static_cast<unsigned long long>(t.gif_calls), static_cast<unsigned long long>(t.gif_bytes), static_cast<unsigned long long>(t.vblanks),
                     static_cast<unsigned long long>(t.downloads), static_cast<unsigned long long>(t.dumps), t.host_us / 1000.0);
        ps2::gs::set_observer(nullptr, false);
        observer.reset();
        renderer.reset();
    }
#endif
    return ps2::halt_reason() == "frame limit reached" ? 0 : 3;
}
