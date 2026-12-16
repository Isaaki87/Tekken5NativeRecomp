// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The memory card file. The emulation hands over a whole image and goes on; a thread of its own writes it beside the
// old one, checks it, keeps the old one as .bak and only then puts the new one in its place.
#pragma once

#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace t5::play {

inline constexpr std::size_t kCardBytes = 528u * 0x4000u;

enum class CardFile { missing, good, damaged };
// good: the size of a whole card, and either formatted ("Sony PS2 Memory Card Format" at the start) or never formatted.
CardFile check_card(const std::filesystem::path &file);
// Before the game starts: a damaged card with a good .bak is set aside as .damaged and the backup takes its place.
// note: what happened, empty when there was nothing to say. false: damaged and no backup to use; do not start with it.
bool recover_card(const std::filesystem::path &file, std::string &note);
// One whole store, as the thread does it. Used alone by the test.
bool store_card(const std::filesystem::path &file, const std::uint8_t *data, std::size_t size, std::string &error);

class CardStore {
public:
    ~CardStore() { close(); }
    void open(const std::filesystem::path &file);
    bool store(const std::uint8_t *data, std::size_t size);  // the newest image replaces one still waiting
    void close();                                            // returns when everything handed over is on disk
    std::uint64_t written() const;
    std::string last_error() const;

private:
    void work();
    std::filesystem::path file_;
    std::thread thread_;
    mutable std::mutex m_;
    std::condition_variable wake_;
    std::vector<std::uint8_t> next_;
    bool waiting_ = false, stop_ = false;
    std::uint64_t written_ = 0;
    std::string error_;
};

}
