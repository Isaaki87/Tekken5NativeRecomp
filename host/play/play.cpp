// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// tekken5: the game in a window. Command line, configuration, window events; the game itself is in game.cpp.
#include "game.hpp"
#include "game_disc.hpp"
#include "menu.hpp"
#include "menu_text.hpp"
#include "monitor.hpp"
#include "online.hpp"
#ifdef __ANDROID__
#include "android.hpp"
#endif

#include "../irongs_observer.hpp"
#include "../modes.hpp"
#include "coregs/caps.h"
#include "ps2/system.hpp"

#if T5_IRONCHEATS
#include "ironcheats/t5/t5_cheats.hpp"
#endif

#include <SDL3/SDL_main.h>

#ifdef _WIN32
#include <process.h>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <csignal>
#include <dlfcn.h>
#include <spawn.h>
#include <unistd.h>
extern char **environ;
#endif

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <cstring>
#include <ctime>
#include <initializer_list>
#include <thread>
#include <utility>

namespace {

using namespace t5::play;
namespace fs = std::filesystem;

constexpr const char *kTitle = "Tekken 5 Native Recomp";

std::string g_language = "es";  // of the settings, for the messages

void complain(const std::string &spanish) {
    const std::string text = menu_text(spanish, g_language);
    std::fprintf(stderr, "[play] %s\n", text.c_str());
    if (!std::getenv("T5_NO_DIALOGS")) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kTitle, text.c_str(), nullptr);
}

int usage() {
    std::fputs("usage: tekken5 [--iso <file>] [--user-dir <dir>] [--setup] [--fast-boot 0|1] [--diag <dir>]\n"
               "tests: [--frames <n>] [--quit-at <n>] [--press <frame>:<button>[:<frames>]]... [--press-file <file>] [--press-file2 <file>] [--ram <frame>]... [--memory-log <csv>] [--input-test] [--pad-test] [--window-test] [--shot <frame>]... [--pause <frame>]... [--stall <frame>:<ms>]\n"
               "       [--no-pace] [--mute] [--rtc <seconds since 1970>] [--mark <frame>] [--final-state] [--plain-scheduling] [--menu-capture <png>] [--menu-page <n>] [--pad-script setup|quit|restart] [--save-state <frame>:<file>]\n", stderr);
    return 2;
}

bool parse(int argc, char **argv, Arguments &a) {
    auto &o = ps2::g_options;
    const std::pair<const char *, bool *> flags[] = {{"--setup", &a.setup}, {"--no-pace", &a.no_pace}, {"--mute", &a.mute}, {"--final-state", &a.final_state}, {"--input-test", &a.input_test}, {"--pad-test", &a.pad_test}, {"--window-test", &a.window_test}, {"--plain-scheduling", &a.plain_scheduling}, {"--online", &a.online_wanted}};
    for (int i = 1; i < argc; ++i) {
        const std::string s = argv[i];
        const auto flag = std::find_if(std::begin(flags), std::end(flags), [&s](const auto &f) { return s == f.first; });
        if (flag != std::end(flags)) {
            *flag->second = true;
            continue;
        }
        if (i + 1 >= argc) return false;
        const char *v = argv[++i];
        const auto number = [v] { return std::strtoull(v, nullptr, 10); };
        if (s == "--iso") a.iso = fs::absolute(v).string();
        else if (s == "--user-dir") a.user = v;
        else if (s == "--fast-boot") a.fast_boot = number() != 0;
        else if (s == "--diag") a.diagnostics = v;
        else if (s == "--memory-log") a.memory_log = v;
        else if (s == "--frames") o.max_frames = number();
        else if (s == "--quit-at") a.quit_at = number();
        else if (s == "--mark") a.mark = number();
        else if (s == "--shot") a.shots.push_back(number());
        else if (s == "--pause") a.pauses.push_back(number());
        else if (s == "--stall") a.stall = number(), a.stall_ms = std::strchr(v, ':') ? std::atoi(std::strchr(v, ':') + 1) : 80;
        else if (s == "--menu-capture") a.menu_capture = v;
        else if (s == "--pad-script") a.pad_script = v;
        else if (s == "--menu-page") a.menu_page = std::atoi(v);
        else if (s == "--save-state") o.save_state_frame = number(), o.save_state_path = std::strchr(v, ':') ? std::strchr(v, ':') + 1 : "";
        else if (s == "--load-state") a.load_state = v;
        else if (s == "--net-break") a.net_break = number();
        else if (s == "--rtc") o.rtc = std::strtoll(v, nullptr, 10);
        else if (s == "--ram") a.rams.push_back(number());
        else if (s == "--press-file" || s == "--press-file2") {
            std::ifstream in(v);
            for (std::string line; std::getline(in, line);) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.empty() || line[0] == '#') continue;
                ps2::Press p;
                if (!ps2::parse_press(line, p)) return false;
                (s == "--press-file" ? o.presses : a.presses2).push_back(p);
            }
        } else if (s == "--press") {
            ps2::Press p;
            if (!ps2::parse_press(v, p)) return false;
            o.presses.push_back(p);
        } else return false;
    }
    return true;
}

// A disc beside the program or in an ISO folder there, so that a first start may need no questions.
std::string find_disc(const fs::path &base) {
    std::error_code ec;
    const fs::path here = fs::current_path(ec);
    for (const fs::path &dir : {base, base / "ISO", here, here / "ISO"})
        for (const auto &entry : fs::directory_iterator(dir, ec)) {
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (ext == ".iso" && check_disc(entry.path()).ok) return entry.path().string();
        }
    return {};
}

