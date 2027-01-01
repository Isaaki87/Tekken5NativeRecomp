// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <thread>

namespace t5::play {

// Where the memory of the process is, once a second, for --memory-log only: without it no thread, no counter and no
// file exist. It tells apart the program's own heaps, the blocks asked of the system by size (the graphics driver's are
// there), files mapped, and what the card holds; beside them, the renderer's own caches.
class MemoryLog {
public:
    // What the GS thread knows: IronGS counters, read after a VBlank.
    struct Renderer {
        std::uint64_t frame = 0, textures_cached = 0, scaled_image_bytes = 0, chunks = 0, submissions = 0, upload_bytes = 0, textures = 0, scaled_refreshes = 0;
    };
    ~MemoryLog() { stop(); }
    bool start(const std::filesystem::path &file);
    void renderer(const Renderer &r);  // GS thread
    void stop();

private:
    void run(const std::filesystem::path &file);
    std::array<std::atomic<std::uint64_t>, 8> seen_{};
    std::atomic<bool> stop_{false};
    std::thread thread_;
};

}
