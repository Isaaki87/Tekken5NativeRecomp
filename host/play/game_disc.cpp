// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "game_disc.hpp"

#include "disc/disc.hpp"
#include "region/edition.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>

namespace t5::play {

namespace {
constexpr const char *kBoot = region::kDisc.boot;
}

DiscCheck check_disc(const std::filesystem::path &path) {
    std::error_code ec;
#ifdef __ANDROID__
    const bool descriptor = path.string().rfind("/proc/self/fd/", 0) == 0;  // the launcher's disc: disc::Iso reads the descriptor itself
#else
    const bool descriptor = false;
#endif
    if (!descriptor && !std::filesystem::is_regular_file(path, ec)) return {false, "No se encuentra el fichero."};
    try {
        disc::Iso iso(path);
        const auto has = [&iso](const std::string &name) {
            return std::any_of(iso.files().begin(), iso.files().end(), [&name](const disc::File &f) { return f.name == name; });
        };
        if (!has(kBoot)) {
            for (const disc::File &f : iso.files())
                if (f.name.size() == 11 && f.name[4] == '_' && f.name[8] == '.') return {false, "Es otro juego u otra edición (" + f.name + "). Se necesita " T5_EDITION_NAME ", " T5_EDITION_ID "."};
            return {false, "No es un disco de PS2 reconocible. Se necesita " T5_EDITION_NAME ", " T5_EDITION_ID "."};
        }
        for (const char *name : {"TK5DATA1.BIN", "TK5DATA2.BIN", "TK5DATA3.BIN"})
            if (!has(name)) return {false, std::string("Al disco le falta ") + name + "."};
        (void)disc::compose_main_image(iso);
        return {true, T5_EDITION_NAME " (" T5_EDITION_ID "): compatible."};
    } catch (const std::exception &e) {
        return {false, std::string("Imagen no válida: ") + e.what()};
    }
}

DiscCheck check_whole_disc(const std::filesystem::path &path) {
    try {
        disc::Iso iso(path);
        if (iso.sha256_whole() == region::kDisc.iso_sha) return {true, "Imagen completa verificada: idéntica al volcado de referencia."};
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
        if (in && disc::sha256(old) == region::kDisc.boot_sha) return true;
    }
    try {
        disc::Iso iso(path);
        const disc::Bytes boot = iso.read(iso.file(kBoot));
        if (disc::sha256(boot) != region::kDisc.boot_sha) throw std::runtime_error("the executable is not the supported one");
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