// Keys as the system would report them, to test the whole way from a key to the game.
void test_keys(const Settings &s, Input &input, std::uint64_t frame) {
    static constexpr std::pair<std::uint64_t, Button> script[] = {{520, kLeft}, {560, kCross}, {700, kStart}, {760, kCross}, {820, kDown}, {850, kDown}, {880, kUp}};
    for (const auto &[at, button] : script)
        for (const bool down : {true, false})
            if (frame == at + (down ? 0u : 3u)) {
                SDL_Event e{};
                e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
                e.key.scancode = SDL_GetScancodeFromName(s.player[0].key[button].c_str());
                e.key.down = down;
                input.event(e);
            }
}

// What a player does to the window while the game runs, the menu included.
void test_window(SDL_Window *w, std::uint64_t frame) {
    const auto key = [](SDL_Scancode code) {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.scancode = code;
        e.key.down = true;
        SDL_PushEvent(&e);
    };
    switch (frame) {
    case 400: SDL_SetWindowSize(w, 900, 500); break;
    case 450: SDL_MinimizeWindow(w); break;
    case 500: SDL_RestoreWindow(w); break;
    case 550: SDL_MaximizeWindow(w); break;
    case 600: SDL_RestoreWindow(w); break;
    case 650: case 750: key(SDL_SCANCODE_F11); break;
    case 800: key(SDL_SCANCODE_F1), key(SDL_SCANCODE_DOWN), key(SDL_SCANCODE_UP), key(SDL_SCANCODE_ESCAPE); break;
    case 850: SDL_SetWindowSize(w, 1600, 900); break;
    case 900: key(SDL_SCANCODE_F12); break;
    default: return;
    }
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(w, &width, &height);
    std::fprintf(stderr, "[test] window at frame %llu: was %dx%d\n", static_cast<unsigned long long>(frame), width, height);
}

// Two controllers made of nothing, for a machine that has none to test with: two players choose "VS BATTLE", and the
// second one is pulled out and plugged in again. Everything after SDL's driver is what a real one goes through.
class VirtualPads {
public:
    void step(std::uint64_t frame);

private:
    static bool SDLCALL rumble(void *self, Uint16 low, Uint16 high) {
        if (low || high) std::fprintf(stderr, "[test] rumble reaches virtual controller %d: %u %u\n", static_cast<int>(reinterpret_cast<std::intptr_t>(self)) + 1, low, high);
        return true;
    }
    void attach(int n);
    SDL_JoystickID id_[2]{};
    SDL_Joystick *pad_[2]{};
    std::uint64_t last_ = 0;
};

void VirtualPads::attach(int n) {
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    d.naxes = SDL_GAMEPAD_AXIS_COUNT;
    d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    d.name = n ? "Virtual pad 2" : "Virtual pad 1";
    d.product_id = static_cast<Uint16>(n + 1);
    d.userdata = reinterpret_cast<void *>(static_cast<std::intptr_t>(n));
    d.Rumble = rumble;
    id_[n] = SDL_AttachVirtualJoystick(&d);
    pad_[n] = SDL_OpenJoystick(id_[n]);
    if (!pad_[n]) std::fprintf(stderr, "[test] no virtual controller: %s\n", SDL_GetError());
}

