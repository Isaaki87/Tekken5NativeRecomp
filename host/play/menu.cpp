// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "region/edition.hpp"
#include "menu.hpp"

#include "game_disc.hpp"
#include "input.hpp"
#include "menu_text.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <iterator>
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
    enum class Page { main, image, sound, system, files, player1, player2, cheats, cheats_confirm, cheats_restore };
    void build();
    void build_main();
    void build_image();
    void build_sound();
    void build_system();
    void build_files();
    void open(Page page, int at);
    void add_page(const char *label, const char *help, Page page);
    void add_back();
    void hold(int by);
    bool binding_page() const { return page_ == Page::player1 || page_ == Page::player2; }
    void build_player(int p);
#if T5_IRONCHEATS
    void build_cheats();
    void build_cheats_confirm();
    void build_cheats_restore();
    void cheat_items(int index);
    std::uint32_t money_ = 0, money_read_ = 0, count_read_ = 0;  // the progress as read when the page opened
    bool progress_ = false;                                       // the game is running: progress can be read and changed
    bool unlock_ = true;                                          // the confirmation page's choices
    std::string restore_;                                         // the copy chosen to restore
#endif
    void draw();
    void text(float x, float y, const std::string &t, SDL_Color c);
    std::string tr(const std::string &t) const { return menu_text(t, s_.language); }
    void handle(const SDL_Event &e);
    void move(int by);
    void check_disc_again();
    void whole_disc();
    Item pick(const char *label, std::string &field, std::vector<Option> options, const char *help);
    Item toggle(const char *label, bool &field, const char *help);
    Item range(const char *label, int &field, int low, int high, int step, const char *unit, const char *help);
    void finish(MenuResult r);
    bool restart_needed() const;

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
    std::filesystem::path folder_;
    int from_ = 0;           // the line of the main page this one was opened from
    int held_ = 0;           // up or down kept pressed on a controller
    Uint64 held_at_ = 0;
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
    switch (page_) {
    case Page::main: build_main(); break;
    case Page::image: build_image(); break;
    case Page::sound: build_sound(); break;
    case Page::system: build_system(); break;
    case Page::files: build_files(); break;
    case Page::player1: build_player(0); break;
    case Page::player2: build_player(1); break;
#if T5_IRONCHEATS
    case Page::cheats: build_cheats(); break;
    case Page::cheats_confirm: build_cheats_confirm(); break;
    case Page::cheats_restore: build_cheats_restore(); break;
#else
    default: break;
#endif
    }
    at_ = std::clamp(at_, 0, static_cast<int>(items_.size()) - 1);
}

void Menu::open(Page page, int at) {
    page_ = page;
    at_ = at, top_ = 0;
    status_.clear();
    build();
}

void Menu::add_page(const char *label, const char *help, Page page) {
    const int from = static_cast<int>(items_.size());
    items_.push_back({label, help, [] { return std::string("..."); }, nullptr, [this, page, from] {
        from_ = from;
        open(page, 0);
    }});
}

void Menu::add_back() {
    items_.push_back({"Volver", "", nullptr, nullptr, [this] { open(Page::main, from_); }});
}

