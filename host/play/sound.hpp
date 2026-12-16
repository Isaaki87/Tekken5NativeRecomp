// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The SPU2's samples to the sound card. The card's own clock takes them; the emulation never waits for it and never
// changes speed for it. Two clocks that differ are brought together by playing up to 0.5 % faster or slower.
#pragma once

#include <SDL3/SDL.h>

#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace t5::play {

struct SoundStats {
    std::uint64_t produced = 0, played = 0;                 // frames of two samples at 48 kHz
    std::uint64_t underruns = 0, overruns = 0, silence = 0;  // times it ran dry, times it was full, frames of silence played for it
    double queue_ms = 0, queue_min_ms = 0, queue_max_ms = 0, device_ms = 0;  // waiting here; the device's own buffer
    double ratio_min = 1, ratio_max = 1, ratio = 1;
};

class Sound {
public:
    bool open(int target_ms, int volume, std::string &error);
    void set_volume(int percent);
    void pause(bool paused);  // the game is stopped: silence that is nobody's fault
    void push(const std::int16_t *samples, std::size_t frames);  // emulation thread
    SoundStats stats() const;
    void close();

private:
    static void SDLCALL callback(void *self, SDL_AudioStream *stream, int additional, int total);
    void feed(SDL_AudioStream *stream, int bytes);
    static constexpr std::uint64_t kFrames = 1u << 14;  // 341 ms
    SDL_AudioStream *stream_ = nullptr;
    std::vector<std::int16_t> ring_ = std::vector<std::int16_t>(kFrames * 2);
    alignas(64) std::atomic<std::uint64_t> written_{0};
    alignas(64) std::atomic<std::uint64_t> read_{0};
    std::uint64_t target_ = 2160;
    bool playing_ = false;                 // device thread
    double average_ = 0;                   // device thread: frames waiting, smoothed
    std::atomic<bool> paused_{false};
    std::atomic<std::uint64_t> underruns_{0}, overruns_{0}, silence_{0}, played_{0};
    std::atomic<std::uint32_t> queue_{0}, queue_min_{0xFFFFFFFFu}, queue_max_{0};
    std::atomic<float> ratio_{1}, ratio_min_{1}, ratio_max_{1};
    int device_frames_ = 0;
};

}