void VirtualPads::step(std::uint64_t frame) {
    struct Step {
        std::uint64_t frame;
        int pad, button;
    };
    static constexpr Step script[] = {{700, 0, SDL_GAMEPAD_BUTTON_START}, {760, 0, SDL_GAMEPAD_BUTTON_SOUTH}, {820, 0, SDL_GAMEPAD_BUTTON_DPAD_DOWN}, {836, 0, SDL_GAMEPAD_BUTTON_DPAD_DOWN}, {852, 0, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                                      {1300, 0, SDL_GAMEPAD_BUTTON_DPAD_UP}, {1360, 0, SDL_GAMEPAD_BUTTON_SOUTH}, {1600, 1, SDL_GAMEPAD_BUTTON_DPAD_RIGHT}, {1620, 1, SDL_GAMEPAD_BUTTON_DPAD_RIGHT}, {1680, 0, SDL_GAMEPAD_BUTTON_SOUTH},
                                      {1740, 1, SDL_GAMEPAD_BUTTON_SOUTH}, {1900, 0, SDL_GAMEPAD_BUTTON_SOUTH}, {1960, 1, SDL_GAMEPAD_BUTTON_SOUTH}, {2040, 0, SDL_GAMEPAD_BUTTON_SOUTH}, {2160, 1, SDL_GAMEPAD_BUTTON_SOUTH}, {2220, 0, SDL_GAMEPAD_BUTTON_SOUTH}};
    for (; last_ < frame; ++last_) {
        const std::uint64_t f = last_ + 1;
        if (f == 1 || f == 600) attach(f == 600);
        if (f == 1000) {
            SDL_CloseJoystick(pad_[1]);
            SDL_DetachVirtualJoystick(id_[1]);
            pad_[1] = nullptr;
        }
        if (f == 1060) attach(1);
        for (const Step &s : script)
            if (pad_[s.pad] && (f == s.frame || f == s.frame + 4)) SDL_SetJoystickVirtualButton(pad_[s.pad], s.button, f == s.frame);
        // In the fight: the first player walks forward and hits.
        if (f > 2300 && pad_[0] && f % 12 == 0) {
            SDL_SetJoystickVirtualButton(pad_[0], SDL_GAMEPAD_BUTTON_DPAD_RIGHT, f % 48 < 24);
            SDL_SetJoystickVirtualButton(pad_[0], SDL_GAMEPAD_BUTTON_WEST, f % 24 == 0);
            SDL_SetJoystickVirtualAxis(pad_[1], SDL_GAMEPAD_AXIS_LEFTX, f % 96 < 48 ? -32767 : 0);
        }
    }
}

// The machine has one life per process: new settings that need another one start another process.
#ifdef __ANDROID__
fs::path g_user;  // Android: where the restart is asked for
#endif
void start_again(int argc, char **argv) {
#if defined(__ANDROID__)
    // Android: the game's activity runs in a process of its own, which ends with the game; GameActivity finds this file and opens
    // the game again with the same disc.
    (void)argc, (void)argv;
    forget_renderer_options();
    std::ofstream(g_user / "reiniciar").put('1');
#elif defined(_WIN32)
    std::vector<std::string> quoted{'"' + std::string(argv[0]) + '"'};
    for (int i = 1; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--iso" || s == "--pad-script") ++i;  // the disc in the configuration now
        else if (s != "--setup") quoted.push_back('"' + s + '"');
    }
    forget_renderer_options();
    std::vector<const char *> next;
    for (const std::string &q : quoted) next.push_back(q.c_str());
    next.push_back(nullptr);
    _spawnv(_P_NOWAIT, argv[0], next.data());
#else
    std::vector<std::string> kept{argv[0]};
    for (int i = 1; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--iso" || s == "--pad-script") ++i;  // the disc in the configuration now
        else if (s != "--setup") kept.push_back(s);
    }
    forget_renderer_options();
    std::vector<char *> next;
    for (std::string &k : kept) next.push_back(k.data());
    next.push_back(nullptr);
    std::error_code ec;
    const fs::path self = fs::read_symlink("/proc/self/exe", ec);
    pid_t child = 0;
    if (posix_spawn(&child, ec ? argv[0] : self.c_str(), nullptr, nullptr, next.data(), environ) != 0) std::fprintf(stderr, "[play] cannot start again\n");
#endif
}

// What a player does with a controller alone. setup: in the first menu, opens the list of files, the first folder
// and the first disc image in it, and plays; quit: opens the menu, goes back, opens it again and leaves; restart: changes the profile and restarts.
void pad_script(const std::string &what) {
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    d.naxes = SDL_GAMEPAD_AXIS_COUNT;
    d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    d.name = "Virtual pad";
    if (what == "setup") SDL_Delay(2000);
    const SDL_JoystickID id = SDL_AttachVirtualJoystick(&d);
    SDL_Joystick *pad = SDL_OpenJoystick(id);
    SDL_Delay(500);
    const auto press = [pad](std::initializer_list<int> buttons) {
        for (const int b : buttons) SDL_SetJoystickVirtualButton(pad, b, true);
        SDL_Delay(80);
        for (const int b : buttons) SDL_SetJoystickVirtualButton(pad, b, false);
        SDL_Delay(900);
    };
    constexpr int kUp = SDL_GAMEPAD_BUTTON_DPAD_UP, kDown = SDL_GAMEPAD_BUTTON_DPAD_DOWN, kRight = SDL_GAMEPAD_BUTTON_DPAD_RIGHT, kA = SDL_GAMEPAD_BUTTON_SOUTH;
    const auto menu = [&press] { press({SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK}); };
    if (what == "setup") {
        for (const int b : {kDown, kA, kDown, kA, kDown, kA}) press({b});
        SDL_Delay(2000);  // the disc is being looked at
        for (const int b : {kUp, kA}) press({b});
        SDL_CloseJoystick(pad);
        SDL_DetachVirtualJoystick(id);
    } else if (what == "restart") {
        menu();
        for (const int b : {kDown, kDown, kDown, kRight, kUp, kUp, kA}) press({b});
    } else {
        menu();
        press({SDL_GAMEPAD_BUTTON_EAST});
        menu();
        press({kUp});  // from the first line to the last
        press({kA});
    }
}

class Session {
public:
    Session(const Arguments &a, Settings &s, const fs::path &user, Input &input, MenuContext menu) : a_(a), s_(s), user_(user), input_(input), menu_(std::move(menu)), game_(a, s, user, input), running_(s) {
#if T5_IRONCHEATS
        if (menu_.cheats) {
            cheats_ = *menu_.cheats;
            cheats_.guard = &game_.guard();
            cheats_.read = [](ironcheats::t5::Progress &p) { return ironcheats::t5::Runtime::get().read_progress(p); };
            cheats_.write = [this](const ironcheats::t5::Progress &p, bool permanent) { return change_progress(p, permanent); };
            cheats_.tainted = [this] {
                ironcheats::t5::Runtime &r = ironcheats::t5::Runtime::get();
                return s_.memory_card && (r.used() || r.values().any_active() || game_.guard().holding());
            };
            menu_.cheats = &cheats_;
        }
#endif
    }
    ~Session() {
        if (script_.joinable()) script_.join();
    }
    int run(bool &restart);

private:
    void open_menu();
    void watch();
    void hold();
    void leave_online();
    std::string header();
    void event(const SDL_Event &e);
    void title();
    void tests();
#if T5_IRONCHEATS
    std::string change_progress(const ironcheats::t5::Progress &p, bool permanent);
    void show_cheats();
    CheatsMenu cheats_;
    Badge badge_;
#endif
    const Arguments &a_;
    Settings &s_;
    const fs::path user_;
    Input &input_;
    MenuContext menu_;
    Game game_;
    bool restart_ = false;
    std::uint64_t tested_ = 0;
    VirtualPads pads_;
    const Settings running_;  // as the game was started
    Monitor monitor_;
    Journal journal_;
    Badge net_badge_;
    Uint64 net_badge_at_ = 0;
    Second last_{};
    int unsettled_ = 1;       // summaries with a start or a pause inside
    Uint64 both_at_ = 0;      // Select and Start held together since
    SDL_JoystickID both_ = 0;
    std::thread script_;
    std::size_t paused_ = 0;
    Uint64 title_at_ = 0;
#ifdef __ANDROID__
    bool background_ = false;  // the app left the screen: the game is stopped until it comes back
    void take_window_back();
#endif
};

#if T5_IRONCHEATS
// Called with the game stopped (the menu): the guest's memory is not being run.
std::string Session::change_progress(const ironcheats::t5::Progress &p, bool permanent) {
    auto &cheats = ironcheats::t5::Runtime::get();
    ironcheats::SaveGuard &guard = game_.guard();
    if (!permanent) {
        if (!cheats.write_progress(p, false)) return "No se hizo nada: valor fuera de los límites.";
        guard.hold("cambio temporal");
        return "Hecho solo en esta sesión: lo que guarde el juego no llegará a la tarjeta.";
    }
    if (!s_.memory_card) return "Hace falta la tarjeta de memoria (Sistema y diagnóstico).";
    if (guard.holding() || cheats.used() || cheats.values().any_active())
        return "Ya se usaron trucos en esta sesión: apágalos, reinicia el juego y vuelve.";
    std::string name, error;
    if (!guard.backup(name, error)) return "No se hizo nada: " + error + ".";
    if (!cheats.write_progress(p, true)) return "No se hizo nada: valor fuera de los límites.";
    std::fprintf(stderr, "[cheats] permanent progress change after copy %s: %u G, count %u\n", name.c_str(), p.money, p.unlock_count);
    return "Hecho, con copia. Guárdalo en el juego: OPCIONES, TARJETA DE MEMORIA.";
}

// Once a second, with the monitor: what IronCheats is doing, over the game.
void Session::show_cheats() {
    if (!menu_.cheats) return;
    const ironcheats::Values &v = *cheats_.values;
    std::vector<std::string> lines;
    if (v.any_active()) {
        lines.push_back("IRONCHEATS");
        for (const int i : v.active()) {
            const ironcheats::CheatInfo &c = v.cheats()[static_cast<std::size_t>(i)];
            std::string line = menu_text(c.label, s_.language);
            if (c.kind == ironcheats::Kind::multiplier) line += " x" + ironcheats::format_value(c, v.get(i));
            lines.push_back(line);
        }
    }
    if (cheats_.tainted && cheats_.tainted()) {
        if (lines.empty()) lines.push_back("IRONCHEATS");
        lines.push_back(menu_text("NO SE GUARDA EN LA TARJETA", s_.language));
        if (const auto held = game_.guard().held()) lines.push_back(menu_text("guardados retenidos: ", s_.language) + std::to_string(held));
    }
    if (SDL_GetWindowFlags(game_.window()) & SDL_WINDOW_MINIMIZED) lines.clear();
    badge_.show(game_.window(), lines);
}
#endif

// Online the game cannot stop for one of the two: F1 shows or hides the line, and leaving takes two presses (or holding Select and Start).
void Session::leave_online() {
    if (a_.online->asked()) game_.request_quit();
    else a_.online->ask_to_leave();
}

void Session::open_menu() {
    if (a_.online) return a_.online->toggle();
    game_.set_paused(true);
    const Settings before = s_;
    monitor_.hide();
#if T5_IRONCHEATS
    badge_.hide();
#endif
    journal_.note("menú abierto");
    unsettled_ = 2;
    both_at_ = 0;
    SDL_ShowCursor();
    menu_.running = &running_;
    menu_.over = game_.window();
#ifdef __ANDROID__
    menu_.lend_window = [this](bool lend) { game_.lend_window(lend); };
#endif
    const MenuResult r = run_menu(s_, menu_);
    input_.release_keys();
    input_.apply(s_);
    game_.set_volume(s_.volume);
    game_.set_aspect(s_.aspect);
    if (s_.window != before.window || (s_.window != "window" && s_.output != before.output)) game_.set_window_mode(s_.window);
    else if (s_.window != "window") SDL_HideCursor();
    if (int w = s_.window_width, h = s_.window_height; s_.window == "window" && s_.output != before.output && output_size(s_, w, h)) SDL_SetWindowSize(game_.window(), w, h);
    SDL_RaiseWindow(game_.window());
    restart_ = r == MenuResult::restart;
    game_.set_monitor(s_.monitor != "off");
    if (r == MenuResult::play) game_.set_paused(false);
    else game_.request_quit();
}

void Session::event(const SDL_Event &e) {
    switch (e.type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: game_.request_quit(); return;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: game_.window_resized(); return;
    case SDL_EVENT_WINDOW_MINIMIZED: game_.set_hidden(true); return;
    case SDL_EVENT_WINDOW_RESTORED:
    case SDL_EVENT_WINDOW_MAXIMIZED: game_.set_hidden(false); return;
    case SDL_EVENT_WINDOW_FOCUS_LOST: input_.release_keys(); return;
#ifdef __ANDROID__
    case SDL_EVENT_DID_ENTER_BACKGROUND:
        // Nothing runs while nobody sees it: the game stops where it is (as with the menu) and IronGS lets the surface go.
        if (!background_) {
            background_ = true;
            input_.release_keys();
            game_.set_paused(true);
            game_.lend_window(true);
            journal_.note("app en segundo plano");
        }
        return;
    case SDL_EVENT_DID_ENTER_FOREGROUND:
        if (background_) {
            background_ = false;
            take_window_back();
            game_.set_paused(false);
            unsettled_ = 2;
            journal_.note("app de vuelta");
        }
        return;
#endif
    case SDL_EVENT_KEY_DOWN:
        if (e.key.repeat) return;
#ifdef __ANDROID__
        if (e.key.scancode == SDL_SCANCODE_AC_BACK) return open_menu();  // the system's Back: the game's menu
#endif
        if (e.key.scancode == SDL_SCANCODE_F1) return open_menu();
        if (a_.online && e.key.scancode == SDL_SCANCODE_ESCAPE) return leave_online();
        if (e.key.scancode == SDL_SCANCODE_F12) return game_.screenshot_next();
        if (e.key.scancode == SDL_SCANCODE_F11 || (e.key.scancode == SDL_SCANCODE_RETURN && (e.key.mod & SDL_KMOD_ALT))) {
            const bool full = (SDL_GetWindowFlags(game_.window()) & SDL_WINDOW_FULLSCREEN) != 0;
            return game_.set_window_mode(full ? "window" : s_.window == "window" ? "borderless" : s_.window);
        }
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        // A handheld has no F1, and its guide button may belong to the system: both sticks pressed, which the game does
        // not use, or Select and Start held for a second.
        if (e.gbutton.button == SDL_GAMEPAD_BUTTON_GUIDE) return open_menu();
        if (SDL_Gamepad *pad = SDL_GetGamepadFromID(e.gbutton.which)) {
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK) && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK)) return open_menu();
            if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK) && SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START) && !both_at_) both_at_ = SDL_GetTicks(), both_ = e.gbutton.which;
        }
        break;
    default: break;
    }
    input_.event(e);
}