void Menu::build_main() {
    items_.push_back({c_.in_game ? "VOLVER AL JUEGO" : "JUGAR", c_.in_game ? "Guarda la configuración y sigue la partida." : "Guarda la configuración y empieza.", nullptr, nullptr, [this] {
        const std::lock_guard lock(shared_.m);
        if (c_.in_game) finish(MenuResult::play);
        else if (working_) status_ = "Comprobando el disco...";
        else if (!shared_.disc.ok) status_ = "Antes hay que elegir un disco compatible.";
        else finish(MenuResult::play);
    }});
    if (c_.in_game) items_.push_back({"REINICIAR EL JUEGO", "Aplica los cambios pendientes. Se pierde la partida en curso; lo guardado en la tarjeta no.", [this] {
        return std::string(restart_needed() ? "hay cambios pendientes" : "");
    }, nullptr, [this] {
        const std::lock_guard lock(shared_.m);
        if (working_ || !shared_.disc.ok) status_ = "El disco elegido no es válido.";
        else finish(MenuResult::restart);
    }});
    const int files_from = static_cast<int>(items_.size());
    items_.push_back({"Disco (ISO)", "Elegir la imagen de tu propio disco, " T5_EDITION_NAME ". Nunca se modifica.", [this] {
        const std::string name = std::filesystem::path(s_.iso).filename().string();
        return name.empty() ? std::string("(elegir)") : name.size() > 44 ? name.substr(0, 41) + "..." : name;
    }, nullptr, [this, files_from] {
        from_ = files_from;
        std::error_code ec;
        folder_ = s_.iso.empty() ? std::filesystem::absolute(c_.settings_file, ec).parent_path().parent_path() : std::filesystem::absolute(s_.iso, ec).parent_path();
        if (!std::filesystem::is_directory(folder_, ec)) folder_ = std::filesystem::current_path(ec);
        open(Page::files, 0);
    }});
    const auto turn = [this](int by) {
        const int n = static_cast<int>(kProfiles.size()), now = profile_of(s_);
        apply_profile(s_, kProfiles[static_cast<std::size_t>(now < 0 ? (by > 0 ? 0 : n - 1) : (now + by + n) % n)]);
    };
    items_.push_back({"Perfil gráfico", "Ahorro: x1 a 720p. Equilibrado: x2 a 1080p. Calidad: x3 a 1080p con nitidez. Puntos de partida.", [this] {
        const int p = profile_of(s_);
        return std::string(p < 0 ? "Personalizado" : kProfiles[static_cast<std::size_t>(p)].text);
    }, turn, [turn] { turn(1); }});
#ifdef T5_EDITION_US
    items_.push_back(pick("Modo de vídeo", s_.video, {{"525p", "Progresivo 525p, 60 Hz"}, {"ntsc", "NTSC 60 Hz (original)"}}, "Los dos son del propio Tekken 5. Necesita reiniciar el juego."));
#else
    items_.push_back(pick("Modo de vídeo", s_.video, {{"525p", "Progresivo 525p, 60 Hz"}, {"pal60", "PAL 60 Hz"}, {"pal50", "PAL 50 Hz (original)"}}, "Los tres son del propio Tekken 5. No existe progresivo a 50 Hz. Necesita reiniciar el juego."));
#endif
    add_page("Imagen y pantalla", "Pantalla completa, resoluciones, escalado, nitidez y formato.", Page::image);
    add_page("Sonido y mando", "Volumen, vibración y zona muerta.", Page::sound);
    for (int p = 0; p < 2; ++p) {
        add_page(p ? "Controles del jugador 2" : "Controles del jugador 1", "Ver y cambiar los botones.", p ? Page::player2 : Page::player1);
        items_.back().value = [this, p] { return c_.player ? c_.player(p) : std::string(); };
    }
    add_page("Sistema y diagnóstico", "Rendimiento, idioma, arranque y tarjeta de memoria.", Page::system);
#if T5_IRONCHEATS
    if (c_.cheats) {
        add_page("IronCheats / Trucos", "Daño, vida, tiempo, personajes y dinero. Todo apagado por defecto.", Page::cheats);
        items_.back().value = [this] {
            const auto active = c_.cheats->values->active();
            if (!c_.cheats->values->enabled() || active.empty()) return std::string("apagados");
            return "activos: " + std::to_string(active.size());
        };
    }
#endif
    items_.push_back({c_.in_game ? "SALIR DEL JUEGO" : "SALIR", c_.in_game ? "Cierra Tekken 5. Espera a que termine de guardarse la tarjeta." : "", nullptr, nullptr, [this] {
        if (c_.in_game && !save(c_.settings_file, s_)) std::fprintf(stderr, "[play] settings not saved\n");
        finish(MenuResult::quit);
    }});
}

