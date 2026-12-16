// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// tekken5: the game in a window. Command line, configuration, window events; the game itself is in game.cpp.
#include "game.hpp"
#include "game_disc.hpp"
#include "menu.hpp"

#include "ps2/system.hpp"

#include <SDL3/SDL_main.h>

#ifdef _WIN32
#include <process.h>
#endif

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <utility>

namespace {

using namespace t5::play;
namespace fs = std::filesystem;

constexpr const char *kTitle = "Tekken 5 Native Recomp";

void complain(const std::string &text) {
    std::fprintf(stderr, "[play] %s\n", text.c_str());
    if (!std::getenv("T5_NO_DIALOGS")) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kTitle, text.c_str(), nullptr);
}

int usage() {
    std::fputs("usage: tekken5 [--iso <file>] [--user-dir <dir>] [--setup] [--fast-boot 0|1] [--diag <dir>]\n"
               "tests: [--frames <n>] [--quit-at <n>] [--press <frame>:<button>[:<frames>]]... [--press-file <file>] [--input-test] [--pad-test] [--window-test] [--shot <frame>]... [--pause <frame>]... [--stall <frame>:<ms>]\n"
               "       [--no-pace] [--mute] [--rtc <seconds since 1970>] [--mark <frame>] [--final-state] [--plain-scheduling] [--menu-capture <png>]\n", stderr);
    return 2;
}

bool parse(int argc, char **argv, Arguments &a) {
    auto &o = ps2::g_options;
    const std::pair<const char *, bool *> flags[] = {{"--setup", &a.setup}, {"--no-pace", &a.no_pace}, {"--mute", &a.mute}, {"--final-state", &a.final_state}, {"--input-test", &a.input_test}, {"--pad-test", &a.pad_test}, {"--window-test", &a.window_test}, {"--plain-scheduling", &a.plain_scheduling}};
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
        if (s == "--iso") a.iso = v;
        else if (s == "--user-dir") a.user = v;
        else if (s == "--fast-boot") a.fast_boot = number() != 0;
        else if (s == "--diag") a.diagnostics = v;
        else if (s == "--frames") o.max_frames = number();
        else if (s == "--quit-at") a.quit_at = number();
        else if (s == "--mark") a.mark = number();
        else if (s == "--shot") a.shots.push_back(number());
        else if (s == "--pause") a.pauses.push_back(number());
        else if (s == "--stall") a.stall = number(), a.stall_ms = std::strchr(v, ':') ? std::atoi(std::strchr(v, ':') + 1) : 80;
        else if (s == "--menu-capture") a.menu_capture = v;
        else if (s == "--rtc") o.rtc = std::strtoll(v, nullptr, 10);
        else if (s == "--press-file") {
            std::ifstream in(v);
            for (std::string line; std::getline(in, line);) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.empty() || line[0] == '#') continue;
                ps2::Press p;
                if (!ps2::parse_press(line, p)) return false;
                o.presses.push_back(p);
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
void start_again(int argc, char **argv) {
#ifdef _WIN32
    std::vector<std::string> quoted{'"' + std::string(argv[0]) + '"'};
    for (int i = 1; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--iso") ++i;  // the one in the configuration now
        else if (s != "--setup") quoted.push_back('"' + s + '"');
    }
    std::vector<const char *> next;
    for (const std::string &q : quoted) next.push_back(q.c_str());
    next.push_back(nullptr);
    _spawnv(_P_NOWAIT, argv[0], next.data());
#else
    (void)argc, (void)argv;
#endif
}

class Session {
public:
    Session(const Arguments &a, Settings &s, const fs::path &user, Input &input, MenuContext menu) : a_(a), s_(s), input_(input), menu_(std::move(menu)), game_(a, s, user, input) {}
    int run(bool &restart);

private:
    void open_menu();
    void event(const SDL_Event &e);
    void title();
    void tests();
    const Arguments &a_;
    Settings &s_;
    Input &input_;
    MenuContext menu_;
    Game game_;
    bool restart_ = false;
    std::uint64_t tested_ = 0;
    VirtualPads pads_;
    std::size_t paused_ = 0;
    Uint64 title_at_ = 0;
};

void Session::open_menu() {
    game_.set_paused(true);
    const Settings before = s_;
    SDL_ShowCursor();
    const MenuResult r = run_menu(s_, menu_);
    input_.release_keys();
    input_.apply(s_);
    game_.set_volume(s_.volume);
    game_.set_aspect(s_.aspect);
    if (s_.window != before.window) game_.set_window_mode(s_.window);
    else if (s_.window != "window") SDL_HideCursor();
    if (s_.window == "window" && (s_.window_width != before.window_width || s_.window_height != before.window_height)) SDL_SetWindowSize(game_.window(), s_.window_width, s_.window_height);
    SDL_RaiseWindow(game_.window());
    restart_ = r == MenuResult::restart;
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
    case SDL_EVENT_KEY_DOWN:
        if (e.key.repeat) return;
        if (e.key.scancode == SDL_SCANCODE_F1) return open_menu();
        if (e.key.scancode == SDL_SCANCODE_F12) return game_.screenshot_next();
        if (e.key.scancode == SDL_SCANCODE_F11 || (e.key.scancode == SDL_SCANCODE_RETURN && (e.key.mod & SDL_KMOD_ALT))) {
            const bool full = (SDL_GetWindowFlags(game_.window()) & SDL_WINDOW_FULLSCREEN) != 0;
            return game_.set_window_mode(full ? "window" : s_.window == "window" ? "borderless" : s_.window);
        }
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        if (e.gbutton.button == SDL_GAMEPAD_BUTTON_GUIDE) return open_menu();  // a handheld has no F1
        break;
    default: break;
    }
    input_.event(e);
}