#ifdef __ANDROID__
void Session::take_window_back() {
    android::take_surface_lost();
    if (SDL_GetPointerProperty(SDL_GetWindowProperties(game_.window()), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr)) game_.lend_window(false);
}
#endif

void Session::title() {
    if (SDL_GetTicks() - title_at_ < 1000) return;
    title_at_ = SDL_GetTicks();
    std::string text = kTitle;
    if (!game_.card_error().empty()) text += " - ¡no se puede guardar la tarjeta de memoria!";
#if T5_IRONCHEATS
    else if (menu_.cheats && (cheats_.values->any_active() || game_.guard().holding())) text += " - IronCheats activo";
#endif
    else if (s_.diagnostics) {
        char b[64];
        std::snprintf(b, sizeof b, " - %.1f Hz, máximo %.1f ms", game_.telemetry().fps(), game_.telemetry().slowest_ms());
        text += b;
    }
    SDL_SetWindowTitle(game_.window(), text.c_str());
}

void Session::tests() {
    const std::uint64_t frame = ps2::frame_count();
    if (a_.input_test)
        for (; tested_ < frame; ++tested_) test_keys(s_, input_, tested_ + 1);
    if (a_.pad_test) pads_.step(frame);
    if (!a_.pad_script.empty() && a_.pad_script != "setup" && !script_.joinable() && frame > 500) script_ = std::thread(pad_script, a_.pad_script);
    if (a_.window_test)
        for (; tested_ < frame; ++tested_) test_window(game_.window(), tested_ + 1);
    if (paused_ < a_.pauses.size() && frame >= a_.pauses[paused_]) {
        ++paused_;
        game_.set_paused(true);
        SDL_Delay(700);
        game_.set_paused(false);
    }
}

