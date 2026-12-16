// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "menu.hpp"

#include "game_disc.hpp"
#include "input.hpp"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

namespace t5::play {

namespace {

constexpr int kWidth = 640, kHeight = 400, kRow = 13;

struct Item {
    std::string label, help;
    std::function<std::string()> value;
    std::function<void(int)> change;  // -1 left, +1 right
    std::function<void()> activate;
};

struct Option {
    const char *value, *text;
};

struct Shared {  // written by the file dialog and the disc reader, which run on other threads
    std::mutex m;
    std::string chosen;
    bool has_chosen = false;
    DiscCheck disc;
    std::string checked;
};

void SDLCALL on_file(void *user, const char *const *files, int) {
    if (!files || !*files) return;
    Shared &s = *static_cast<Shared *>(user);
    const std::lock_guard lock(s.m);
    s.chosen = *files;
    s.has_chosen = true;
}

const char *kPsNames[kButtons] = {"Select", "L3", "R3", "Start", "Arriba", "Derecha", "Abajo", "Izquierda", "L2", "R2", "L1", "R1", "Triángulo", "Círculo", "Cruz", "Cuadrado"};

class Menu {
public:
    Menu(Settings &s, const MenuContext &c) : s_(s), c_(c), before_(s) {}
    MenuResult run();

private:
    enum class Page { main, player1, player2 };
    void build();
    void build_main();
    void build_player(int p);
    void draw();
    void text(float x, float y, const std::string &t, SDL_Color c);
    void handle(const SDL_Event &e);
    void move(int by);
    void check_disc_again();
    void whole_disc();
    Item pick(const char *label, std::string &field, std::vector<Option> options, const char *help);
    Item toggle(const char *label, bool &field, const char *help);
    Item range(const char *label, int &field, int low, int high, int step, const char *unit, const char *help);
    void finish(MenuResult r);
    bool needs_restart() const;