void Menu::build_image() {
    items_.push_back(pick("Pantalla", s_.window, {{"fullscreen", "Completa"}, {"borderless", "Sin bordes"}, {"window", "Ventana"}}, "Completa usa la resolución de salida; Sin bordes, la del escritorio. F11 cambia en el juego."));
    items_.push_back(pick("Resolución de salida", s_.output, {{"720", "1280 x 720"}, {"900", "1600 x 900"}, {"1080", "1920 x 1080"}, {"native", "La de la pantalla"}}, "La de la pantalla o la ventana. Si la pantalla no tiene ese modo, se usa el suyo."));
    items_.push_back(pick("Resolución interna", s_.scale, {{"1", "1x"}, {"1.25", "1,25x"}, {"1.5", "1,5x"}, {"1.75", "1,75x"}, {"2", "2x"}, {"3", "3x"}, {"4", "4x"}, {"5", "5x"}, {"6", "6x"}, {"7", "7x"}, {"8", "8x"}},
                          "Más alta: más nitidez y más trabajo para la gráfica. No cambia la de salida. Necesita reiniciar el juego."));
#ifdef _WIN32
    items_.push_back(pick("Tecnología gráfica", s_.api, {{"auto", "Automática"}, {"vulkan", "Vulkan"}, {"d3d12", "DirectX 12"}, {"d3d11", "DirectX 11"}},
#else
    items_.push_back(pick("Tecnología gráfica", s_.api, {{"auto", "Automática"}, {"vulkan", "Vulkan"}},
#endif
                          "Automática elige la adecuada para tu gráfica. Las tres dan la misma imagen. Necesita reiniciar el juego."));
    items_.push_back(pick("Escalado a la pantalla", s_.upscale, {{"bilinear", "Bilineal"}, {"fsr", "FSR 1"}, {"lanczos", "Lanczos"}}, "Bilineal: el más ligero. FSR 1 y Lanczos: bordes más definidos, más trabajo para la gráfica. Necesita reiniciar el juego."));
    items_.push_back(pick("Nitidez", s_.sharpness, {{"off", "No"}, {"soft", "Suave"}, {"medium", "Media"}, {"strong", "Fuerte"}}, "Realza los detalles. No actúa con el escalado bilineal. Necesita reiniciar el juego."));
    items_.push_back(toggle("Suavizado de bordes", s_.fxaa, "Suaviza los bordes dentados y, un poco, los textos. Necesita reiniciar el juego."));
    items_.push_back(pick("Formato de imagen", s_.aspect, {{"4:3", "4:3 (original)"}, {"16:9", "16:9"}, {"fill", "Llenar la pantalla"}}, "16:9 usa la vista ancha del propio juego. Si no cambia, revisa PANORÁMICO en AJUSTES DE PANTALLA."));
    items_.push_back(pick("Sincronización de imagen", s_.present, {{"mailbox", "Sin cortes, sin esperas"}, {"fifo", "Con sincronía vertical"}, {"immediate", "Inmediata (con cortes)"}}, "Recomendada: sin cortes, sin esperas. Necesita reiniciar el juego."));
    add_back();
}

void Menu::build_sound() {
    items_.push_back(range("Volumen", s_.volume, 0, 100, 5, " %", ""));
    items_.push_back(range("Retardo del sonido", s_.audio_ms, 20, 200, 5, " ms", "Súbelo solo si el sonido se corta. Necesita reiniciar el juego."));
    items_.push_back(toggle("Vibración", s_.rumble, "Actívala también en el juego: OPCIONES, CONFIGURACIÓN DEL MANDO."));
    items_.push_back(range("Zona muerta del stick", s_.deadzone, 0, 50, 1, " %", "Cuánto hay que mover el stick para que el juego lo note."));
    add_back();
}

void Menu::build_system() {
    items_.push_back(pick("Monitor de rendimiento", s_.monitor, {{"off", "No"}, {"fps", "Solo FPS"}, {"full", "Completo"}}, "Muestra sobre el juego los fotogramas por segundo o todas las medidas."));
    items_.push_back(toggle("Modo diagnóstico", s_.diagnostics, "Guarda medidas de cada fotograma en user/diag al salir. Necesita reiniciar el juego."));
    if (s_.profile) items_.push_back(toggle("Registro técnico de imagen", s_.profile, "Solo para investigar un problema: escribe medidas mientras juegas. Necesita reiniciar el juego."));
    if (s_.isa != "auto") items_.push_back(pick("Modo del procesador", s_.isa, {{"auto", "Automática"}, {"sse2", "SSE2"}, {"sse41", "SSE4.1"}, {"avx2", "AVX2"}}, "Automática elige la mejor de este procesador. Necesita reiniciar el juego."));
    items_.push_back(pick("Idioma de la consola", s_.language, {{"en", "English"}, {"es", "Español"}, {"fr", "Français"}, {"de", "Deutsch"}, {"it", "Italiano"}}, "Necesita reiniciar el juego."));
    items_.push_back(toggle("Arranque rápido", s_.fast_boot, "Se salta por ti el minijuego StarBlade del principio. No: arranque original."));
    items_.push_back(toggle("Tarjeta de memoria", s_.memory_card, "Tarjeta de 8 MB en la ranura 1, en la carpeta user. Necesita reiniciar el juego."));
    items_.push_back({"Verificar el disco entero", "Compara toda la imagen con el volcado de referencia. Tarda unos segundos.", nullptr, nullptr, [this] { whole_disc(); }});
    add_back();
}

// Folders and disc images, for a machine with a controller and no mouse.
void Menu::build_files() {
    namespace fs = std::filesystem;
    std::error_code ec;
    const auto enter = [this](const fs::path &to) {
        return [this, to] {
            folder_ = to;
            open(Page::files, 0);
        };
    };
    if (folder_.empty()) {
        for (char d = 'A'; d <= 'Z'; ++d) {
            const fs::path drive = std::string(1, d) + ":\\";
            if (fs::is_directory(drive, ec)) items_.push_back({"[" + drive.string() + "]", "Unidad", nullptr, nullptr, enter(drive)});
        }
    } else {
        const bool top = !folder_.has_relative_path();
        items_.push_back({"[..]", "Subir una carpeta", nullptr, nullptr, enter(top ? fs::path() : folder_.parent_path())});
        std::vector<fs::path> folders, discs;
        for (fs::directory_iterator it(folder_, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code one;
            const fs::path &p = it->path();
            std::string ext = p.extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (it->is_directory(one)) folders.push_back(p);
            else if (ext == ".iso" || ext == ".bin" || ext == ".img") discs.push_back(p);
        }
        std::sort(discs.begin(), discs.end());
        std::sort(folders.begin(), folders.end());
        for (const fs::path &p : discs) items_.push_back({p.filename().string().substr(0, 76), "Usar esta imagen de disco", nullptr, nullptr, [this, p] {
            s_.iso = p.string();
            check_disc_again();
            open(Page::main, from_);
        }});
        for (const fs::path &p : folders) items_.push_back({("[" + p.filename().string() + "]").substr(0, 76), "Abrir la carpeta", nullptr, nullptr, enter(p)});
    }
#ifndef __ANDROID__  // Android: the disc is chosen in the launcher, with the system's picker and a lasting permission
    items_.push_back({"Usar la ventana de Windows", "Para ratón o pantalla táctil.", nullptr, nullptr, [this] {
        static const SDL_DialogFileFilter filters[] = {{"Imagen de disco", "iso;bin;img"}, {"Todos", "*"}};
        SDL_ShowOpenFileDialog(on_file, &shared_, window_, filters, 2, s_.iso.empty() ? nullptr : s_.iso.c_str(), false);
        open(Page::main, from_);
    }});
#endif
    add_back();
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
    add_back();
}

#if T5_IRONCHEATS
namespace {
std::string multiplier_text(std::int64_t v) { return "x" + ironcheats::format_value({"", "", "", ironcheats::Kind::multiplier, ironcheats::Scope::game, 0, 0, 0, {}, true}, v); }
std::string money_text(std::uint32_t v) {
    std::string digits = std::to_string(v), out;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i && (digits.size() - i) % 3 == 0) out += '.';
        out += digits[i];
    }
    return out + " G";
}
constexpr std::uint32_t kMoneySteps[] = {0, 100'000, 500'000, 1'000'000, 5'000'000, 10'000'000, 50'000'000, ironcheats::t5::kMaxMoney};
}  // namespace

void Menu::cheat_items(int index) {
    ironcheats::Values &v = *c_.cheats->values;
    const ironcheats::CheatInfo &info = v.cheats()[static_cast<std::size_t>(index)];
    if (info.kind == ironcheats::Kind::toggle) {
        const auto flip = [&v, index](int) { v.set(index, v.get(index) ? 0 : 1); };
        items_.push_back({info.label, info.help, [&v, index] { return std::string(v.get(index) ? "Sí" : "No"); }, flip, [flip] { flip(1); }});
        return;
    }
    // Multiplier: the presets with left and right; a value of the file between two of them is kept until moved.
    const auto step = [&v, index, &info](int by) {
        const std::int64_t now = v.get(index);
        const auto &p = info.presets;
        std::int64_t next = now;
        if (by > 0) {
            for (const std::int64_t x : p)
                if (x > now) { next = x; break; }
        } else {
            for (auto it = p.rbegin(); it != p.rend(); ++it)
                if (*it < now) { next = *it; break; }
        }
        v.set(index, next);
    };
    items_.push_back({info.label, info.help, [&v, index] { return multiplier_text(v.get(index)); }, step, [step] { step(1); }});
    const auto fine = [&v, index, &info](int by) { v.set(index, std::clamp<std::int64_t>(v.get(index) + by * 50, info.low, info.high)); };
    items_.push_back({"   ajuste fino", "De 0,05 en 0,05, entre x0,1 y x10. Se aplica al golpe siguiente.", [&v, index] { return multiplier_text(v.get(index)); }, fine, [fine] { fine(1); }});
}

void Menu::build_cheats() {
    if (!c_.cheats) return add_back();
    ironcheats::Values &v = *c_.cheats->values;
    ironcheats::t5::Progress p;
    progress_ = c_.cheats->read && c_.cheats->read(p);
    if (progress_) money_read_ = p.money, count_read_ = p.unlock_count;
    if (progress_ && money_ == 0) money_ = p.money;
    const auto general = [&v](int) { v.set_enabled(!v.enabled()); };
    items_.push_back({"Guardado de la partida", "Con un truco activo, nada de lo que guarde el juego en esta sesión llega a la tarjeta, hasta reiniciar sin trucos. Guarda antes tu partida.", [this] {
        const ironcheats::SaveGuard &g = *c_.cheats->guard;
        std::string pending;
        if (g.restore_pending(pending)) return std::string("se restaurará una copia al reiniciar");
        if (!(c_.cheats->tainted && c_.cheats->tainted())) return std::string("normal");
        return g.held() ? "NO: " + std::to_string(g.held()) + " retenidos" : std::string("NO en esta sesión");
    }, nullptr, nullptr});
    items_.push_back({"Trucos activados", "Interruptor general. Apagado, el juego es exactamente el original. Al usar un truco, la sesión deja de guardarse en la tarjeta.", [&v] { return std::string(v.enabled() ? "Sí" : "No"); }, general, [general] { general(1); }});
    for (int i = 0; i < static_cast<int>(v.cheats().size()); ++i) cheat_items(i);
    items_.push_back({"Desbloquear personajes", "Solo esta sesión: se ven al volver a la selección de personaje. La tarjeta no cambia.", [this] {
        return progress_ ? (count_read_ >= ironcheats::t5::kAllFighters ? std::string("ya desbloqueados") : std::string("temporal")) : std::string("con el juego en marcha");
    }, nullptr, [this] {
        if (!progress_) return void(status_ = "Disponible con el juego en marcha (F1 durante la partida).");
        ironcheats::t5::Progress q{money_read_, std::max(count_read_, ironcheats::t5::kAllFighters)};
        const std::string said = c_.cheats->write(q, false);
        open(Page::cheats, at_);
        status_ = said;
    }});
    const auto money = [this](int by) {
        const int n = static_cast<int>(std::size(kMoneySteps));
        int i = 0;
        while (i < n && kMoneySteps[i] < money_) ++i;
        if (by > 0) money_ = i < n && kMoneySteps[i] == money_ ? kMoneySteps[std::min(i + 1, n - 1)] : kMoneySteps[std::min(i, n - 1)];
        else money_ = kMoneySteps[std::max(i - 1, 0)];
    };
    items_.push_back({"Dinero", "Izquierda y derecha: cantidad. Intro: aplicarla solo en esta sesión. La tarjeta no cambia.", [this] {
        return progress_ ? money_text(money_) : std::string("con el juego en marcha");
    }, money, [this] {
        if (!progress_) return void(status_ = "Disponible con el juego en marcha (F1 durante la partida).");
        const std::string said = c_.cheats->write({money_, count_read_}, false);
        open(Page::cheats, at_);
        status_ = said;
    }});
    items_.push_back({"Hacer permanente...", "Guardar personajes y dinero en tu partida, con copia de seguridad antes.", nullptr, nullptr, [this] {
        if (!progress_) return void(status_ = "Disponible con el juego en marcha (F1 durante la partida).");
        open(Page::cheats_confirm, 0);
    }});
    items_.push_back({"Restaurar una copia...", "Devolver la tarjeta de memoria a una copia anterior. Se aplica al reiniciar el juego.", nullptr, nullptr, [this] { open(Page::cheats_restore, 0); }});
    items_.push_back({"Restablecer trucos", "Todos los trucos a sus valores originales (x1, no). El interruptor no cambia.", nullptr, nullptr, [this, &v] {
        v.reset();
        status_ = "Trucos restablecidos.";
    }});
    add_back();
}

void Menu::build_cheats_confirm() {
    if (!c_.cheats) return add_back();
    const auto flip = [this](int) { unlock_ = !unlock_; };
    items_.push_back({"Desbloquear personajes", "Los personajes ocultos del juego original, como al completar sus modos.", [this] { return std::string(unlock_ ? "Sí" : "No"); }, flip, [flip] { flip(1); }});
    const auto money = [this](int by) {
        const int n = static_cast<int>(std::size(kMoneySteps));
        int i = 0;
        while (i < n && kMoneySteps[i] < money_) ++i;
        if (by > 0) money_ = i < n && kMoneySteps[i] == money_ ? kMoneySteps[std::min(i + 1, n - 1)] : kMoneySteps[std::min(i, n - 1)];
        else money_ = kMoneySteps[std::max(i - 1, 0)];
    };
    items_.push_back({"Dinero", "La cantidad que quedará en la partida.", [this] { return money_text(money_); }, money, [money] { money(1); }});
    items_.push_back({"CONFIRMAR Y COPIAR", "Copia la tarjeta y cambia la partida. Luego guarda en el juego: OPCIONES, TARJETA DE MEMORIA.", nullptr, nullptr, [this] {
        ironcheats::t5::Progress q{money_, unlock_ ? std::max(count_read_, ironcheats::t5::kAllFighters) : count_read_};
        const std::string said = c_.cheats->write(q, true);
        open(Page::cheats, 0);
        status_ = said;
    }});
    items_.push_back({"Cancelar", "No cambia nada.", nullptr, nullptr, [this] { open(Page::cheats, 0); }});
}

void Menu::build_cheats_restore() {
    if (!c_.cheats) return add_back();
    ironcheats::SaveGuard &g = *c_.cheats->guard;
    std::string pending;
    if (g.restore_pending(pending)) items_.push_back({"Anular la restauración", "La tarjeta se queda como está.", [pending] { return pending.substr(0, 46); }, nullptr, [this, &g] {
        g.cancel_restore();
        open(Page::cheats_restore, 0);
        status_ = "Restauración anulada.";
    }});
    for (const std::string &name : g.backups()) items_.push_back({name.substr(0, 27), "Intro: restaurar esta copia al reiniciar el juego. La tarjeta actual se copia antes.", [name] { return name.size() > 27 ? name.substr(27, 46) : std::string(); }, nullptr, [this, &g, name] {
        std::string error;
        const std::string said = g.request_restore(name, error) ? "Se restaurará al reiniciar el juego (REINICIAR EL JUEGO)." : "No se puede: " + error;
        open(Page::cheats, 0);
        status_ = said;
    }});
    if (g.backups().empty()) items_.push_back({"No hay copias todavía", "Las crea IronCheats antes de cada cambio permanente.", nullptr, nullptr, nullptr});
    items_.push_back({"Volver", "", nullptr, nullptr, [this] { open(Page::cheats, 0); }});
}
#endif

bool Menu::restart_needed() const { return needs_restart(c_.running ? *c_.running : before_, s_); }

void Menu::finish(MenuResult r) {
#if T5_IRONCHEATS
    if (c_.cheats && c_.cheats->save) c_.cheats->save();
#endif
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
        DiscCheck check = iso.empty() ? DiscCheck{false, "Elige la imagen de tu disco de " T5_EDITION_NAME "."} : check_disc(iso);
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
    static constexpr const char *kTitles[] = {"TEKKEN 5 NATIVE RECOMP", "IMAGEN Y PANTALLA", "SONIDO Y MANDO", "SISTEMA Y DIAGNÓSTICO", "ELEGIR EL DISCO", "CONTROLES DEL JUGADOR 1", "CONTROLES DEL JUGADOR 2", "IRONCHEATS / TRUCOS", "CAMBIO PERMANENTE", "RESTAURAR UNA COPIA"};
    SDL_SetRenderDrawColor(renderer_, 16, 16, 24, 255);
    SDL_RenderClear(renderer_);
    text(16, 12, tr(kTitles[static_cast<std::size_t>(page_)]), kGold);
    DiscCheck disc;
    {
        const std::lock_guard lock(shared_.m);
        disc = shared_.disc;
    }
    if (page_ == Page::files) text(16, 26, folder_.empty() ? tr("Unidades") : folder_.string().substr(0, 78), kGrey);
    else if (!binding_page()) text(16, 26, working_ ? tr("Comprobando el disco...") : tr(disc.message).substr(0, 78), working_ ? kGrey : disc.ok ? kGreen : kRed);
    else text(184, 26, tr("Teclado           Mando"), kGrey);
    const int rows = (kHeight - 44 - 48) / kRow;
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
        text(16, y, tr(item.label), kWhite);
        if (bind_ == i && binding_page()) text(184, y, tr("pulsa una tecla o un botón..."), kGold);
        else if (item.value) text(binding_page() ? 184.f : 232.f, y, (item.change && i == at_ ? "< " : "") + tr(item.value()) + (item.change && i == at_ ? " >" : ""), i == at_ ? kGold : kGrey);
    }
    const std::string help = tr(items_[static_cast<std::size_t>(at_)].help);
    const std::size_t cut = help.size() > 76 ? help.rfind(' ', 76) : std::string::npos;  // two lines at most
    text(16, kHeight - 43, help.substr(0, cut), kGrey);
    if (cut != std::string::npos) text(16, kHeight - 31, help.substr(cut + 1), kGrey);
    std::string note = tr(!status_.empty() ? status_ : c_.notice);
    if (note.empty() && c_.in_game && restart_needed()) note = tr("Cambios pendientes: se aplican con REINICIAR EL JUEGO o la próxima vez.");
    text(16, kHeight - 16, note.empty() ? tr("Mando: cruceta, A aceptar, B volver, LB/RB saltar") : note.substr(0, 78), note.empty() ? kGrey : kGold);
    SDL_RenderPresent(renderer_);
}