void Session::hold() {
    if (!both_at_) return;
    SDL_Gamepad *pad = SDL_GetGamepadFromID(both_);
    if (!pad || !SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK) || !SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START)) both_at_ = 0;
    else if (a_.online) {
        if (SDL_GetTicks() - both_at_ > 3000) game_.request_quit();
        else if (SDL_GetTicks() - both_at_ > 1000) a_.online->ask_to_leave();
    } else if (SDL_GetTicks() - both_at_ > 1000) open_menu();
}

std::string Session::header() {
    const std::time_t t = std::time(nullptr);
    char when[32];
    std::strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(game_.window()));
    std::string cpu = "desconocida";
#ifdef _WIN32
    char name[128] = "";
    DWORD size = sizeof name;
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", RRF_RT_REG_SZ, nullptr, name, &size) == ERROR_SUCCESS) cpu = name;
    cpu.erase(cpu.find_last_not_of(' ') + 1);
    SYSTEM_POWER_STATUS power{};
    GetSystemPowerStatus(&power);
#elif defined(__ANDROID__)
    cpu = android::device();
#else
    {
        std::ifstream info("/proc/cpuinfo");
        for (std::string line; std::getline(info, line);)
            if (line.rfind("model name", 0) == 0 && line.find(':') != std::string::npos) {
                cpu = line.substr(line.find(':') + 2);
                break;
            }
    }
