// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// t5run: the translated game without a window, for diagnosis and for reference runs.
#include "audit.hpp"
#ifdef T5_IRONGS
#include "coregs/coregs.h"
#include "irongs_observer.hpp"
#endif
#include "ps2/system.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

void register_generated_code();
void register_generated_vu();

namespace {

int usage() {
    std::fputs("usage: t5run <boot.elf> --disc <iso> --frames <n> [--gs software|irongs] [--frames-dir <dir>] [--frame-every <n>]\n"
               "             [--press <frame>:<button>[:<frames>]]... [--memcard <file>] [--trace-iop] [--rtc <seconds since 1970>]\n"
               "             [--audit <dir> --image <composed.elf> [--corrupt-code <frame>] [--perturb <frame>] [--dump-ram <frame>]]\n", stderr);
    return 2;
}

}

int main(int argc, char **argv) {
    if (argc < 2) return usage();
    auto &o = ps2::g_options;
    o.rtc = 1104537600;  // 2005-01-01 00:00 UTC: a run never depends on the day it is made
    o.frame_every = 0;
    t5::AuditOptions audit_options;
    std::string gs = "software";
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
        else if (a == "--rtc") o.rtc = std::strtoll(v, nullptr, 10);
        else if (a == "--audit") audit_options.out = v;
        else if (a == "--image") audit_options.image = v;
        else if (a == "--corrupt-code") audit_options.corrupt_frame = number();
        else if (a == "--perturb") audit_options.perturb_frame = number();
        else if (a == "--dump-ram") audit_options.dump_ram_frame = number();
        else if (a == "--press") {
            ps2::Press press;
            if (!ps2::parse_press(v, press)) return usage();
            o.presses.push_back(press);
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

    register_generated_code();
    register_generated_vu();
    std::uint32_t entry = 0;
    if (!ps2::load_elf(argv[1], entry)) {
        std::fprintf(stderr, "[t5] cannot load %s\n", argv[1]);
        return 1;
    }
    ps2::boot(entry, {argv[1]});
    t5::Audit audit;
    const bool auditing = !audit_options.out.empty();
    if (auditing) {
        if (!audit.open(audit_options)) {
            std::fputs("[t5] --audit needs an existing folder and --image\n", stderr);
            return 1;
        }
        o.on_vblank = [&] { audit.vblank(); };
    }
    const auto start = std::chrono::steady_clock::now();
    ps2::run();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (auditing) audit.report();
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
