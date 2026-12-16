// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "game_disc.hpp"

#include "disc/disc.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>

namespace t5::play {

namespace {
constexpr const char *kBoot = "SCES_532.02";
}

DiscCheck check_disc(const std::filesystem::path &path) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) return {false, "No se encuentra el fichero."};
    try {
        disc::Iso iso(path);
        const auto has = [&iso](const std::string &name) {
            return std::any_of(iso.files().begin(), iso.files().end(), [&name](const disc::File &f) { return f.name == name; });
        };
        if (!has(kBoot)) {
            for (const disc::File &f : iso.files())
                if (f.name.size() == 11 && f.name[4] == '_' && f.name[8] == '.') return {false, "Es otro juego u otra edición (" + f.name + "). Se necesita Tekken 5 PAL, SCES-53202."};
            return {false, "No es un disco de PS2 reconocible. Se necesita Tekken 5 PAL, SCES-53202."};
        }
        for (const char *name : {"TK5DATA1.BIN", "TK5DATA2.BIN", "TK5DATA3.BIN"})
            if (!has(name)) return {false, std::string("Al disco le falta ") + name + "."};
        (void)disc::compose_main_image(iso);
        return {true, "Tekken 5 PAL (SCES-53202): compatible."};
    } catch (const std::exception &e) {
        return {false, std::string("Imagen no válida: ") + e.what()};
    }
}

DiscCheck check_whole_disc(const std::filesystem::path &path) {
    try {
        disc::Iso iso(path);
        if (iso.sha256_whole() == disc::kIsoSha256) return {true, "Imagen completa verificada: idéntica al volcado de referencia."};
        return {false, "La imagen completa no coincide con el volcado de referencia."};
    } catch (const std::exception &e) {
        return {false, std::string("No se pudo leer: ") + e.what()};
    }
}

bool extract_boot(const std::filesystem::path &path, const std::filesystem::path &cache_dir, std::filesystem::path &file, std::string &error) {
    file = cache_dir / kBoot;
    {
        std::ifstream in(file, std::ios::binary);
        const disc::Bytes old((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (in && disc::sha256(old) == disc::kBootSha256) return true;
    }
    try {
        disc::Iso iso(path);
        const disc::Bytes boot = iso.read(iso.file(kBoot));
        if (disc::sha256(boot) != disc::kBootSha256) throw std::runtime_error("the executable is not the supported one");
        std::filesystem::create_directories(cache_dir);
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char *>(boot.data()), static_cast<std::streamsize>(boot.size()));
        out.close();
        if (!out) throw std::runtime_error("cannot write " + file.string());
        return true;
    } catch (const std::exception &e) {
        error = e.what();
        return false;
    }
}

}