#endif
    char b[640];
    std::snprintf(b, sizeof b, "%s\nCPU: %s, %d hilos\nGPU: %s\npantalla: %dx%d a %.2f Hz\najustes: vídeo %s, interna %sx, API %s, salida %s, pantalla %s, escalado %s, nitidez %s, FXAA %d, presentación %s, ISA %s, hilos %s\nen uso: %s", when, cpu.c_str(),
                  SDL_GetNumLogicalCPUCores(), game_.gpu().c_str(), m ? m->w : 0, m ? m->h : 0, m ? static_cast<double>(m->refresh_rate) : 0.0, s_.video.c_str(), s_.scale.c_str(), s_.api.c_str(), s_.output.c_str(), s_.window.c_str(), s_.upscale.c_str(),
                  s_.sharpness.c_str(), s_.fxaa, s_.present.c_str(), s_.isa.c_str(), s_.threads.c_str(), game_.describe_setup().c_str());
    std::string text = b;
#ifdef _WIN32
    text += power.ACLineStatus == 0 ? "\nalimentación: batería" : power.ACLineStatus == 1 ? "\nalimentación: corriente" : "";
#else
    const SDL_PowerState power = SDL_GetPowerInfo(nullptr, nullptr);
    text += power == SDL_POWERSTATE_ON_BATTERY ? "\nalimentación: batería" : (power == SDL_POWERSTATE_CHARGING || power == SDL_POWERSTATE_CHARGED || power == SDL_POWERSTATE_NO_BATTERY) ? "\nalimentación: corriente" : "";
#ifdef __ANDROID__
    text += "\nsistema: Android ARM64 (" + android::device() + ")";
#else
    text += "\nsistema: Linux";
#endif
#endif
    return text;
}

// Once a second: the monitor, and the journal that is always kept.
void Session::watch() {
    Second s;
    if (!game_.telemetry().take_second(s)) return;
    if (!last_.vblanks) journal_.open(user_ / "registros", header());
    last_ = s;
    const SoundStats sound = game_.sound();
    journal_.second(s, sound, game_.target_hz(), unsettled_ == 0);
    if (unsettled_) --unsettled_;
    if (s_.monitor == "off" || SDL_GetWindowFlags(game_.window()) & SDL_WINDOW_MINIMIZED) monitor_.hide();
    else monitor_.show(game_.window(), s_.monitor, s, sound, game_.describe_setup(), game_.target_hz());
#if T5_IRONCHEATS
    show_cheats();
#endif
}

int Session::run(bool &restart) {
    std::string error;
    if (!game_.prepare(error)) {
        complain("No se pudo iniciar el juego: " + error);
        return 1;
    }
    game_.set_monitor(s_.monitor != "off");
#ifdef __ANDROID__
    android::on_surface_lost([this] { game_.lend_window(true); });
#endif
    game_.start();
    while (!game_.finished()) {
        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 8)) {
            do event(e);
            while (!game_.finished() && SDL_PollEvent(&e));
        }
        input_.drive_rumble();
        hold();
#ifdef __ANDROID__
        if (!background_ && android::take_surface_lost()) {
            if (SDL_GetPointerProperty(SDL_GetWindowProperties(game_.window()), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr)) game_.lend_window(false);
            else background_ = true, game_.set_paused(true);  // no surface yet: wait for the app to come back (DID_ENTER_FOREGROUND)
        }
#endif
        if (a_.online && SDL_GetTicks() - net_badge_at_ > 250) {
            net_badge_at_ = SDL_GetTicks();
            net_badge_.show(game_.window(), SDL_GetWindowFlags(game_.window()) & SDL_WINDOW_MINIMIZED ? std::vector<std::string>{} : a_.online->badge(s_.language));
        }
        watch();
        tests();
        title();
    }
    monitor_.hide();
    net_badge_.hide();
#ifdef __ANDROID__
    android::on_surface_lost({});
#endif
#if T5_IRONCHEATS
    badge_.hide();
    {
        ironcheats::t5::Runtime &r = ironcheats::t5::Runtime::get();
        std::fprintf(stderr, "[cheats] switch %s, probe calls %llu, effects %llu, refused %llu, card saves held %llu\n", r.values().enabled() ? "on" : "off",
                     static_cast<unsigned long long>(r.calls()), static_cast<unsigned long long>(r.effects()), static_cast<unsigned long long>(r.refused()),
                     static_cast<unsigned long long>(game_.guard().held()));
    }
    if (game_.guard().held()) {
        std::fprintf(stderr, "[cheats] SaveGuard kept %llu card saves of this session off the disk (%s)\n", static_cast<unsigned long long>(game_.guard().held()), game_.guard().why().c_str());
        // Never silent: the player is told, in words, that this session's saves did not reach the card.
        if (!std::getenv("T5_NO_DIALOGS")) {
            const std::string text = menu_text("En esta sesión se usaron trucos. Guardados retenidos desde entonces: ", s_.language) + std::to_string(game_.guard().held()) +
                                     menu_text(". No han llegado a tu tarjeta de memoria, que conserva lo último que guardaste sin trucos.", s_.language);
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, kTitle, text.c_str(), game_.window());
        }
    }
