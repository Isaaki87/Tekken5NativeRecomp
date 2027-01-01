// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "monitor.hpp"

#include <algorithm>
#include <cstdarg>
#include <ctime>
#include <vector>

namespace t5::play {

namespace {

std::string format(const char *f, ...) {
    char b[256];
    va_list a;
    va_start(a, f);
    std::vsnprintf(b, sizeof b, f, a);
    va_end(a);
    return b;
}

}

void Monitor::show(SDL_Window *game, const std::string &kind, const Second &s, const SoundStats &sound, const std::string &setup, double target_hz) {
#ifdef __ANDROID__
    // Android has a single window, IronGS's: the monitor is not drawn (the journal in registros/ keeps the same figures).
    (void)game, (void)kind, (void)s, (void)sound, (void)setup, (void)target_hz;
    return;
#endif
    std::vector<std::string> text{format("%.1f FPS de %.0f", s.fps(), target_hz)};
    if (kind == "full") {
        const double n = std::max(s.vblanks, 1);
        text.push_back(format("cuadro   %5.2f ms  máx %5.1f", static_cast<double>(s.span_ms) / n, static_cast<double>(s.interval_max)));
        text.push_back(format("trabajo  %5.2f ms  máx %5.1f", static_cast<double>(s.work), static_cast<double>(s.work_max)));
        static constexpr const char *kNames[] = {"EE ", "VU1", "GS "};
        for (std::size_t i = 0; i < 3; ++i) text.push_back(format("CPU %s  %5.2f ms  máx %5.1f", kNames[i], static_cast<double>(s.cpu[i]), static_cast<double>(s.cpu_max[i])));
        text.push_back(format("VBlanks tardíos  %d", s.late));
        text.push_back(format("audio  %.0f ms  cortes %llu  excesos %llu", static_cast<double>(s.audio_ms), static_cast<unsigned long long>(sound.underruns), static_cast<unsigned long long>(sound.overruns)));
        for (std::size_t from = 0; from < setup.size();) {
            const std::size_t end = std::min(setup.find('\n', from), setup.size());
            text.push_back(setup.substr(from, end - from));
            from = end + 1;
        }
    }
    int gw = 0, gh = 0, gx = 0, gy = 0;
    SDL_GetWindowSize(game, &gw, &gh);
    SDL_GetWindowPosition(game, &gx, &gy);
    const int scale = std::max(1, gh / 480), lines = static_cast<int>(text.size()), columns = kind == "full" ? 38 : 16;
    if (!window_ || scale != scale_ || lines != lines_ || columns != columns_) {
        hide();
        scale_ = scale, lines_ = lines, columns_ = columns;
        window_ = SDL_CreateWindow("Tekken 5 - monitor", (columns * 8 + 8) * scale, (lines * 10 + 6) * scale,
                                   SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_NOT_FOCUSABLE | SDL_WINDOW_UTILITY | SDL_WINDOW_HIDDEN);
        renderer_ = window_ ? SDL_CreateRenderer(window_, "software") : nullptr;
        if (!renderer_) {
            hide();
            return;
        }
        SDL_SetWindowOpacity(window_, 0.8f);
        SDL_SetRenderScale(renderer_, static_cast<float>(scale), static_cast<float>(scale));
    }
    SDL_SetWindowPosition(window_, gx + 8 * scale, gy + 8 * scale);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    const bool trouble = s.late > 0;
    for (int i = 0; i < lines; ++i) {
        if (i == 0 || (trouble && i == 6)) SDL_SetRenderDrawColor(renderer_, trouble ? 255 : 120, trouble ? 140 : 230, trouble ? 60 : 120, 255);
        else SDL_SetRenderDrawColor(renderer_, 230, 230, 230, 255);
        SDL_RenderDebugText(renderer_, 4, static_cast<float>(4 + i * 10), text[static_cast<std::size_t>(i)].c_str());
    }
    SDL_RenderPresent(renderer_);
    SDL_ShowWindow(window_);
}

void Badge::show(SDL_Window *game, const std::vector<std::string> &lines) {
#ifdef __ANDROID__
    (void)game, (void)lines;  // one window only (see Monitor::show): IronCheats' state is in the menu
    return;
#endif
    if (lines.empty()) return hide();
    int gw = 0, gh = 0, gx = 0, gy = 0;
    SDL_GetWindowSize(game, &gw, &gh);
    SDL_GetWindowPosition(game, &gx, &gy);
    int columns = 0;
    for (const std::string &l : lines) columns = std::max(columns, static_cast<int>(l.size()));
    const int scale = std::max(1, gh / 480), n = static_cast<int>(lines.size());
    if (!window_ || scale != scale_ || n != lines_ || columns != columns_) {
        hide();
        scale_ = scale, lines_ = n, columns_ = columns;
        window_ = SDL_CreateWindow("Tekken 5 - IronCheats", (columns * 8 + 8) * scale, (n * 10 + 6) * scale,
                                   SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_NOT_FOCUSABLE | SDL_WINDOW_UTILITY | SDL_WINDOW_HIDDEN);
        renderer_ = window_ ? SDL_CreateRenderer(window_, "software") : nullptr;
        if (!renderer_) return hide();
        SDL_SetWindowOpacity(window_, 0.8f);
        SDL_SetRenderScale(renderer_, static_cast<float>(scale), static_cast<float>(scale));
    }
    SDL_SetWindowPosition(window_, gx + gw - (columns * 8 + 16) * scale, gy + 8 * scale);
    SDL_SetRenderDrawColor(renderer_, 40, 0, 0, 255);
    SDL_RenderClear(renderer_);
    for (int i = 0; i < n; ++i) {
        SDL_SetRenderDrawColor(renderer_, i == 0 ? 255 : 230, i == 0 ? 190 : 230, i == 0 ? 70 : 230, 255);
        SDL_RenderDebugText(renderer_, 4, static_cast<float>(4 + i * 10), lines[static_cast<std::size_t>(i)].c_str());
    }
    SDL_RenderPresent(renderer_);
    SDL_ShowWindow(window_);
}

void Badge::hide() {
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    renderer_ = nullptr, window_ = nullptr;
}

void Monitor::hide() {
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    renderer_ = nullptr, window_ = nullptr;
}

void Journal::open(const std::filesystem::path &folder, const std::string &header) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(folder, ec);
    std::vector<fs::path> old;
    for (const auto &e : fs::directory_iterator(folder, ec))
        if (e.path().filename().string().rfind("sesion_", 0) == 0) old.push_back(e.path());
    std::sort(old.begin(), old.end());
    for (std::size_t i = 0; i + 29 < old.size(); ++i) fs::remove(old[i], ec);  // thirty sessions with this one
    char name[48];
    const std::time_t t = std::time(nullptr);
    std::strftime(name, sizeof name, "sesion_%Y%m%d_%H%M%S.txt", std::localtime(&t));
    file_ = std::fopen((folder / name).string().c_str(), "w");
    if (!file_) return;
    std::fprintf(file_, "Tekken 5 Native Recomp: registro automático de rendimiento\n%s\n", header.c_str());
    std::fflush(file_);
    began_ = Clock::now();
}