void Menu::move(int by) {
    const int n = static_cast<int>(items_.size());
    at_ = (at_ + by + n) % n;
    status_.clear();
}

void Menu::hold(int by) {
    held_ = by;
    held_at_ = SDL_GetTicks() + 400;
}

void Menu::handle(const SDL_Event &e) {
    if (c_.forward && e.type != SDL_EVENT_KEY_DOWN && e.type != SDL_EVENT_KEY_UP) c_.forward(e);
    if (e.type == SDL_EVENT_QUIT || (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && e.window.windowID == SDL_GetWindowID(window_))) {
        if (c_.in_game && e.type != SDL_EVENT_QUIT) finish(MenuResult::play);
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
        else if (c_.in_game) finish(MenuResult::play);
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
            if (binding_page() && at_ < kButtons) {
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
        case SDL_GAMEPAD_BUTTON_DPAD_UP: move(-1), hold(-1); break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: move(1), hold(1); break;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: at_ = std::max(at_ - 10, 0); break;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: at_ = std::min(at_ + 10, static_cast<int>(items_.size()) - 1); break;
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
    } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_UP || e.type == SDL_EVENT_GAMEPAD_REMOVED) {
        hold(0);
    } else if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
        const Sint16 was = stick_;
        stick_ = e.gaxis.value > 20000 ? 1 : e.gaxis.value < -20000 ? -1 : 0;
        if (stick_ != was) hold(stick_);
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
    // Over a game that fills the screen, or before one that will: the whole screen, without taking its mode away.
    const bool full = s_.window != "window" && c_.capture.empty();
    SDL_Rect area{0, 0, kWidth * scale, kHeight * scale};
    if (full) SDL_GetDisplayBounds(c_.over ? SDL_GetDisplayForWindow(c_.over) : SDL_GetPrimaryDisplay(), &area);
#ifdef __ANDROID__
    // Android has one window. Over the game the menu draws on the game's own, which IronGS lends it; before the game, on one of its
    // own that is closed again. Vulkan, as IronGS: no EGL surface is ever made on the window.
    const bool borrowed = c_.over != nullptr;
    if (borrowed) {
        if (c_.lend_window) c_.lend_window(true);
        window_ = c_.over;
    } else window_ = SDL_CreateWindow(tr("Tekken 5 Native Recomp - configuración").c_str(), area.w, area.h, SDL_WINDOW_FULLSCREEN | SDL_WINDOW_VULKAN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    renderer_ = window_ ? SDL_CreateRenderer(window_, "vulkan") : nullptr;
    if (window_ && !renderer_) renderer_ = SDL_CreateRenderer(window_, nullptr);
    if (!renderer_) {
        std::fprintf(stderr, "[menu] no renderer: %s\n", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Tekken 5 Native Recomp", SDL_GetError(), nullptr);
        if (borrowed && c_.lend_window) c_.lend_window(false);
        else if (window_) SDL_DestroyWindow(window_);
        return c_.in_game ? MenuResult::play : MenuResult::quit;
    }
#else
    if (!SDL_CreateWindowAndRenderer(tr("Tekken 5 Native Recomp - configuración").c_str(), area.w, area.h,
                                     SDL_WINDOW_HIGH_PIXEL_DENSITY | (full ? SDL_WINDOW_BORDERLESS : SDL_WINDOW_RESIZABLE) | (c_.in_game ? SDL_WINDOW_ALWAYS_ON_TOP : 0), &window_, &renderer_)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Tekken 5 Native Recomp", SDL_GetError(), nullptr);
        return c_.in_game ? MenuResult::play : MenuResult::quit;
    }
    if (full) SDL_SetWindowPosition(window_, area.x, area.y);
#endif
    SDL_SetRenderLogicalPresentation(renderer_, kWidth, kHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderVSync(renderer_, 1);
    SDL_RaiseWindow(window_);
    if (c_.page > 0 && c_.page <= static_cast<int>(Page::cheats_restore)) page_ = static_cast<Page>(c_.page), folder_ = std::filesystem::absolute(c_.settings_file).parent_path();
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
        if (held_ && bind_ < 0 && SDL_GetTicks() > held_at_) move(held_), held_at_ = SDL_GetTicks() + 70;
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
#ifdef __ANDROID__
    if (borrowed) {
        if (c_.lend_window) c_.lend_window(false);
        return result_;
    }
#endif
    SDL_DestroyWindow(window_);
    return result_;
}

}

MenuResult run_menu(Settings &s, const MenuContext &context) { return Menu(s, context).run(); }

}