#endif
    journal_.close();
    const int code = game_.join();
    if (game_.failed()) complain("No se pudo iniciar el vídeo: " + game_.error());
    else if (t5::starblade_chosen()) {
        complain("StarBlade no está en esta versión. Tekken 5 vuelve a empezar; lo guardado en la tarjeta de memoria se conserva.");
        restart_ = !std::getenv("T5_NO_DIALOGS");
    } else if (code) complain("El juego se ha detenido: " + ps2::halt_reason());
    restart = restart_;
    return code;
}

// Started from the desktop there is nowhere to write messages: they go to a file, the last run's kept beside it.
void keep_messages(const fs::path &folder) {
#ifdef _WIN32
    const HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN) return;
    std::error_code ec;
    fs::create_directories(folder, ec);
    fs::rename(folder / "sistema.log", folder / "sistema_anterior.log", ec);
    if (std::freopen((folder / "sistema.log").string().c_str(), "w", stderr)) std::setvbuf(stderr, nullptr, _IONBF, 0);
#else
    // Started from Steam or the desktop, not from a terminal: the messages go to the same file, the last run's kept beside it.
    if (isatty(STDERR_FILENO) || std::getenv("T5_LOG_TO_STDERR")) return;
    std::error_code ec;
    fs::create_directories(folder, ec);
    fs::rename(folder / "sistema.log", folder / "sistema_anterior.log", ec);
    if (std::freopen((folder / "sistema.log").string().c_str(), "w", stderr)) std::setvbuf(stderr, nullptr, _IONBF, 0);
#endif
}

#ifdef _WIN32
LONG WINAPI crashed(EXCEPTION_POINTERS *e) {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)), at = reinterpret_cast<std::uintptr_t>(e->ExceptionRecord->ExceptionAddress);
    std::fprintf(stderr, "[play] crash 0x%08lX at 0x%llX (program + 0x%llX), frame %llu\n", e->ExceptionRecord->ExceptionCode, static_cast<unsigned long long>(at), static_cast<unsigned long long>(at - base),
                 static_cast<unsigned long long>(ps2::frame_count()));
    // Whose code it was: a graphics driver's file name says at once what an address outside the program does not.
    HMODULE module = nullptr;
    wchar_t path[MAX_PATH] = L"";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(e->ExceptionRecord->ExceptionAddress), &module) &&
        GetModuleFileNameW(module, path, MAX_PATH)) {
        const wchar_t *name = wcsrchr(path, L'\\');
        std::fprintf(stderr, "[play] in %ls + 0x%llX, thread %lu\n", name ? name + 1 : path, static_cast<unsigned long long>(at - reinterpret_cast<std::uintptr_t>(module)), GetCurrentThreadId());
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#else
// The same report on Linux: signal, address, whose file it was and the frame; then the default action (core dump if allowed).
void crashed(int sig, siginfo_t *info, void *context) {
    (void)context;
    char line[512];
    Dl_info where{};
    const void *at = info ? info->si_addr : nullptr;
    const bool known = at && dladdr(at, &where) && where.dli_fname;
    const int n = std::snprintf(line, sizeof line, "[play] crash signal %d at %p (%s + 0x%llX), frame %llu\n", sig, at, known ? where.dli_fname : "?",
                                known ? static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(at) - reinterpret_cast<std::uintptr_t>(where.dli_fbase)) : 0ull,
                                static_cast<unsigned long long>(ps2::frame_count()));
    if (n > 0) [[maybe_unused]] auto w = write(STDERR_FILENO, line, static_cast<std::size_t>(n < static_cast<int>(sizeof line) ? n : static_cast<int>(sizeof line) - 1));
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}
#endif

