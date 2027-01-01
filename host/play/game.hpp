// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The running game behind its window. Three clocks that never push each other: the guest's, held to its own video
// rate; the sound card's, which takes the samples it needs; and the monitor's, which shows the newest picture.
// Threads: the window's, which owns this object; EE; VU1; and GS, the only one that ever touches IronGS.
#pragma once

#include "backlog.hpp"
#include "card_store.hpp"
#if T5_IRONCHEATS
#include "ironcheats/core/saveguard.hpp"
#endif
#include "input.hpp"
#include "settings.hpp"
#include "sound.hpp"
#include "memory_log.hpp"
#include "telemetry.hpp"

#include "../isa.hpp"
#include "../threads.hpp"
#include "../video_mode.hpp"

#include "coregs/coregs.h"
#include "ps2/system.hpp"

#include <SDL3/SDL.h>

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace t5::play {

class Online;

struct Arguments {
    Online *online = nullptr;  // --online: the match being played with another computer
    std::uint64_t net_break = ~0ull;  // test
    std::filesystem::path memory_log;
    bool online_wanted = false;
    std::filesystem::path user;
    std::string iso;
    bool setup = false, no_pace = false, plain_scheduling = false, final_state = false, mute = false, input_test = false, pad_test = false, window_test = false;
    std::string pad_script;  // tests: what a virtual controller does
    int fast_boot = -1;                // -1: as configured
    std::uint64_t quit_at = 0;         // as closing the window at that frame
    std::uint64_t mark = 0;            // measure from this frame on
    std::filesystem::path diagnostics;  // folder; also turns the measurements on
    std::filesystem::path menu_capture;
    int menu_page = 0;
    std::vector<std::uint64_t> shots, pauses, menus, rams;  // rams: the console's memory to a file at those frames
    std::vector<ps2::Press> presses2;  // --press-file2: what the second player presses
    std::uint64_t stall = 0;  // test: the GS thread stops at this frame
    int stall_ms = 0;
    std::string load_state;   // IronBenchmark: go on from a saved state instead of the start-up
};

// StarBlade, the game's own loading screen, is a loop over a state that ends by itself when START is pressed once the
// loading behind it is complete. The fast start presses START, as a player would, every few frames while that loop
// runs its demonstration. Nothing of the game is skipped, written or changed.
class FastBoot {
public:
    std::uint16_t step(std::uint64_t frame);  // the buttons to hold at this VBlank
    bool done() const { return done_; }

private:
    std::uint16_t last_ = 0xFFFF;
    bool seen_ = false, done_ = false;
};

// The next process must not inherit what this one told the renderer: its configuration may be another.
void forget_renderer_options();

class Game {
public:
    Game(const Arguments &a, Settings &s, const std::filesystem::path &user, Input &input) : a_(a), s_(s), user_(user), input_(input) {}
    // Window thread.
    bool prepare(std::string &error);
    void start();
    bool finished() const { return finished_; }
    bool failed() const { return failed_; }
    std::string error();
    void set_paused(bool on);  // on: returns when the game has stopped
    void request_quit();
    int join();  // the process's exit code
    SDL_Window *window() const { return window_; }
    void window_resized();
    void set_hidden(bool hidden) { hidden_ = hidden; }
    void set_aspect(const std::string &name);
    void screenshot_next() { shot_ = true; }
    void set_volume(int percent) { sound_.set_volume(percent); }
    void set_window_mode(const std::string &mode);
    // Android: IronGS lets the window go (the menu draws on it, or the app leaves the screen) and takes it back. Any thread;
    // returns when the GS thread has done it (or after 3 s).
    void lend_window(bool lend);
    Telemetry &telemetry() { return telemetry_; }
    SoundStats sound() const { return sound_.stats(); }
    void set_monitor(bool on) { watched_ = on; }  // the core's clock is only measured for somebody
    double target_hz() const { return hz_; }
    std::string describe_setup() const;           // two short lines: what is running
    std::string gpu();
    std::string card_error() const { return card_.last_error(); }
#if T5_IRONCHEATS
    ironcheats::SaveGuard &guard() { return guard_; }
#endif

private:
    void gs_thread();
    void service_window(coregs::Renderer &r);  // GS thread: a pending lend_window()
    void fail(const std::string &why);
    void show(coregs::Renderer &r, std::uint64_t frame, coregs::PresentPhase phase);
    void screenshot(coregs::Renderer &r, std::uint64_t frame, coregs::PresentPhase phase);
    void vblank();
    void give_input();
    bool online_vblank(std::uint64_t frame);
    void online_turn();
    void follow_the_other();
    bool boot_step(std::uint64_t frame);
    bool wait_while_paused();
    void measure(std::uint64_t frame, Clock::time_point arrived, Clock::time_point released, float late);

    const Arguments &a_;
    Settings &s_;
    std::filesystem::path user_, boot_;
    Input &input_;
    Sound sound_;
    Telemetry telemetry_;
    std::unique_ptr<MemoryLog> memory_;  // only with --memory-log
    CardStore card_;
#if T5_IRONCHEATS
    ironcheats::SaveGuard guard_;
#endif
    SDL_Window *window_ = nullptr;
    void *native_ = nullptr;
#if !defined(_WIN32) && !defined(__ANDROID__)
    coregs::LinuxWindow linux_window_;  // what native_ points to outside Windows (X11 or Wayland)
#endif
    std::atomic<int> lend_request_{0};  // 1: let the window go, 2: take it back
    bool lent_ = false;                  // under m_
    std::atomic<bool> lent_now_{false};
    std::atomic<coregs::Renderer *> renderer_now_{nullptr};  // GS thread's, while the game runs
    std::thread gs_, shots_;
    std::unique_ptr<Runner> runner_;
    IsaChoice isa_;
    std::string device_;
    bool measure_ = false;
    std::atomic<bool> watched_{false};
    std::atomic<double> hz_{50};
    std::uint64_t card_ns_ = 0, card_frame_ = 0;  // GS thread: the graphics card up to then
    VideoMode video_;

    std::atomic<std::uint64_t> size_{0};  // new window size for the GS thread: width << 32 | height
    std::atomic<std::uint32_t> aspect_{0};
    std::atomic<bool> aspect_changed_{true}, hidden_{false}, quit_{false}, finished_{false}, shot_{false}, booted_{false}, failed_{false};
    std::mutex m_;
    std::condition_variable wake_;
    bool paused_ = false, waiting_ = false;
    std::string error_;

    // Emulation thread.
    FastBoot fast_;
    std::atomic<std::uint64_t> first_output_{UINT64_MAX};
    double movie_wait_seconds_ = 0;
    bool movie_ready_ = false, movie_setup_ = false;
    int requested_width_ = -1;
    void observe_movie(std::uint64_t frame);
    Backlog backlog_;
    int closing_ = 0;
    Clock::time_point due_{}, released_{}, began_{};
    std::array<double, 3> cpu_{};
    double iop_ms_ = 0, spu2_ms_ = 0, boot_ms_ = 0;
    std::uint64_t boot_frame_ = 0;

    static constexpr std::size_t kStamps = 64;
    std::array<std::atomic<std::int64_t>, kStamps> stamp_{};  // release of each VBlank, for the GS thread
    Clock::time_point shown_{};                               // GS thread
};

void set_env(const char *name, const char *value);

}