    Settings &s_;
    const MenuContext &c_;
    const Settings before_;
    SDL_Window *window_ = nullptr;
    SDL_Renderer *renderer_ = nullptr;
    std::vector<Item> items_;
    Page page_ = Page::main;
    int at_ = 0, top_ = 0;
    bool done_ = false;
    MenuResult result_ = MenuResult::quit;
    Shared shared_;
    std::thread worker_;
    std::atomic<bool> working_{false};
    int bind_ = -1;          // button waiting for a new key or control
    Uint64 bind_until_ = 0;
    std::string status_;
    Sint16 stick_ = 0;
};

Item Menu::pick(const char *label, std::string &field, std::vector<Option> options, const char *help) {
    const auto index = [&field, options] {
        for (std::size_t i = 0; i < options.size(); ++i)
            if (field == options[i].value) return static_cast<int>(i);
        return 0;
    };
    const auto change = [&field, options, index](int by) {
        const int n = static_cast<int>(options.size());
        field = options[static_cast<std::size_t>((index() + by + n) % n)].value;
    };
    return {label, help, [options, index] { return std::string(options[static_cast<std::size_t>(index())].text); }, change, [change] { change(1); }};
}

Item Menu::toggle(const char *label, bool &field, const char *help) {
    const auto flip = [&field](int) { field = !field; };
    return {label, help, [&field] { return std::string(field ? "Sí" : "No"); }, flip, [flip] { flip(1); }};
}

Item Menu::range(const char *label, int &field, int low, int high, int step, const char *unit, const char *help) {
    const auto change = [&field, low, high, step](int by) { field = std::clamp(field + by * step, low, high); };
    return {label, help, [&field, unit] { return std::to_string(field) + unit; }, change, [change] { change(1); }};
}

void Menu::build() {
    items_.clear();
    if (page_ == Page::main) build_main();
    else build_player(page_ == Page::player1 ? 0 : 1);
    at_ = std::clamp(at_, 0, static_cast<int>(items_.size()) - 1);
}

void Menu::build_main() {
    items_.push_back({c_.in_game ? "VOLVER AL JUEGO" : "JUGAR", "Guarda la configuración y continúa.", nullptr, nullptr, [this] {
        const std::lock_guard lock(shared_.m);
        if (working_) status_ = "Comprobando el disco...";
        else if (!shared_.disc.ok) status_ = "Antes hay que elegir un disco compatible.";
        else finish(c_.in_game && needs_restart() ? MenuResult::restart : MenuResult::play);
    }});
    items_.push_back({"Disco (ISO)", "Intro: elegir la imagen de tu propio disco, Tekken 5 PAL. Nunca se modifica.", [this] {
        const std::string name = std::filesystem::path(s_.iso).filename().string();
        return name.empty() ? std::string("(elegir)") : name.size() > 44 ? name.substr(0, 41) + "..." : name;
    }, nullptr, [this] {
        static const SDL_DialogFileFilter filters[] = {{"Imagen de disco", "iso;bin;img"}, {"Todos", "*"}};
        SDL_ShowOpenFileDialog(on_file, &shared_, window_, filters, 2, s_.iso.empty() ? nullptr : s_.iso.c_str(), false);
    }});
    items_.push_back({"Verificar el disco entero", "Compara toda la imagen con el volcado de referencia. Tarda unos segundos.", nullptr, nullptr, [this] { whole_disc(); }});
    items_.push_back(pick("Pantalla", s_.window, {{"window", "Ventana"}, {"borderless", "Sin bordes (escritorio)"}, {"fullscreen", "Completa exclusiva"}},
                          "Completa exclusiva busca un modo del monitor múltiplo de 50 Hz. F11 cambia en el juego."));
    items_.push_back({"Tamaño de la ventana", "Solo para el modo ventana.", [this] { return std::to_string(s_.window_width) + " x " + std::to_string(s_.window_height); }, [this](int by) {
        static constexpr int kSizes[][2] = {{640, 480}, {800, 600}, {960, 720}, {1280, 720}, {1280, 960}, {1440, 1080}, {1600, 900}, {1600, 1200}, {1920, 1080}, {2560, 1440}, {2880, 2160}, {3840, 2160}};
        int i = 0;
        const int n = static_cast<int>(std::size(kSizes));
        while (i < n - 1 && kSizes[i][0] * kSizes[i][1] < s_.window_width * s_.window_height) ++i;
        i = std::clamp(i + by, 0, n - 1);
        s_.window_width = kSizes[i][0], s_.window_height = kSizes[i][1];
    }, nullptr});
    items_.push_back(range("Resolución interna", s_.scale, 1, 8, 1, "x", "Veces la de PS2 (640x448). No depende de la ventana. Se aplica al reiniciar el juego."));
    items_.push_back(pick("Formato de imagen", s_.aspect, {{"4:3", "4:3 (original)"}, {"16:9", "16:9"}, {"fill", "Llenar la ventana"}}, "Para 16:9 elige también ANCHO DE PANTALLA: PANORÁMICO en OPCIONES, AJUSTES DE PANTALLA, de Tekken 5."));
    items_.push_back(pick("Filtro de salida", s_.filter, {{"bilinear", "Bilineal"}, {"sharp", "Nítido"}, {"nearest", "Píxeles"}}, "Se aplica al reiniciar el juego."));
    items_.push_back(pick("Presentación", s_.present, {{"mailbox", "Sin cortes, sin esperas"}, {"fifo", "Con sincronía vertical"}, {"immediate", "Inmediata (con cortes)"}}, "Recomendada: sin cortes, sin esperas. Se aplica al reiniciar el juego."));
    items_.push_back(pick("Instrucciones (ISA)", s_.isa, {{"auto", "Automática"}, {"sse2", "SSE2"}, {"sse41", "SSE4.1"}, {"avx2", "AVX2"}}, "Automática elige la mejor de este procesador. Se aplica al reiniciar el juego."));
    items_.push_back(pick("Idioma de la consola", s_.language, {{"es", "Español"}, {"en", "Inglés"}, {"fr", "Francés"}, {"de", "Alemán"}, {"it", "Italiano"}}, "El juego lo lee al arrancar."));
    items_.push_back(toggle("Arranque rápido", s_.fast_boot, "Pasa StarBlade pulsando START por ti en cuanto el juego lo permite. No: arranque original."));
    items_.push_back(toggle("Tarjeta de memoria", s_.memory_card, "Tarjeta de 8 MB en la ranura 1, en la carpeta user. Se aplica al reiniciar el juego."));
    items_.push_back(range("Volumen", s_.volume, 0, 100, 5, " %", ""));
    items_.push_back(range("Colchón de audio", s_.audio_ms, 20, 200, 5, " ms", "Menos: menor retardo. Más: más margen ante tirones. Se aplica al reiniciar el juego."));
    items_.push_back(toggle("Vibración", s_.rumble, ""));
    items_.push_back(range("Zona muerta del stick", s_.deadzone, 0, 50, 1, " %", ""));
    for (int p = 0; p < 2; ++p)
        items_.push_back({p ? "Controles del jugador 2" : "Controles del jugador 1", "Intro: ver y cambiar los botones.", [this, p] { return c_.player ? c_.player(p) : std::string(); }, nullptr, [this, p] {
            page_ = p ? Page::player2 : Page::player1;
            at_ = top_ = 0;
            build();
        }});
    items_.push_back(toggle("Modo diagnóstico", s_.diagnostics, "Guarda medidas de cada fotograma en user/diag. Se aplica al reiniciar el juego."));
    items_.push_back({c_.in_game ? "SALIR DEL JUEGO" : "SALIR", "", nullptr, nullptr, [this] { finish(MenuResult::quit); }});
}

void Menu::build_player(int p) {
    Bindings &b = s_.player[static_cast<std::size_t>(p)];
    for (int i = 0; i < kButtons; ++i) {
        const auto k = static_cast<std::size_t>(i);
        items_.push_back({kPsNames[i], "Intro: cambiar. Pulsa luego la tecla o el botón del mando. Supr: quitar los dos.", [&b, k] {
            std::string key = b.key[k].empty() ? "-" : b.key[k];
            key.resize(std::max<std::size_t>(key.size(), 18), ' ');
            return key + (b.pad[k].empty() ? "-" : b.pad[k]);
        }, nullptr, [this, i] {
            bind_ = i;
            bind_until_ = SDL_GetTicks() + 6000;
        }});
    }
    items_.push_back({"Restablecer", "Vuelve a los controles de fábrica de este jugador.", nullptr, nullptr, [this, p] { s_.reset_bindings(p); }});
    items_.push_back({"Volver", "", nullptr, nullptr, [this, p] {
        page_ = Page::main;
        top_ = 0;
        build();
        for (std::size_t i = 0; i < items_.size(); ++i)
            if (items_[i].label == (p ? "Controles del jugador 2" : "Controles del jugador 1")) at_ = static_cast<int>(i);
    }});
}

bool Menu::needs_restart() const {
    return s_.iso != before_.iso || s_.scale != before_.scale || s_.filter != before_.filter || s_.present != before_.present || s_.isa != before_.isa || s_.memory_card != before_.memory_card;
}

void Menu::finish(MenuResult r) {
    if (r != MenuResult::quit && !save(c_.settings_file, s_)) {
        status_ = "No se puede guardar " + c_.settings_file.string();
        if (c_.in_game) status_ += " (se usará solo ahora)";
    }
    result_ = r;
    done_ = true;
}

void Menu::check_disc_again() {
    if (worker_.joinable()) worker_.join();
    working_ = true;
    worker_ = std::thread([this, iso = s_.iso] {
        DiscCheck check = iso.empty() ? DiscCheck{false, "Elige la imagen de tu disco de Tekken 5 PAL."} : check_disc(iso);
        const std::lock_guard lock(shared_.m);
        shared_.disc = std::move(check);
        working_ = false;
    });
}

void Menu::whole_disc() {
    if (working_ || s_.iso.empty()) return;
    if (worker_.joinable()) worker_.join();
    working_ = true;
    worker_ = std::thread([this, iso = s_.iso] {
        const DiscCheck check = check_whole_disc(iso);
        const std::lock_guard lock(shared_.m);
        shared_.disc.message = check.message;  // a different dump may still be playable: what decides is check_disc()
        working_ = false;
    });
}

void Menu::text(float x, float y, const std::string &t, SDL_Color c) {
    SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
    SDL_RenderDebugText(renderer_, x, y, t.c_str());
}

void Menu::draw() {
    constexpr SDL_Color kGold{240, 190, 70, 255}, kWhite{235, 235, 235, 255}, kGrey{150, 150, 160, 255}, kRed{235, 90, 70, 255}, kGreen{120, 210, 120, 255};
    SDL_SetRenderDrawColor(renderer_, 16, 16, 24, 255);
    SDL_RenderClear(renderer_);
    text(16, 12, page_ == Page::main ? "TEKKEN 5 NATIVE RECOMP" : page_ == Page::player1 ? "CONTROLES DEL JUGADOR 1" : "CONTROLES DEL JUGADOR 2", kGold);
    DiscCheck disc;
    {
        const std::lock_guard lock(shared_.m);
        disc = shared_.disc;
    }
    if (page_ == Page::main) text(16, 26, working_ ? "Comprobando el disco..." : disc.message.substr(0, 78), working_ ? kGrey : disc.ok ? kGreen : kRed);
    else text(184, 26, "Teclado           Mando", kGrey);
    const int rows = (kHeight - 44 - 40) / kRow;
    if (at_ < top_) top_ = at_;
    if (at_ >= top_ + rows) top_ = at_ - rows + 1;
    for (int i = top_; i < static_cast<int>(items_.size()) && i < top_ + rows; ++i) {
        const Item &item = items_[static_cast<std::size_t>(i)];
        const auto y = static_cast<float>(44 + (i - top_) * kRow);
        if (i == at_) {
            const SDL_FRect bar{8, y - 3, kWidth - 16, kRow - 1};
            SDL_SetRenderDrawColor(renderer_, 110, 24, 24, 255);
            SDL_RenderFillRect(renderer_, &bar);
        }
        text(16, y, item.label, kWhite);
        if (bind_ == i && page_ != Page::main) text(184, y, "pulsa una tecla o un botón...", kGold);
        else if (item.value) text(page_ == Page::main ? 232.f : 184.f, y, (item.change && i == at_ ? "< " : "") + item.value() + (item.change && i == at_ ? " >" : ""), i == at_ ? kGold : kGrey);
    }
    text(16, kHeight - 30, items_[static_cast<std::size_t>(at_)].help.substr(0, 78), kGrey);
    std::string note = !status_.empty() ? status_ : c_.notice;
    if (note.empty() && c_.in_game && needs_restart()) note = "Hay cambios que necesitan reiniciar el juego.";
    text(16, kHeight - 16, note.substr(0, 78), kGold);
    SDL_RenderPresent(renderer_);
}

void Menu::move(int by) {
    const int n = static_cast<int>(items_.size());
    at_ = (at_ + by + n) % n;
    status_.clear();
}

void Menu::handle(const SDL_Event &e) {
    if (c_.forward && e.type != SDL_EVENT_KEY_DOWN && e.type != SDL_EVENT_KEY_UP) c_.forward(e);
    if (e.type == SDL_EVENT_QUIT || (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && e.window.windowID == SDL_GetWindowID(window_))) {
        if (c_.in_game && e.type != SDL_EVENT_QUIT) finish(needs_restart() ? MenuResult::restart : MenuResult::play);
        else finish(MenuResult::quit);
        return;
    }
    if (bind_ >= 0) {
        Bindings &b = s_.player[page_ == Page::player2 ? 1u : 0u];
        const auto k = static_cast<std::size_t>(bind_);
        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
            if (e.key.scancode != SDL_SCANCODE_ESCAPE) {
                const char *name = SDL_GetScancodeName(e.key.scancode);
                if (name && *name && e.key.scancode != SDL_SCANCODE_F1 && e.key.scancode != SDL_SCANCODE_F11 && e.key.scancode != SDL_SCANCODE_F12) {
                    for (Bindings &other : s_.player) std::replace(other.key.begin(), other.key.end(), std::string(name), std::string());
                    b.key[k] = name;
                }
            }
            bind_ = -1;
        } else if (const std::string control = pad_control(e); !control.empty()) {
            std::replace(b.pad.begin(), b.pad.end(), control, b.pad[k]);  // the two change places: nothing is left without a button
            b.pad[k] = control;
            bind_ = -1;
        }
        return;
    }
    const auto act = [this] {
        const auto f = items_[static_cast<std::size_t>(at_)].activate;  // a copy: it may rebuild the list
        if (f) f();
    };
    const auto change = [this](int by) {
        if (const auto &f = items_[static_cast<std::size_t>(at_)].change) f(by);
    };
    const auto back = [this] {
        if (page_ != Page::main) items_.back().activate();
        else if (c_.in_game) finish(needs_restart() ? MenuResult::restart : MenuResult::play);
    };
    if (e.type == SDL_EVENT_KEY_DOWN) {
        switch (e.key.scancode) {
        case SDL_SCANCODE_UP: move(-1); break;
        case SDL_SCANCODE_DOWN: move(1); break;
        case SDL_SCANCODE_LEFT: change(-1); break;
        case SDL_SCANCODE_RIGHT: change(1); break;
        case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE:
            if (!e.key.repeat) act();
            break;
        case SDL_SCANCODE_DELETE:
            if (page_ != Page::main && at_ < kButtons) {
                Bindings &b = s_.player[page_ == Page::player2 ? 1u : 0u];
                b.key[static_cast<std::size_t>(at_)].clear();
                b.pad[static_cast<std::size_t>(at_)].clear();
            }
            break;
        case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_F1:
            if (!e.key.repeat) back();
            break;
        default: break;
        }
    } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        switch (e.gbutton.button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: move(-1); break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: move(1); break;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: change(-1); break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: change(1); break;
        case SDL_GAMEPAD_BUTTON_SOUTH: act(); break;
        case SDL_GAMEPAD_BUTTON_EAST: back(); break;
        case SDL_GAMEPAD_BUTTON_START:
            at_ = 0;
            if (page_ == Page::main) act();
            break;
        default: break;
        }
    } else if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
        const Sint16 was = stick_;
        stick_ = e.gaxis.value > 20000 ? 1 : e.gaxis.value < -20000 ? -1 : 0;
        if (stick_ && stick_ != was) move(stick_);
    } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_WHEEL) {
        if (e.type == SDL_EVENT_MOUSE_WHEEL) {
            move(e.wheel.y > 0 ? -1 : 1);
            return;
        }
        float x = 0, y = 0;
        SDL_RenderCoordinatesFromWindow(renderer_, e.button.x, e.button.y, &x, &y);
        const int row = top_ + (static_cast<int>(y) - 41) / kRow;
        if (y < 41 || row >= static_cast<int>(items_.size()) || x < 8 || x > kWidth - 8) return;
        at_ = row;
        if (e.button.button == SDL_BUTTON_LEFT) act();
        else if (e.button.button == SDL_BUTTON_RIGHT) change(-1);
    }
}