void Journal::stamp() {
    const auto s = static_cast<unsigned long long>(std::chrono::duration<double>(Clock::now() - began_).count());
    std::fprintf(file_, "%02llu:%02llu:%02llu ", s / 3600, s / 60 % 60, s % 60);
}

void Journal::second(const Second &s, const SoundStats &sound, double target_hz, bool settled) {
    if (!file_) return;
    const std::uint64_t cuts = sound.underruns - underruns_, over = sound.overruns - overruns_;
    underruns_ = sound.underruns, overruns_ = sound.overruns;
    const auto d = [](float v) { return static_cast<double>(v); };
    const bool stopped = settled && d(s.present_interval_max) > 2500 / target_hz;  // a picture that stayed for more than two and a half frames
    late_ += static_cast<std::uint64_t>(s.late), minute_late_ += static_cast<std::uint64_t>(s.late), minute_underruns_ += cuts;
    ++seconds_, fps_ += s.fps();
    work_max_ = std::max(work_max_, d(s.work_max)), interval_max_ = std::max(interval_max_, d(s.interval_max));
    if (s.late || stopped || cuts || over) {
        ++troubled_;
        if (++written_ <= 5000) {  // a machine that never keeps up does not fill the disk
            stamp();
            std::fprintf(file_, "PROBLEMA cuadro %u: %.2f FPS; %d VBlanks tardíos, hasta %.1f ms (cuadro %u); imagen parada hasta %.1f ms; cortes de audio %llu, excesos %llu; trabajo máx %.1f ms; CPU máx EE %.1f VU1 %.1f GS %.1f ms; núcleo %.0f MHz\n",
                         s.frame, s.fps(), s.late, d(s.late_max), s.worst_frame, d(s.present_interval_max), static_cast<unsigned long long>(cuts), static_cast<unsigned long long>(over), d(s.work_max), d(s.cpu_max[0]),
                         d(s.cpu_max[1]), d(s.cpu_max[2]), d(s.mhz));
        }
    }
    if (seconds_ % 60 == 0) {
        stamp();
        std::fprintf(file_, "minuto: %.3f FPS de media; %llu VBlanks tardíos; %llu cortes de audio; trabajo máx %.1f ms; intervalo máx %.1f ms; CPU EE %.1f VU1 %.1f GS %.1f ms; núcleo %.0f MHz\n", fps_ / 60,
                     static_cast<unsigned long long>(minute_late_), static_cast<unsigned long long>(minute_underruns_), work_max_, interval_max_, d(s.cpu[0]), d(s.cpu[1]), d(s.cpu[2]), d(s.mhz));
        fps_ = work_max_ = interval_max_ = 0, minute_late_ = minute_underruns_ = 0;
    }
    std::fflush(file_);
}

void Journal::note(const std::string &text) {
    if (!file_) return;
    stamp();
    std::fprintf(file_, "%s\n", text.c_str());
    std::fflush(file_);
}

void Journal::close() {
    if (!file_) return;
    stamp();
    std::fprintf(file_, "fin: %llu segundos medidos, %llu con problemas; %llu VBlanks tardíos; %llu cortes de audio y %llu excesos\n", static_cast<unsigned long long>(seconds_), static_cast<unsigned long long>(troubled_),
                 static_cast<unsigned long long>(late_), static_cast<unsigned long long>(underruns_), static_cast<unsigned long long>(overruns_));
    std::fclose(file_);
    file_ = nullptr;
}

}
