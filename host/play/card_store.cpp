// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "card_store.hpp"

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace t5::play {

namespace {

constexpr char kMagic[] = "Sony PS2 Memory Card Format ";

std::filesystem::path with(std::filesystem::path p, const char *suffix) { return p += suffix; }

// Formatted cards start with the magic; a card the game has not formatted yet is all ones there.
bool plausible(const std::uint8_t *head) {
    if (std::memcmp(head, kMagic, sizeof kMagic - 1) == 0) return true;
    for (std::size_t i = 0; i < 512; ++i)
        if (head[i] != 0xFF) return false;
    return true;
}

std::FILE *open_file(const std::filesystem::path &p, bool write) {
#ifdef _WIN32
    return _wfopen(p.c_str(), write ? L"wb" : L"rb");
#else
    return std::fopen(p.c_str(), write ? "wb" : "rb");
#endif
}

}

CardFile check_card(const std::filesystem::path &file) {
    std::error_code ec;
    if (std::filesystem::status(file, ec).type() == std::filesystem::file_type::not_found) return CardFile::missing;
    const auto size = std::filesystem::file_size(file, ec);
    if (ec || size != kCardBytes) return CardFile::damaged;
    std::uint8_t head[512];
    std::ifstream in(file, std::ios::binary);
    if (!in.read(reinterpret_cast<char *>(head), sizeof head)) return CardFile::damaged;
    return plausible(head) ? CardFile::good : CardFile::damaged;
}

bool recover_card(const std::filesystem::path &file, std::string &note) {
    const auto state = check_card(file);
    const auto backup = with(file, ".bak");
    if (state == CardFile::good) return true;
    std::error_code ec;
    // Stopped between the two renames of store_card(): the new image was already complete and on disk.
    if (state == CardFile::missing && check_card(with(file, ".part")) == CardFile::good) {
        std::filesystem::rename(with(file, ".part"), file, ec);
        if (!ec) {
            note = "Se completó el último guardado, que había quedado interrumpido.";
            return true;
        }
    }
    if (check_card(backup) != CardFile::good) {
        if (state == CardFile::missing) return true;  // the first run
        note = "La tarjeta de memoria está dañada y no hay copia de seguridad válida. No se ha tocado el fichero.";
        return false;
    }
    if (state == CardFile::damaged) {
        std::filesystem::rename(file, with(file, ".damaged"), ec);
        if (ec) {
            note = "La tarjeta de memoria está dañada y no se puede apartar para usar la copia de seguridad.";
            return false;
        }
    }
    std::filesystem::copy_file(backup, file, ec);
    if (ec) {
        note = "No se pudo recuperar la tarjeta de memoria desde la copia de seguridad.";
        return false;
    }
    note = "Tarjeta de memoria recuperada de la copia de seguridad.";
    return true;
}

bool store_card(const std::filesystem::path &file, const std::uint8_t *data, std::size_t size, std::string &error) {
    if (size != kCardBytes || !plausible(data)) {
        error = "the image is not a card";
        return false;
    }
    const auto part = with(file, ".part"), backup = with(file, ".bak");
    std::FILE *f = open_file(part, true);
    bool ok = f && std::fwrite(data, 1, size, f) == size && std::fflush(f) == 0;
#ifdef _WIN32
    ok = ok && _commit(_fileno(f)) == 0;
#else
    ok = ok && fsync(fileno(f)) == 0;
#endif
    if (f && std::fclose(f) != 0) ok = false;
    if (ok) {  // read back: what is on disk is what the game wrote
        std::vector<std::uint8_t> back(size);
        f = open_file(part, false);
        ok = f && std::fread(back.data(), 1, size, f) == size && std::memcmp(back.data(), data, size) == 0;
        if (f) std::fclose(f);
    }
    std::error_code ec;
    if (!ok) {
        error = "cannot write " + part.string();
        std::filesystem::remove(part, ec);
        return false;
    }
    // At every point between these two steps there is a whole card under one of the names recover_card() looks at.
    if (check_card(file) == CardFile::good) {
        std::filesystem::rename(file, backup, ec);
        if (ec) {
            error = "cannot keep the previous card as " + backup.string();
            return false;
        }
    }
    std::filesystem::rename(part, file, ec);
    if (ec) {
        error = "cannot replace " + file.string();
        std::filesystem::rename(backup, file, ec);
        return false;
    }
    return true;
}

void CardStore::open(const std::filesystem::path &file) {
    file_ = file;
    thread_ = std::thread([this] { work(); });
}

bool CardStore::store(const std::uint8_t *data, std::size_t size) {
    const std::lock_guard lock(m_);
    next_.assign(data, data + size);
    waiting_ = true;
    wake_.notify_one();
    return true;
}

void CardStore::close() {
    if (!thread_.joinable()) return;
    {
        const std::lock_guard lock(m_);
        stop_ = true;
        wake_.notify_one();
    }
    thread_.join();
}

std::uint64_t CardStore::written() const {
    const std::lock_guard lock(m_);
    return written_;
}

std::string CardStore::last_error() const {
    const std::lock_guard lock(m_);
    return error_;
}

void CardStore::work() {
    std::vector<std::uint8_t> now;
    std::unique_lock lock(m_);
    for (;;) {
        wake_.wait(lock, [this] { return waiting_ || stop_; });
        if (!waiting_) return;
        now.swap(next_);
        waiting_ = false;
        std::string error;
        bool ok = false;
        for (int attempt = 0; attempt < 5 && !ok && !waiting_; ++attempt) {  // an antivirus or a sync client may hold it for a moment
            lock.unlock();
            if (attempt) std::this_thread::sleep_for(std::chrono::milliseconds(100 << attempt));
            ok = store_card(file_, now.data(), now.size(), error);
            lock.lock();
        }
        if (ok) ++written_, error_.clear();
        else if (!waiting_) {
            error_ = error;
            std::fprintf(stderr, "[mc] %s\n", error.c_str());
        }
    }
}

}