MenuResult Menu::run() {
    int scale = 2;
    if (const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay())) scale = std::clamp(std::min(mode->w * 3 / 4 / kWidth, mode->h * 3 / 4 / kHeight), 1, 6);
    if (!SDL_CreateWindowAndRenderer("Tekken 5 Native Recomp - configuración", kWidth * scale, kHeight * scale,
                                     SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (c_.in_game ? SDL_WINDOW_ALWAYS_ON_TOP : 0), &window_, &renderer_)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Tekken 5 Native Recomp", SDL_GetError(), nullptr);
        return c_.in_game ? MenuResult::play : MenuResult::quit;
    }
    SDL_SetRenderLogicalPresentation(renderer_, kWidth, kHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderVSync(renderer_, 1);
    SDL_RaiseWindow(window_);
    build();
    check_disc_again();
    if (!c_.capture.empty()) {
        worker_.join();
        draw();
        draw();
        if (SDL_Surface *picture = SDL_RenderReadPixels(renderer_, nullptr)) {
            SDL_SavePNG(picture, c_.capture.string().c_str());
            SDL_DestroySurface(picture);
        }
        finish(MenuResult::quit);
    }
    while (!done_) {
        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 50)) do handle(e);
            while (!done_ && SDL_PollEvent(&e));
        if (bind_ >= 0 && SDL_GetTicks() > bind_until_) bind_ = -1;
        {
            std::unique_lock lock(shared_.m);
            if (shared_.has_chosen && !working_) {
                s_.iso = shared_.chosen;
                shared_.has_chosen = false;
                lock.unlock();
                check_disc_again();
            }
        }
        if (!done_) draw();
    }
    if (worker_.joinable()) worker_.join();
    SDL_DestroyRenderer(renderer_);
    SDL_DestroyWindow(window_);
    return result_;
}

}

MenuResult run_menu(Settings &s, const MenuContext &context) { return Menu(s, context).run(); }

}