void Session::title() {
    if (SDL_GetTicks() - title_at_ < 1000) return;
    title_at_ = SDL_GetTicks();
    std::string text = kTitle;
    if (!game_.card_error().empty()) text += " - ¡no se puede guardar la tarjeta de memoria!";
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
    if (a_.window_test)
        for (; tested_ < frame; ++tested_) test_window(game_.window(), tested_ + 1);
    if (paused_ < a_.pauses.size() && frame >= a_.pauses[paused_]) {
        ++paused_;
        game_.set_paused(true);
        SDL_Delay(700);
        game_.set_paused(false);
    }
}

int Session::run(bool &restart) {
    std::string error;
    if (!game_.prepare(error)) {
        complain("No se pudo iniciar el juego: " + error);
        return 1;
    }
    game_.start();
    while (!game_.finished()) {
        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 8)) {
            do event(e);
            while (!game_.finished() && SDL_PollEvent(&e));
        }
        input_.drive_rumble();
        tests();
        title();
    }
    const int code = game_.join();
    if (game_.failed()) complain("No se pudo iniciar el vídeo: " + game_.error());
    else if (ps2::halt_reason().find("TK5DATA4.BIN") != std::string::npos)
        complain("Devil Within e Historia Arcade son programas aparte del disco y no están en esta versión. El juego se cerrará; lo guardado en la tarjeta de memoria se conserva.");
    else if (code) complain("El juego se ha detenido: " + ps2::halt_reason());
    restart = restart_;
    return code;
}

int play(const Arguments &a, const fs::path &base, bool &restart) {
    const fs::path user = a.user.empty() ? base / "user" : a.user;
    std::error_code ec;
    fs::create_directories(user, ec);
    MenuContext menu;
    menu.settings_file = user / "tekken5.ini";
    menu.capture = a.menu_capture;
    Settings s;
    const LoadReport report = load(menu.settings_file, s);
    for (const std::string &p : report.problems) std::fprintf(stderr, "[play] %s: ignored %s\n", menu.settings_file.string().c_str(), p.c_str());
    if (!report.problems.empty()) menu.notice = "Se ignoraron " + std::to_string(report.problems.size()) + " líneas no válidas de la configuración.";
    if (!a.iso.empty()) s.iso = a.iso;
    if (s.iso.empty()) s.iso = find_disc(base);
    Input input;
    input.apply(s);
    input.open_present();
    menu.player = [&input](int p) { return input.describe(p); };
    menu.forward = [&input](const SDL_Event &e) { input.event(e); };
    const bool ready = !s.iso.empty() && check_disc(s.iso).ok;
    if (a.setup || !ready || !a.menu_capture.empty()) {
        if (run_menu(s, menu) != MenuResult::play) return input.close(), 0;
        input.apply(s);
    } else if (!report.existed) save(menu.settings_file, s);
    menu.in_game = true;
    menu.notice.clear();
    const int code = Session(a, s, user, input, menu).run(restart);
    input.close();
    return code;
}

}

int main(int argc, char **argv) {
    ps2::g_options.rtc = -1;  // the console's clock is the computer's
    Arguments a;
    if (!parse(argc, argv, a)) return usage();
    if (std::getenv("PS2_INTERP") || std::getenv("PS2_INTERP_RANGE")) {
        std::fputs("[play] PS2_INTERP is set: refused, this executable never interprets EE code\n", stderr);
        return 2;
    }
    SDL_SetAppMetadata(kTitle, "0.1.0-dev", "org.tekken5nativerecomp");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
        complain(std::string("SDL: ") + SDL_GetError());
        return 1;
    }
    const char *base = SDL_GetBasePath();
    bool restart = false;
    const int code = play(a, base ? base : ".", restart);
    SDL_Quit();
    if (restart) start_again(argc, argv);
    return code;
}