int play(const Arguments &a, const fs::path &base, bool &restart) {
    // Each edition has its own card, settings and records: a PAL save is no use to NTSC-U, nor the other way.
#ifdef T5_EDITION_US
    const fs::path user = a.user.empty() ? base / "user" / "ntsc-u" : a.user;
#else
    const fs::path user = a.user.empty() ? base / "user" : a.user;
#endif
    std::error_code ec;
    fs::create_directories(user, ec);
    keep_messages(user / "registros");
#ifdef __ANDROID__
    g_user = user;
    std::fprintf(stderr, "[play] Tekken 5 Native Recomp %s, Android ARM64, %s\n", T5_ANDROID_VERSION, android::device().c_str());
#endif
    if (reinterpret_cast<std::uintptr_t>(&ps2::g_cpu) % 64) std::fputs("[play] the console's registers are across two cache lines: see play/layout.cpp\n", stderr);
    MenuContext menu;
    menu.settings_file = user / "tekken5.ini";
    menu.capture = a.menu_capture;
    menu.page = a.menu_page;
    Settings s;
    const LoadReport report = load(menu.settings_file, s);
    g_language = s.language;
    for (const std::string &p : report.problems) std::fprintf(stderr, "[play] %s: ignored %s\n", menu.settings_file.string().c_str(), p.c_str());
    if (!report.problems.empty()) menu.notice = "Se ignoraron " + std::to_string(report.problems.size()) + " líneas no válidas de la configuración.";
    const std::string known = s.iso;
    if (!a.iso.empty()) s.iso = a.iso;
    if (s.iso.empty()) s.iso = find_disc(base);
    std::unique_ptr<Online> online;
    if (a.online_wanted) {
        // The player's settings are only read: nothing of a match is written in them. No card, no cheats, no saved state. What both consoles
        // must have in common (language, 4:3 or 16:9, date) comes from the room, in Game::prepare(); the rest is each player's own.
        if (s.iso.empty() || !check_disc(s.iso).ok) { std::puts("@end disc"); return std::fflush(stdout), 1; }
        online = Online::lobby();
        if (!online) return 0;
        s.video = "525p";
        s.fast_boot = true;
        s.memory_card = false;
        if (online->may_repeat()) s.threads = "ee-vu-gs";  // what can go back
        ps2::g_options.rtc = online->clock();
        online->presses.swap(ps2::g_options.presses);
        online->break_at = a.net_break;
        Arguments with = a;
        with.online = online.get();
        with.load_state.clear(), with.fast_boot = -1, with.presses2.clear(), with.pauses.clear();
        menu.in_game = true;
        Input input;
        input.apply(s);
        input.open_present();
#if T5_IRONCHEATS
        ironcheats::t5::Runtime::get().values().reset();  // their file is not even read
        ironcheats::t5::Runtime::get().values().set_enabled(false);
#endif
        const int code = Session(with, s, user, input, menu).run(restart);
        restart = false;
        input.close();
        return code;
    }
#if T5_IRONCHEATS
    // IronCheats: everything off unless user/ironcheats.ini says otherwise; a bad line keeps its value off.
    const fs::path cheats_file = user / "ironcheats.ini";
    ironcheats::Values &values = ironcheats::t5::Runtime::get().values();
    for (const std::string &p : ironcheats::load(cheats_file, values).problems) std::fprintf(stderr, "[cheats] %s: ignored %s\n", cheats_file.string().c_str(), p.c_str());
    ironcheats::SaveGuard guard;  // before the game: copies and restores only
    guard.open(user / "memcard1.ps2", user / "ironcheats", [](const fs::path &p) { return check_card(p) == CardFile::good; });
    CheatsMenu cheats;
    cheats.values = &values;
    cheats.guard = &guard;
    cheats.read = [](ironcheats::t5::Progress &) { return false; };
    cheats.write = [](const ironcheats::t5::Progress &, bool) { return std::string("Disponible con el juego en marcha (F1 durante la partida)."); };
    cheats.save = [cheats_file, &values] {
        if (!ironcheats::save(cheats_file, values)) std::fprintf(stderr, "[cheats] %s not saved\n", cheats_file.string().c_str());
    };
    menu.cheats = &cheats;
#endif
    Input input;
    input.apply(s);
    input.open_present();
    menu.player = [&input](int p) { return input.describe(p); };
    menu.forward = [&input](const SDL_Event &e) { input.event(e); };
    const bool ready = !s.iso.empty() && check_disc(s.iso).ok;
    if (a.setup || !ready || !a.menu_capture.empty()) {
        std::thread script;
        if (a.pad_script == "setup") script = std::thread(pad_script, a.pad_script);
        const MenuResult r = run_menu(s, menu);
        if (script.joinable()) script.join();
        if (r != MenuResult::play) return input.close(), 0;
        input.apply(s);
    } else if (!report.existed || s.iso != known) save(menu.settings_file, s);
    menu.in_game = true;
    menu.notice.clear();
    const int code = Session(a, s, user, input, menu).run(restart);
    input.close();
    return code;
}

}

int main(int argc, char **argv) {
    if (argc == 2 && std::string(argv[1]) == "--compile-shaders") return t5::compile_shaders();
    if (argc == 2 && std::string(argv[1]) == "--caps") {  // IronAdvisor: what the graphics APIs of this machine offer
        std::puts(coregs::caps::json(coregs::caps::probe_all()).c_str());
        return std::fflush(stdout), 0;
    }
    if (argc >= 2 && std::string(argv[1]) == "--lan") return t5::play::Online::look_around();
    ps2::g_options.rtc = -1;  // the console's clock is the computer's
    Arguments a;
    if (!parse(argc, argv, a)) return usage();
    if (std::getenv("PS2_INTERP") || std::getenv("PS2_INTERP_RANGE")) {
        std::fputs("[play] PS2_INTERP is set: refused, this executable never interprets EE code\n", stderr);
        return 2;
    }
#ifdef _WIN32
    SetUnhandledExceptionFilter(crashed);
#else
    struct sigaction on_crash{};
    on_crash.sa_sigaction = crashed;
    on_crash.sa_flags = SA_SIGINFO | SA_RESETHAND;
    for (const int sig : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT}) sigaction(sig, &on_crash, nullptr);
#endif
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");  // the menu and the monitor are windows over the game
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");  // Back opens the game's menu instead of closing the app
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#endif
    SDL_SetAppMetadata(kTitle, "0.1.0-dev", "org.tekken5nativerecomp");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
        complain(std::string("SDL: ") + SDL_GetError());
        return 1;
    }
    const char *base = SDL_GetBasePath();
    bool restart = false;
#ifdef __ANDROID__
    (void)base;
    android::touch_ready(true);
    const int code = play(a, a.user.empty() ? fs::path(".") : a.user, restart);
    android::touch_ready(false);
#else
    const int code = play(a, base ? base : ".", restart);
#endif
    SDL_Quit();
    if (restart) start_again(argc, argv);
    return code;
}
