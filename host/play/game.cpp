// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "game.hpp"
#include "menu_text.hpp"
#include "online.hpp"
#include "runtime_video.hpp"
#include "region/edition.hpp"

#include "game_disc.hpp"

#include "../audit.hpp"
#include "../irongs_observer.hpp"
#include "../modes.hpp"

#if T5_IRONCHEATS
#include "ironcheats/t5/t5_cheats.hpp"
#endif

#include "ps2/memory.hpp"
#include "ps2/rewind.hpp"
#include "ipu/ipu.hpp"
#include "ps2/system.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <avrt.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <thread>
#include <utility>
#include <vector>

namespace t5::play {

namespace fs = std::filesystem;

namespace {

using FloatMs = std::chrono::duration<float, std::milli>;

std::uint32_t aspect_of(const std::string &name) { return name == "4:3" ? 4000000u / 3u : name == "16:9" ? 16000000u / 9u : 0u; }

// What lets these threads run when they are due on any power plan, without asking for another plan: the process is
// not to be slowed down for efficiency, and its threads belong to the system's own class for games.
void schedule_as_game() {
#ifdef _WIN32
    PROCESS_POWER_THROTTLING_STATE state{};
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    if (!SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof state)) std::fprintf(stderr, "[play] power throttling unchanged: error %lu\n", GetLastError());
#endif
}

void schedule_game_thread(int thread) {
#ifdef _WIN32
    DWORD task = 0;
    if (!AvSetMmThreadCharacteristicsW(L"Games", &task)) std::fprintf(stderr, "[play] thread %d has no multimedia class: error %lu\n", thread, GetLastError());
#else
    (void)thread;
#endif
}

// This program's file, UTF-8; "" when unknown. Android: none, the game is a library inside the app's process (and IronGS
// compiles its shaders in the same process, without a helper).
std::string own_path() {
#if defined(__ANDROID__)
    const std::u8string text;
#elif defined(_WIN32)
    std::wstring name(32768, L'\0');
    name.resize(GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size())));
    const auto text = std::filesystem::path(name).u8string();
#else
    std::error_code ec;
    const auto text = std::filesystem::read_symlink("/proc/self/exe", ec).u8string();
#endif
    return std::string(text.begin(), text.end());
}

std::uint16_t guest_u16(std::uint32_t address) {
    std::uint16_t v = 0;
    std::memcpy(&v, ps2::g_ram + address, sizeof v);
    return v;
}

}

std::vector<const char *> options_set;

