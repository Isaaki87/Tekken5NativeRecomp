// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The rate control follows the one of Tekken 4 Native Recomp (native/host_sdl3.cpp), around a queue of its own.
#include "sound.hpp"

#include <algorithm>
#include <array>
#include <cstring>

namespace t5::play {

bool Sound::open(int target_ms, int volume, std::string &error) {
    target_ = static_cast<std::uint64_t>(target_ms) * 48u;
    average_ = static_cast<double>(target_);
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "480");  // 10 ms at a time
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_STREAM_ROLE, "Game");
    const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, 48000};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &Sound::callback, this);
    if (!stream_) {
        error = SDL_GetError();
        return false;
    }
    SDL_AudioSpec device;
    if (SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(stream_), &device, &device_frames_) && device.freq > 0)
        device_frames_ = static_cast<int>(device_frames_ * 48000ll / device.freq);
    set_volume(volume);
    SDL_ResumeAudioStreamDevice(stream_);
    return true;
}

void Sound::set_volume(int percent) {
    if (stream_) SDL_SetAudioStreamGain(stream_, static_cast<float>(percent) / 100.0f);
}

void Sound::pause(bool paused) { paused_.store(paused); }

void Sound::push(const std::int16_t *samples, std::size_t frames) {
    const std::uint64_t at = written_.load(std::memory_order_relaxed);
    if (at + frames - read_.load(std::memory_order_acquire) > kFrames) {
        overruns_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    for (std::size_t i = 0; i < frames; ++i) std::memcpy(&ring_[((at + i) % kFrames) * 2], samples + i * 2, 4);
    written_.store(at + frames, std::memory_order_release);
}

void SDLCALL Sound::callback(void *self, SDL_AudioStream *stream, int additional, int) {
    if (additional > 0) static_cast<Sound *>(self)->feed(stream, additional);
}

void Sound::feed(SDL_AudioStream *stream, int bytes) {
    std::array<std::int16_t, 512> chunk;
    std::uint64_t left = (static_cast<std::uint64_t>(bytes) + 3) / 4;
    std::uint64_t at = read_.load(std::memory_order_relaxed);
    const std::uint64_t waiting = written_.load(std::memory_order_acquire) - at;
    const bool paused = paused_.load(std::memory_order_relaxed);
    // A whole video frame of sound arrives at once, so playing starts, and starts again, only with the target waiting.
    if (!playing_ && !paused && waiting >= target_) {
        playing_ = true;
        average_ = static_cast<double>(waiting);
    }
    if (paused) playing_ = false;
    if (playing_) {
        const std::uint64_t n = std::min(left, waiting);
        for (std::uint64_t done = 0; done < n;) {
            const std::uint64_t k = std::min<std::uint64_t>(n - done, chunk.size() / 2);
            for (std::uint64_t i = 0; i < k; ++i) std::memcpy(&chunk[i * 2], &ring_[((at + done + i) % kFrames) * 2], 4);
            SDL_PutAudioStreamData(stream, chunk.data(), static_cast<int>(k * 4));
            done += k;
        }
        at += n, left -= n;
        read_.store(at, std::memory_order_release);
        played_.fetch_add(n, std::memory_order_relaxed);
        const auto rest = static_cast<std::uint32_t>(waiting - n);
        queue_.store(rest, std::memory_order_relaxed);
        if (rest < queue_min_.load(std::memory_order_relaxed)) queue_min_.store(rest, std::memory_order_relaxed);
        if (rest > queue_max_.load(std::memory_order_relaxed)) queue_max_.store(rest, std::memory_order_relaxed);
        // 0.02 % of speed for each millisecond away from the target, over about half a second.
        average_ += (static_cast<double>(waiting) - average_) * 0.02;
        const double off_ms = (average_ - static_cast<double>(target_)) / 48.0;
        const auto ratio = static_cast<float>(std::clamp(1.0 + 0.0002 * off_ms, 0.995, 1.005));
        SDL_SetAudioStreamFrequencyRatio(stream, ratio);
        ratio_.store(ratio, std::memory_order_relaxed);
        ratio_min_.store(std::min(ratio, ratio_min_.load(std::memory_order_relaxed)), std::memory_order_relaxed);
        ratio_max_.store(std::max(ratio, ratio_max_.load(std::memory_order_relaxed)), std::memory_order_relaxed);
        if (left) {
            underruns_.fetch_add(1, std::memory_order_relaxed);
            playing_ = false;
        }
    }
    if (!left) return;
    if (!paused && played_.load(std::memory_order_relaxed)) silence_.fetch_add(left, std::memory_order_relaxed);
    chunk.fill(0);
    while (left) {
        const std::uint64_t k = std::min<std::uint64_t>(left, chunk.size() / 2);
        SDL_PutAudioStreamData(stream, chunk.data(), static_cast<int>(k * 4));
        left -= k;
    }
}

SoundStats Sound::stats() const {
    SoundStats s;
    s.produced = written_.load();
    s.played = played_.load();
    s.underruns = underruns_.load();
    s.overruns = overruns_.load();
    s.silence = silence_.load();
    s.queue_ms = queue_.load() / 48.0;
    s.queue_min_ms = queue_min_.load() == 0xFFFFFFFFu ? 0 : queue_min_.load() / 48.0;
    s.queue_max_ms = queue_max_.load() / 48.0;
    s.device_ms = device_frames_ / 48.0;
    s.ratio = ratio_.load(), s.ratio_min = ratio_min_.load(), s.ratio_max = ratio_max_.load();
    return s;
}

void Sound::close() {
    if (stream_) SDL_DestroyAudioStream(stream_);
    stream_ = nullptr;
}

}