void set_env(const char *name, const char *value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

std::uint16_t FastBoot::step(std::uint64_t frame) {
    constexpr std::uint32_t kState = region::kLoadingState;  // StarBlade's main state
    constexpr std::uint16_t kDemo = 3;
    constexpr std::uint64_t kGiveUp = 1500;
    const std::uint16_t state = guest_u16(kState);
    if (state != last_) {
        std::fprintf(stderr, "[play] start-up: frame %llu, loading screen state %u\n", static_cast<unsigned long long>(frame), state);
        last_ = state;
    }
    if (state == kDemo) seen_ = true;
    else if (seen_) done_ = true;
    if (frame > kGiveUp) done_ = true;  // whatever happened, the player has the controls
    return seen_ && !done_ && frame % 8 < 2 ? static_cast<std::uint16_t>(1u << kStart) : std::uint16_t{0};
}

// Compiled shaders are named after their content: only the missing ones are copied. A list of variants (24-byte header, bytes 8 to
// 15 the hash of the shaders it is for) replaces one of other shaders, so an update of the game brings its own; the player's
// own list for the same shaders stays, as it knows more.
//
// Only what `api` reads: Direct3D 12 and 11 keep theirs in dx12/ and dx11/, Vulkan has its list alone. They are thousands of small
// files, each one looked at by the antivirus, and the player waits for them before there is a window: several at a time.
static void seed_shaders(const std::filesystem::path &from, const std::filesystem::path &to, const std::string &api) {
    const std::string folder = api == "d3d12" ? "dx12" : api == "d3d11" ? "dx11" : "";
    const std::filesystem::path source = from / folder, target = to / folder;
    std::error_code ec;
    if (!std::filesystem::is_directory(source, ec)) return;
    const auto shaders_of = [](const std::filesystem::path &file) {
        std::array<char, 16> head{};
        std::ifstream(file, std::ios::binary).read(head.data(), head.size());
        return head;
    };
    std::vector<std::filesystem::path> missing;
    for (std::filesystem::directory_iterator it(source, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code failed;
        if (it->is_directory(failed)) continue;
        const std::filesystem::path name = it->path().filename();
        const bool there = std::filesystem::exists(target / name, failed);
        if (!there || (name == "variants.bin" && shaders_of(it->path()) != shaders_of(target / name))) missing.push_back(name);
    }
    if (missing.empty()) return;
    std::error_code made;
    std::filesystem::create_directories(target, made);
    std::atomic<std::size_t> next{0};
    std::atomic<unsigned> copied{0};
    const auto work = [&] {
        for (std::size_t i; (i = next.fetch_add(1)) < missing.size();) {
            std::error_code failed;
            if (std::filesystem::copy_file(source / missing[i], target / missing[i], std::filesystem::copy_options::overwrite_existing, failed)) ++copied;
        }
    };
    std::vector<std::thread> others;
    for (std::size_t n = std::min<std::size_t>({std::max(1u, std::thread::hardware_concurrency()), 8, missing.size()}); n > 1; --n) others.emplace_back(work);
    work();
    for (std::thread &t : others) t.join();
    std::fprintf(stderr, "[play] shader cache: %u files from the package%s\n", copied.load(), ec ? (": " + ec.message()).c_str() : "");
}
// The package's shaders/ into the player's cache.
static void seed_package_shaders(const std::filesystem::path &user, const std::string &api) {
    if (const char *base = SDL_GetBasePath()) seed_shaders(std::filesystem::path(reinterpret_cast<const char8_t *>(base)) / "shaders", user / "shaders", api);
}

bool Game::prepare(std::string &error) {
    auto &o = ps2::g_options;
    if constexpr (!region::kPal) o.pal = false;  // until the game sets its mode
    if (!extract_boot(s_.iso, user_ / "cache", boot_, error)) return false;
    // Online the console's own width and language are the room's: the game reads both. How the picture fills the window stays this player's.
    const std::string console_width = !a_.online ? s_.aspect : a_.online->wide() ? "16:9" : "4:3";
    if (a_.online && s_.aspect != "fill") s_.aspect = console_width;
    if (!configure_video(o, video_, console_width, s_.video)) {
        error = "Unsupported aspect ratio or video mode";
        return false;
    }
    o.disc_path = s_.iso;
    requested_width_ = console_width == "16:9" ? 1 : console_width == "4:3" ? 0 : -1;
    o.frame_every = 0;
    ps2::time_vu_programs() = false;
    static constexpr std::pair<const char *, int> kLanguages[] = {{"en", 1}, {"fr", 2}, {"es", 3}, {"de", 4}, {"it", 5}};
    for (const auto &[name, code] : kLanguages)
        if (s_.language == name) o.osd_language = code;
    if (a_.online) o.osd_language = a_.online->language();
    if (s_.memory_card) {
        const fs::path card = user_ / "memcard1.ps2";
        std::string note;
#if T5_IRONCHEATS
        // A restore asked for in the menu: before anything opens the card.
        const auto whole = [](const fs::path &p) { return check_card(p) == CardFile::good; };
        if (std::string restored; !ironcheats::SaveGuard::apply_pending(card, user_ / "ironcheats", whole, restored) || !restored.empty()) {
            std::fprintf(stderr, "[cheats] %s\n", restored.c_str());
            if (!std::getenv("T5_NO_DIALOGS")) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Tekken 5 Native Recomp", menu_text(restored, s_.language).c_str(), nullptr);
        }
        guard_.open(card, user_ / "ironcheats", whole);
#endif
        const bool usable = recover_card(card, note);
        if (!note.empty()) {
            std::fprintf(stderr, "[mc] %s\n", note.c_str());
            if (!std::getenv("T5_NO_DIALOGS")) SDL_ShowSimpleMessageBox(usable ? SDL_MESSAGEBOX_INFORMATION : SDL_MESSAGEBOX_WARNING, "Tekken 5 Native Recomp", menu_text(note, s_.language).c_str(), nullptr);
        }
        if (usable) {
            o.memcard_path = card.string();
            card_.open(card);
#if T5_IRONCHEATS
            // SaveGuard: once a cheat has acted in this session, what the game saves stays off the card file.
            o.store_memcard = [this](const std::uint8_t *data, std::size_t size) {
                if (!ironcheats::t5::Runtime::get().may_store(guard_)) return true;
                return card_.store(data, size);
            };
#else
            o.store_memcard = [this](const std::uint8_t *data, std::size_t size) { return card_.store(data, size); };
#endif
        }
    }
    if (!choose_isa(s_.isa, isa_, error)) return false;
    register_translated(isa_);
#if T5_IRONCHEATS
    ironcheats::t5::Runtime::get().install();
#endif
    std::fprintf(stderr, "[play] translated code: %s\n", describe(isa_).c_str());
    std::uint32_t entry = 0;
    if (!ps2::load_elf(boot_.string(), entry)) {
        error = "cannot load " + boot_.string();
        return false;
    }
    std::vector<std::string> arguments = video_.arguments();
    // The game keeps this name in its memory. Online both consoles must be the same one, whatever the folder of each player.
    arguments.insert(arguments.begin(), a_.online ? std::string("C:\\tekken5\\") + region::kDisc.boot : boot_.string());
    install_modes();
    ps2::boot(entry, arguments);

    // IronGS takes its options from the environment; what is already there wins, for diagnosis. Its documented
    // COREGS_HW_PRESENT_FILTER, _CAS_SHARPNESS and _SHADEBOOST are read and never used by the renderer that draws.
    set_renderer_switches();
    const auto option = [](const char *name, const char *value) {
        if (!std::getenv(name)) set_env(name, value), options_set.push_back(name);
    };
    option("COREGS_PRESENT_MODE", s_.present.c_str());
    option("COREGS_HW_SCALE", s_.scale.c_str());
    if (s_.api != "auto") option("COREGS_HW_API", s_.api.c_str());  // asked by name: that one or a clear error, never another
    // IronShaderCache: the renderer's own shaders, compiled once on this machine (none of the game's content is in them).
    const std::string shaders = (user_ / "shaders").string(), profile = (user_ / "logs" / "irongs-profile.jsonl").string();
    if (!std::getenv("COREGS_HW_SHADER_CACHE")) {
        // The package's shaders/ (Direct3D 12 and 11 bytecode of the renderer's own shaders and, for each API, the list of
        // variants the game asks for: neither depends on the card) go into the player's cache, so the first fights do not wait
        // for the compiler. IronGS compiles again whatever does not match, and the folder may be deleted at any time.
        seed_package_shaders(user_, s_.api);  // automatic: Vulkan, the first it tries
    }
    option("COREGS_HW_SHADER_CACHE", shaders.c_str());
    if (const std::string self = own_path(); !self.empty()) option("COREGS_HW_SHADER_HELPER", self.c_str());
    if (s_.profile) {
        std::error_code ec;
        std::filesystem::create_directories(user_ / "logs", ec);
        option("COREGS_HW_PROFILE_FILE", profile.c_str());
    }
    if (s_.upscale != "fsr") option("COREGS_CORE2_PRESENT_FILTER", s_.upscale.c_str());  // unset: FSR 1 EASU, or Lanczos-2 when the picture shrinks
    if (s_.sharpness != "off") option("COREGS_CORE2_FSR_SHARPNESS", s_.sharpness == "soft" ? "1.5" : s_.sharpness == "medium" ? "0.8" : "0.2");  // stops: less is sharper
    if (s_.fxaa) option("COREGS_HW_POSTFX", "fxaa");

    int width = s_.window_width, height = s_.window_height;
    output_size(s_, width, height);
#ifdef __ANDROID__
    // The whole screen, always. A Vulkan window: SDL makes no EGL surface on it, so IronGS and, with the game stopped, the menu's
    // Vulkan renderer can take turns on it.
    window_ = SDL_CreateWindow("Tekken 5 Native Recomp", width, height, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_VULKAN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#else
    window_ = SDL_CreateWindow("Tekken 5 Native Recomp", width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
#endif
    if (!window_) {
        error = SDL_GetError();
        return false;
    }
#if defined(__ANDROID__)
    native_ = SDL_GetPointerProperty(SDL_GetWindowProperties(window_), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr);  // ANativeWindow*
    std::fprintf(stderr, "[play] Android window %p\n", native_);
#elif defined(_WIN32)
    native_ = SDL_GetPointerProperty(SDL_GetWindowProperties(window_), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#else
    {  // Linux: IronGS makes its Vulkan surface on the Wayland surface or the X11 window SDL made
        const SDL_PropertiesID props = SDL_GetWindowProperties(window_);
        const char *driver = SDL_GetCurrentVideoDriver();
        if (driver && std::strcmp(driver, "wayland") == 0) {
            linux_window_.system = coregs::LinuxWindow::System::wayland;
            linux_window_.display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
            linux_window_.window = reinterpret_cast<std::uintptr_t>(SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr));
        } else if (driver && std::strcmp(driver, "x11") == 0) {
            linux_window_.system = coregs::LinuxWindow::System::xlib;
            linux_window_.display = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
            linux_window_.window = static_cast<std::uint64_t>(SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
        }
        std::fprintf(stderr, "[play] video driver %s\n", driver ? driver : "?");
        if (linux_window_.display && linux_window_.window) native_ = &linux_window_;
    }
#endif
#ifndef __ANDROID__
    if (s_.window != "window") set_window_mode(s_.window);
#endif
    SDL_SyncWindow(window_);
    set_aspect(s_.aspect);
    measure_ = s_.diagnostics || !a_.diagnostics.empty();
    if (!a_.mute) {
        std::string why;
        if (!sound_.open(s_.audio_ms, s_.volume, why)) std::fprintf(stderr, "[play] no sound: %s\n", why.c_str());
        else if (a_.online) ps2::set_audio_sink([this](const std::int16_t *samples, std::size_t frames) {  // a repeated frame has already been heard
            if (first_output_.load() != UINT64_MAX && !a_.online->repeating()) sound_.push(samples, frames);
        });
        else ps2::set_audio_sink([this](const std::int16_t *samples, std::size_t frames) {
            if (first_output_.load() != UINT64_MAX) sound_.push(samples, frames);
        });
    }
    booted_ = a_.fast_boot < 0 ? !s_.fast_boot : a_.fast_boot == 0;
    if (!a_.load_state.empty()) booted_ = movie_ready_ = true;  // past the start-up and its film
    if (booted_) first_output_ = 0;
    return true;
}

void Game::start() {
    if (!a_.plain_scheduling) schedule_as_game();
    telemetry_.start(measure_);
    if (!a_.memory_log.empty() && !(memory_ = std::make_unique<MemoryLog>())->start(a_.memory_log)) std::fprintf(stderr, "[play] cannot write %s\n", a_.memory_log.string().c_str()), memory_.reset();
    RunOptions run;
    parse_threads(s_.threads, run.threads);
    run.mark = a_.mark;
    if (!a_.plain_scheduling) run.on_thread = schedule_game_thread;
    run.on_gs_idle = [this] {
        if (renderer_now_) service_window(*renderer_now_);
    };
    runner_ = std::make_unique<Runner>(run);
    ps2::g_options.on_vblank = [this] { vblank(); };
    began_ = Clock::now();
    gs_ = std::thread([this] { gs_thread(); });
}

void forget_renderer_options() {
    for (const char *name : options_set)
#ifdef _WIN32
        _putenv_s(name, "");
#else
        unsetenv(name);
#endif
    options_set.clear();
}

std::string Game::describe_setup() const {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    const int lines = s_.video == "pal50" ? 512 : 448;
    const double scale = scale_value(s_.scale);
    return describe(isa_) + "\n" + s_.scale + "x " + std::to_string(static_cast<int>(640 * scale)) + "x" + std::to_string(static_cast<int>(lines * scale)) + " a " + std::to_string(w) + "x" + std::to_string(h) + " " + s_.video;
}

std::string Game::gpu() {
    const std::lock_guard lock(m_);
    return device_;
}

// A monitor mode that is a multiple of the game's rate shows every picture for the same time: 50, 100, 150 or 200 Hz
// for 50 Hz, 60 or 120 for 60 Hz. The desktop's own mode is kept when it already is one of the right size.
void Game::set_window_mode(const std::string &mode) {
    if (mode == "window") {
        SDL_SetWindowFullscreen(window_, false);
        SDL_ShowCursor();
        return;
    }
    const SDL_DisplayID display = SDL_GetDisplayForWindow(window_);
    const SDL_DisplayMode *desktop = SDL_GetDesktopDisplayMode(display), *best = nullptr;
    const auto steady = [rate = s_.video == "pal50" ? 50.0f : 60.0f](const SDL_DisplayMode *x) {
        const float times = x->refresh_rate / rate;
        return times > 0.99f && SDL_fabsf(times - SDL_roundf(times)) < 0.004f;
    };
    int count = 0;
    SDL_DisplayMode **modes = mode == "fullscreen" ? SDL_GetFullscreenDisplayModes(display, &count) : nullptr;
    const auto look = [&](int w, int h) {
        for (int i = 0; modes && i < count; ++i) {
            const SDL_DisplayMode *m = modes[i];
            if (m->w != w || m->h != h) continue;
            if (!best || (steady(m) && !steady(best)) || (steady(m) == steady(best) && m->refresh_rate > best->refresh_rate)) best = m;
        }
    };
    int w = 0, h = 0;
    if (desktop && output_size(s_, w, h)) {
        look(w, h);
        if (!best && modes) std::fprintf(stderr, "[play] this screen has no %dx%d mode: its own size is used\n", w, h);
    }
    if (!best && desktop) look(desktop->w, desktop->h);
    if (best && best->w == desktop->w && best->h == desktop->h && (steady(desktop) || !steady(best))) best = nullptr;  // nothing to gain from a change
    SDL_SetWindowFullscreenMode(window_, best);  // null: the desktop as it is, without borders
    SDL_SetWindowFullscreen(window_, true);
    SDL_HideCursor();
    if (best) std::fprintf(stderr, "[play] exclusive mode %dx%d at %.2f Hz\n", best->w, best->h, static_cast<double>(best->refresh_rate));
    SDL_free(modes);
}

void Game::set_aspect(const std::string &name) {
    aspect_ = aspect_of(name);
    aspect_changed_ = true;
}

void Game::window_resized() {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    if (w > 0 && h > 0) size_ = static_cast<std::uint64_t>(w) << 32 | static_cast<std::uint32_t>(h);
}

void Game::set_paused(bool on) {
    std::unique_lock lock(m_);
    paused_ = on;
    wake_.notify_all();
    if (on) wake_.wait_for(lock, std::chrono::seconds(2), [this] { return waiting_ || finished_; });
}

void Game::request_quit() {
    quit_ = true;
    set_paused(false);
}

std::string Game::error() {
    const std::lock_guard lock(m_);
    return error_;
}

void Game::fail(const std::string &why) {
    const std::lock_guard lock(m_);
    error_ = why;
    failed_ = true;
    finished_ = true;
}

void Game::gs_thread() {
    coregs::Renderer renderer;
    std::string error;
    coregs::Options options;
    try {
        options = coregs::parse_options([](const char *name) { return std::getenv(name); });
    } catch (const coregs::OptionError &e) {
        return fail(e.what());
    }
    if (!renderer.init(options, error)) return fail("IronGS: " + error);
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    if (!native_) return fail("IronGS: no native window");
    if (!renderer.attach_window(native_, static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), error)) return fail("IronGS: " + error);
    {
        const std::lock_guard lock(m_);
        device_ = renderer.device_report().device_name;
    }
    // Automatic and Vulkan was not possible here: the shaders of the one in use, for the next start.
    if (s_.api == "auto" && !std::getenv("COREGS_HW_API") && renderer.device_report().api != "vulkan") seed_package_shaders(user_, renderer.device_report().api);
    std::fprintf(stderr, "[play] IronGS on %s, scale %u, %s, window %dx%d\n", device_.c_str(), options.scale, std::getenv("COREGS_PRESENT_MODE"), w, h);
    renderer_now_ = &renderer;
    {
        IronGsObserver observer(renderer);
        observer.set_after_vblank([&](std::uint64_t frame, coregs::PresentPhase phase) { show(renderer, frame, phase); });
        ps2::gs::set_observer(&observer, true);
        if (!a_.load_state.empty() && !ps2::load_state(a_.load_state)) {
            ps2::gs::set_observer(nullptr, false);
            return fail("cannot load the state");
        }
        runner_->run();
        ps2::gs::set_observer(nullptr, false);
    }
    const coregs::Stats st = renderer.stats();
    const auto u = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
    std::fprintf(stderr, "[play] presents %llu: shown %llu, not shown %llu, failed %llu, black %llu, held %llu, dropped %llu, swapchains %llu, path %s\n", u(st.presents), u(st.presents_shown),
                 u(st.presents_not_shown), u(st.presents_failed), u(st.black_presents), u(st.held_presents), u(st.dropped_frames), u(st.swapchain_recreations), st.present_path);
    renderer_now_ = nullptr;
    renderer.wait_idle();
    if (renderer.has_window()) renderer.detach_window();
    {
        const std::lock_guard lock(m_);
        finished_ = true;
    }
    wake_.notify_all();
}

void Game::lend_window(bool lend) {
    std::unique_lock lock(m_);
    if (finished_ || lent_ == lend) return;
    lend_request_ = lend ? 1 : 2;
    wake_.notify_all();
    ps2::wake_render_thread();  // the GS thread may be waiting for work
    wake_.wait_for(lock, std::chrono::seconds(3), [this, lend] { return lent_ == lend || finished_; });
    if (lent_ != lend) std::fprintf(stderr, "[play] the GS thread did not %s the window in time\n", lend ? "let go" : "take back");
}

void Game::service_window(coregs::Renderer &r) {
    const int want = lend_request_.exchange(0);
    if (!want) return;
    std::string error;
    if (want == 1) {
        r.wait_idle();
        if (r.has_window()) r.detach_window();
    } else {
        void *native = native_;
#ifdef __ANDROID__
        native = SDL_GetPointerProperty(SDL_GetWindowProperties(window_), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, nullptr);  // a new surface after the app came back
        native_ = native;
#endif
        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window_, &w, &h);
        if (!native || !r.attach_window(native, static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), error))
            std::fprintf(stderr, "[play] IronGS could not take the window back: %s\n", native ? error.c_str() : "no surface");
        else r.set_display_aspect(true, aspect_);
    }
    {
        const std::lock_guard lock(m_);
        lent_ = want == 1;
        lent_now_ = lent_;
    }
    wake_.notify_all();
}

// GS thread, after the drawing of each VBlank.
void Game::show(coregs::Renderer &r, std::uint64_t frame, coregs::PresentPhase phase) {
    if (a_.online && !a_.online->first_time(frame)) return;
    if (memory_ && frame % 32 == 0) {
        const coregs::RenderCounters c = r.render_counters();
        memory_->renderer({frame, c.textures_cached, c.gpu_scaled_image_bytes, c.gpu_chunks, c.gpu_submissions, c.gpu_upload_bytes, c.textures, c.scaled_refreshes});
    }
    service_window(r);
    if (lent_now_) {  // the menu or the system has the window
        shown_ = {};
        return;
    }
    if (const std::uint64_t size = size_.exchange(0)) r.resize_window(static_cast<std::uint32_t>(size >> 32), static_cast<std::uint32_t>(size));
    if (aspect_changed_.exchange(false)) r.set_display_aspect(true, aspect_);
    if (shot_.exchange(false) || std::find(a_.shots.begin(), a_.shots.end(), frame) != a_.shots.end()) screenshot(r, frame, phase);
    if (!visible_frame(frame, first_output_.load()) || hidden_) {                     // nothing to see yet, or nobody looking
        shown_ = {};
        return;
    }
    if (a_.stall && frame == a_.stall) std::this_thread::sleep_for(std::chrono::milliseconds(a_.stall_ms));
    const auto from = Clock::now();
    r.present(phase);
    const auto now = Clock::now();
    if (a_.online && a_.online->rolling()) {
        double card = 0;
        if (frame % 60 == 0) {
            const coregs::RenderCounters c = r.render_counters();
            if (card_frame_ && c.gpu_busy_ns > card_ns_) card = static_cast<double>(c.gpu_busy_ns - card_ns_) / 1e6 / static_cast<double>(frame - card_frame_);
            card_ns_ = c.gpu_busy_ns, card_frame_ = frame;
        }
        a_.online->shown(frame, card);
    }
    if (shown_ != Clock::time_point{} && frame > a_.mark) {
        DrawSample s;
        s.frame = static_cast<std::uint32_t>(frame);
        s.present_ms = FloatMs(now - from).count();
        s.latency_ms = FloatMs(now.time_since_epoch() - Clock::duration(stamp_[frame % kStamps].load(std::memory_order_acquire))).count();
        s.interval_ms = FloatMs(now - shown_).count();
        telemetry_.draw(s);
    }
    shown_ = now;
}

void Game::screenshot(coregs::Renderer &r, std::uint64_t frame, coregs::PresentPhase phase) {
    coregs::ScanoutRequest q;
    q.phase = phase;
    if (!r.scanout(q) || !q.width || !q.height) return;
    for (std::uint32_t &p : q.pixels) p |= 0xFF000000u;
    const fs::path dir = user_ / "capturas";
    std::error_code ec;
    fs::create_directories(dir, ec);
    char name[64];
    if (!a_.shots.empty()) std::snprintf(name, sizeof name, "frame_%05llu.png", static_cast<unsigned long long>(frame));
    else {
        const std::time_t t = std::time(nullptr);
        std::strftime(name, sizeof name, "tekken5_%Y%m%d_%H%M%S.png", std::localtime(&t));
    }
    // Packing the PNG takes several frames of time: not on this thread.
    if (shots_.joinable()) shots_.join();
    shots_ = std::thread([file = (dir / name).string(), q = std::move(q)]() mutable {
        SDL_Surface *surface = SDL_CreateSurfaceFrom(static_cast<int>(q.width), static_cast<int>(q.height), SDL_PIXELFORMAT_RGBA32, q.pixels.data(), static_cast<int>(q.width * 4));
        if (surface && SDL_SavePNG(surface, file.c_str())) std::fprintf(stderr, "[play] %s (%ux%u)\n", file.c_str(), q.width, q.height);
        SDL_DestroySurface(surface);
    });
}

void Game::give_input() {
    for (int p = 0; p < 2; ++p) {
        PadState s = input_.take(p);
        input_.set_rumble(p, ps2::pad_rumble(p));
        if (p == 0 && !ps2::g_options.presses.empty()) continue;  // a test's own button presses
        if (p == 1 && !a_.presses2.empty()) {
            s = {};
            s.connected = true;
            for (const ps2::Press &x : a_.presses2) if (const auto f = ps2::frame_count(); f >= x.frame && f < x.frame + x.frames) s.buttons |= x.buttons;
        }
        if (std::strcmp(mode_running(), "DW.BIN") == 0) s.keys_on_stick();
        ps2::set_pad_connected(p, s.connected);
        ps2::set_pad_buttons(s.buttons, p);
        for (int i = 0; i < 4; ++i) ps2::set_pad_axis(i, s.axes[static_cast<std::size_t>(i)], p);
        for (int i = 0; i < kButtons; ++i) {
            const std::uint8_t force = s.pressure[static_cast<std::size_t>(i)];
            ps2::set_pad_pressure(i, force ? force : std::uint8_t{255}, p);
        }
    }
}

// true: this VBlank is the first one of the game after its loading screen.
bool Game::boot_step(std::uint64_t frame) {
    const std::uint16_t buttons = fast_.step(frame);
    ps2::set_pad_buttons(fast_.done() ? std::uint16_t{0} : buttons);
    if (!fast_.done()) return false;
    boot_frame_ = frame;
    booted_ = true;  // publish boot_frame_ to the GS worker
    boot_ms_ = std::chrono::duration<double, std::milli>(Clock::now() - began_).count();
    std::fprintf(stderr, "[play] start-up done at frame %llu after %.2f s\n", static_cast<unsigned long long>(frame), boot_ms_ / 1000);
    return true;
}

// IPU_CTRL and IPU_BP reads do not consume the bitstream.
// After setup, require a populated input FIFO and consumed bits in a picture.
// Publish one common lower bound for PCM and the asynchronous GS queue.
void Game::observe_movie(std::uint64_t frame) {
    const auto ctrl = ps2::ipu::read32(0x10002010);
    const auto bp = ps2::ipu::read32(0x10002020);
    if (ctrl == 0x00800000 && !bp) movie_setup_ = true;
    if (!movie_setup_ || !(ctrl & 0x07000000) || !(ctrl & 15) || !(bp & 0x7f)) return;
    movie_ready_ = true;
    if (requested_width_ >= 0) {
        const auto result = sync_native_aspect(ps2::g_ram, ps2::kRamSize, requested_width_ != 0);
        std::fprintf(stderr, "[display] width %d -> %d (-1 means unsupported layout)\n", result, requested_width_);
    }
    if (first_output_ != 0 && !a_.online) first_output_ = frame;
    std::fprintf(stderr, "[display] movie %llu ctrl=%x bp=%x\n", static_cast<unsigned long long>(frame), ctrl, bp);
}

// Online, before the match: the way to the selection, as fast as this computer can and with nothing to see. true: go on.
bool Game::online_vblank(std::uint64_t frame) {
    if (!a_.online->prepare(frame)) return false;
    if (a_.online->playing()) first_output_ = frame;  // now there is something to see and to hear
    return true;
}

// Between two frames, with IronNet Rollback.
void Game::online_turn() {
    const bool fresh = !a_.online->repeating();
    if (!a_.online->turn(quit_)) {
        quit_ = true;
        sound_.pause(true);
        ps2::halt("window closed");
    } else if (fresh) follow_the_other();
}

// Whoever waits is ahead: a quarter of the wait goes into its clock, so that two computers whose frames begin at bad moments for
// each other are in step again in a few frames, and a single late packet hardly moves it.
void Game::follow_the_other() {
    if (const double w = a_.online->waited(); w > 0.3 && w < 100) due_ += std::chrono::nanoseconds(static_cast<std::int64_t>(w * 0.25e6));
}

bool Game::wait_while_paused() {
    std::unique_lock lock(m_);
    if (!paused_) return false;
    sound_.pause(true);
    waiting_ = true;
    wake_.notify_all();
    wake_.wait(lock, [this] { return !paused_; });
    waiting_ = false;
    sound_.pause(false);
    return true;
}

// Emulation thread: the only place where the host touches the guest, at a point fixed in guest time.
void Game::vblank() {
    if (a_.online && a_.online->rolling()) {
        if (a_.online->repeating()) return;
        a_.online->ended();
    }
    const std::uint64_t frame = ps2::frame_count();
    const auto arrived = Clock::now();
    video_.step(frame);
    // A missed movie must never expose the loader. Use the existing orderly
    // shutdown path (including card flush). This deadline cannot open output.
    if (!quit_ && !movie_ready_) {
        if (booted_) observe_movie(frame);
        if (first_output_ == UINT64_MAX) {
            movie_wait_seconds_ += 1.0 / (ps2::g_options.pal ? 50.0 : 60.0);
            if (movie_wait_seconds_ >= 45.0) {
                std::lock_guard lock(m_);
                error_ = "No se detectó la introducción. Se ha cerrado la sesión sin mostrar la carga. "
                         "Reinicia con --setup y revisa el disco y la tarjeta. Desactiva el arranque rápido "
                         "solo si quieres ver la carga original.";
                std::fprintf(stderr, "[display] %s\n", error_.c_str());
                failed_ = true;
                quit_ = true;
            }
        }
    }
    hz_ = ps2::g_options.pal ? 50 : 60;
    bool fresh = false;  // the count of time starts again here
    if (!booted_) fresh = boot_step(frame);
    else if (!a_.online) give_input();
    const bool hurry = a_.no_pace || (a_.online && !a_.online->playing());
    if (a_.online && !quit_ && !a_.online->playing() && booted_) {
        if (!online_vblank(frame)) quit_ = true;
        fresh = a_.online->playing();
        if (a_.online->rolling()) ps2::rewind::at_frame = [this] { online_turn(); };
    }
    runner_->count_vblank();
    if (!a_.rams.empty() && std::find(a_.rams.begin(), a_.rams.end(), frame) != a_.rams.end())
        std::ofstream(user_ / ("ram_" + std::to_string(frame) + ".bin"), std::ios::binary).write(reinterpret_cast<const char *>(ps2::g_ram), ps2::kRamSize);
    stamp_[frame % kStamps].store(arrived.time_since_epoch().count(), std::memory_order_release);  // until it is released
    if (s_.threads != "1") backlog_.seen(ps2::post_present(hurry ? Backlog::kUsual : backlog_.most()));
    if (quit_ || (a_.quit_at && frame >= a_.quit_at)) {
        if (a_.online) a_.online->leave();
        // A game being saved is finished first: a second without writing, five at most. Then the card goes to disk.
        if (!ps2::memcard_dirty() || ++closing_ > 250) {
            if (ps2::memcard_dirty()) ps2::flush_memcard();
            sound_.pause(true);
            ps2::halt("window closed");
        }
        return;
    }
    if (!a_.online && wait_while_paused()) fresh = true;
    if (!booted_) return;

    // The guest's clock: 50 VBlanks a second in PAL, 60 once the game itself has set its 60 Hz mode. A late VBlank
    // does not move the next one, so the mean speed is exact; after a stop of 100 ms the count starts again.
    float late = 0;
    if (fresh || due_ == Clock::time_point{}) due_ = Clock::now();
    else if (!hurry) {
        due_ += std::chrono::nanoseconds(ps2::g_options.pal ? 20000000 : 16666667);
        if (a_.online) due_ += std::chrono::nanoseconds(static_cast<std::int64_t>(a_.online->ahead() * 1e6));
        const auto now = Clock::now();
        if (now > due_) {
            late = FloatMs(now - due_).count();
            if (late > 100) due_ = now;
        } else sleep_until(due_);
    }
    if (a_.online && a_.online->playing()) {
        const PadState mine = input_.take(0);
        input_.set_rumble(0, ps2::pad_rumble(a_.online->player()));
        if (a_.online->rolling()) a_.online->hand(mine);
        else if (!a_.online->step(mine, quit_)) {
            quit_ = true;
            sound_.pause(true);
            ps2::halt("window closed");
            return;
        }
        else follow_the_other();
    }
    const auto released = Clock::now();
    stamp_[frame % kStamps].store(released.time_since_epoch().count(), std::memory_order_release);
    if (!fresh && released_ != Clock::time_point{} && frame > a_.mark) measure(frame, arrived, released, late);
    released_ = released;
}

void Game::measure(std::uint64_t frame, Clock::time_point arrived, Clock::time_point released, float late) {
    FrameSample f;
    f.frame = static_cast<std::uint32_t>(frame);
    f.release_ms = FloatMs(released - released_).count();
    f.work_ms = FloatMs(arrived - released_).count();
    f.late_ms = late;
    if (measure_ || watched_ || frame % 50 == 0) f.mhz = core_mhz();
    {
        f.audio_ms = static_cast<float>(sound_.stats().queue_ms);
        for (int i = 0; i < 3; ++i) {
            const double now = Runner::cpu_ms(i);
            double &last = cpu_[static_cast<std::size_t>(i)];
            f.cpu[static_cast<std::size_t>(i)] = static_cast<float>(last > 0 ? now - last : 0);
            last = now;
        }
        if (!measure_) return telemetry_.frame(f);
        const double iop = ps2::subsystem_ms(ps2::Subsystem::iop), spu2 = ps2::subsystem_ms(ps2::Subsystem::spu2);
        f.iop_ms = static_cast<float>(iop_ms_ > 0 ? iop - iop_ms_ : 0), f.spu2_ms = static_cast<float>(spu2_ms_ > 0 ? spu2 - spu2_ms_ : 0);
        iop_ms_ = iop, spu2_ms_ = spu2;
    }
    telemetry_.frame(f);
}

int Game::join() {
    if (gs_.joinable()) gs_.join();
    if (shots_.joinable()) shots_.join();
    ps2::set_audio_sink(nullptr);
    ps2::rewind::at_frame = nullptr;
    const SoundStats sound = sound_.stats();
    sound_.close();
    card_.close();
    telemetry_.stop();
    memory_.reset();
    if (a_.final_state) std::fprintf(stderr, "[t5] final state %s\n", state_line().c_str());
    const auto u = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
    std::fprintf(stderr, "[play] %s; %llu frames, %llu late VBlanks; sound: %.2f s made, %llu underruns, %llu overruns, rate %.4f..%.4f; card stored %llu times\n", ps2::halt_reason().c_str(), u(ps2::frame_count()),
                 u(telemetry_.late()), static_cast<double>(sound.produced) / 48000, u(sound.underruns), u(sound.overruns), sound.ratio_min, sound.ratio_max, u(card_.written()));
    if (measure_ && !failed_) {
        const std::string measures = "  \"api\": \"" + s_.api + "\",\n";
        char stamp[32];
        const std::time_t t = std::time(nullptr);
        std::strftime(stamp, sizeof stamp, "%Y%m%d_%H%M%S", std::localtime(&t));
        const fs::path dir = a_.diagnostics.empty() ? user_ / "diag" / stamp : a_.diagnostics;
        std::vector<float> input;
        input_.take_latency(input);
        const std::string info = measures + "  \"isa\": \"" + describe(isa_) + "\",\n  \"threads\": \"" + s_.threads + "\",\n  \"gpu\": \"" + device_ + "\",\n  \"scale\": " + std::getenv("COREGS_HW_SCALE") +
                                 ",\n  \"present\": \"" + std::getenv("COREGS_PRESENT_MODE") + "\",\n  \"pal50\": " + (ps2::g_options.pal ? "true" : "false") + ",\n  \"fast_boot_frame\": " + std::to_string(boot_frame_) +
                                 ",\n  \"fast_boot_ms\": " + std::to_string(boot_ms_) + ",\n";
        std::string text;
        if (!telemetry_.write(dir, info, sound, input, text)) std::fprintf(stderr, "[play] cannot write all of %s\n", dir.string().c_str());
        std::fputs(text.c_str(), stderr);
    }
    if (window_) SDL_DestroyWindow(window_);
    window_ = nullptr;
    const std::string &why = ps2::halt_reason();
    return !failed_ && (why == "window closed" || why == "frame limit reached") ? 0 : 3;
}

}
