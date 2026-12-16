// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "audit.hpp"

#include "hw.hpp"
#include "iop/iop.hpp"
#include "iop/spu2.hpp"
#include "ps2/memory.hpp"
#include "ps2/system.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iterator>

namespace t5 {

namespace {

// 64-bit content hash, 32 bytes a step. Not cryptographic: two runs are compared with it, files with SHA-256.
std::uint64_t hash(const void *data, std::size_t bytes, std::uint64_t seed = 0) {
    constexpr std::uint64_t kA = 0x9E3779B185EBCA87ull, kB = 0xC2B2AE3D27D4EB4Full;
    const auto *p = static_cast<const std::uint8_t *>(data);
    std::uint64_t lane[4] = {seed + kA, seed + kB, seed, seed - kA};
    std::size_t i = 0;
    for (; i + 32 <= bytes; i += 32)
        for (int k = 0; k < 4; ++k) {
            std::uint64_t v;
            std::memcpy(&v, p + i + k * 8, 8);
            lane[k] = std::rotl(lane[k] + v * kB, 31) * kA;
        }
    std::uint64_t h = std::rotl(lane[0], 1) + std::rotl(lane[1], 7) + std::rotl(lane[2], 12) + std::rotl(lane[3], 18) + bytes;
    for (; i < bytes; ++i) h = std::rotl(h ^ (p[i] * kA), 11) * kB;
    h ^= h >> 33;
    h *= kB;
    return h ^ (h >> 29);
}

std::int64_t host_ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

template <class T>
T field(const std::vector<std::uint8_t> &d, std::size_t at) {
    T v{};
    if (at + sizeof v <= d.size()) std::memcpy(&v, d.data() + at, sizeof v);
    return v;
}

std::uint64_t registers_hash() {
    const ps2::Cpu &c = ps2::g_cpu;
    std::uint64_t h = hash(c.r, sizeof c.r);
    h = hash(&c.hi, sizeof c.hi, h);
    h = hash(&c.lo, sizeof c.lo, h);
    const std::uint32_t rest[4] = {c.sa, c.pc, c.facc, c.fcr31};
    h = hash(rest, sizeof rest, h);
    h = hash(c.f, sizeof c.f, h);
    return hash(&c.vu0, sizeof c.vu0, h);
}

}

std::string state_line() {
    const auto u = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
    char line[256];
    std::snprintf(line, sizeof line, "%llu %llu %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx", u(ps2::frame_count()), u(ps2::now()), u(registers_hash()),
                  u(hash(ps2::g_ram, ps2::kRamSize)), u(hash(ps2::g_spr, 16384)), u(hash(ps2::g_vu0_mem, sizeof ps2::g_vu0_mem)),
                  u(hash(&ps2::vu1_registers(), sizeof(ps2::Vu0Regs))), u(hash(ps2::g_vu1_mem, sizeof ps2::g_vu1_mem)), u(hash(ps2::iop::ram_ptr(0), ps2::iop::kRamSize)),
                  u(hash(ps2::iop::spu2::ram(), 2u << 20)));
    return line;
}

bool Audit::open(const AuditOptions &options) {
    o_ = options;
    std::ifstream in(o_.image, std::ios::binary);
    const std::vector<std::uint8_t> elf{std::istreambuf_iterator<char>(in), {}};
    if (elf.size() < 52 || std::memcmp(elf.data(), "\x7f" "ELF", 4) != 0) return false;
    const auto phoff = field<std::uint32_t>(elf, 28);
    const auto phnum = field<std::uint16_t>(elf, 44);
    std::uint32_t low = ~0u, high = 0;
    for (std::uint32_t i = 0; i < phnum; ++i) {
        const std::size_t at = phoff + i * 32u;
        const auto type = field<std::uint32_t>(elf, at), offset = field<std::uint32_t>(elf, at + 4), base = field<std::uint32_t>(elf, at + 8),
                   size = field<std::uint32_t>(elf, at + 16), flags = field<std::uint32_t>(elf, at + 24);
        if (type != 1 || !(flags & 1u) || !size || offset + static_cast<std::size_t>(size) > elf.size() || base + size > ps2::kRamSize) continue;
        const std::size_t blocks = size / kBlock + 1;
        segments_.push_back({base, {elf.begin() + offset, elf.begin() + offset + size}, std::vector<std::uint8_t>(blocks), std::vector<std::uint8_t>(blocks)});
        low = std::min(low, base), high = std::max(high, base + size);
    }
    if (segments_.empty()) return false;
    frames_ = std::fopen((o_.out + "/frames.txt").c_str(), "w");
    events_ = std::fopen((o_.out + "/audit.txt").c_str(), "w");
    if (!frames_ || !events_) return false;
    std::fputs("frame cycles ee_registers ram scratchpad vu0_memory vu1_registers vu1_memory iop_ram spu2_ram events event_count\n", frames_);
    deferring_ = options.vu_thread;
    ps2::set_diagnostics(this, low, high);
    return true;
}

Audit::Segment *Audit::segment_of(std::uint32_t address) {
    for (Segment &s : segments_)
        if (address - s.base < s.bytes.size()) return &s;
    return nullptr;
}

void Audit::mix(std::uint64_t value) {
    events_hash_ = std::rotl(events_hash_ ^ value, 27) * 0x9E3779B185EBCA87ull;
    ++events_count_;
}

void Audit::event(std::uint64_t kind, std::uint64_t value) {
    if (deferring_) pending_.push_back(value + (kind << 56));
    else mix(value + (kind << 56));
}

void Audit::vu_event(int unit, std::uint64_t kind, std::uint64_t value) {
    if (unit == 1 && deferring_) vu_pending_.push_back(value + (kind << 56));
    else event(kind, value);
}

void Audit::vu_deferred() { pending_.push_back(kDeferred); }

// The VU thread is idle here.
void Audit::merge() {
    std::size_t next = 0;
    for (const std::uint64_t v : pending_) {
        if (v != kDeferred) mix(v);
        else if (next < vu_pending_.size()) mix(vu_pending_[next++]);
        else std::fprintf(events_, "frame %llu: VU1 reported fewer events than the emulation thread sent\n", static_cast<unsigned long long>(ps2::frame_count()));
    }
    if (next != vu_pending_.size()) std::fprintf(events_, "frame %llu: VU1 reported %zu events more than the emulation thread sent\n", static_cast<unsigned long long>(ps2::frame_count()), vu_pending_.size() - next);
    pending_.clear();
    vu_pending_.clear();
}

// Translated code runs whatever memory holds. The block it starts in must hold what was translated.
bool Audit::enter(std::uint32_t pc) {
    pc &= ps2::kRamSize - 1;
    ++dispatches_;
    event(1, pc);
    ++targets_[pc];
    Segment *s = segment_of(pc);
    if (!s) {
        std::fprintf(events_, "frame %llu: dispatch to 0x%08X, outside every translated segment\n", static_cast<unsigned long long>(ps2::frame_count()), pc);
        return false;
    }
    const std::uint32_t block = (pc - s->base) / kBlock;
    if (s->verified[block]) return true;
    const std::uint32_t at = block * kBlock, size = std::min<std::uint32_t>(kBlock, static_cast<std::uint32_t>(s->bytes.size()) - at);
    if (std::memcmp(ps2::g_ram + s->base + at, s->bytes.data() + at, size) == 0) {
        s->verified[block] = 1;
        return true;
    }
    ++stale_;
    const ps2::Cpu &c = ps2::g_cpu;
    std::fprintf(events_, "frame %llu: STALE CODE at 0x%08X ra 0x%08X sp 0x%08X a0 0x%08X a1 0x%08X\n",
                 static_cast<unsigned long long>(ps2::frame_count()), pc, c.r[31].w[0], c.r[29].w[0], c.r[4].w[0], c.r[5].w[0]);
    for (const auto &[name, p] : {std::pair<const char *, const std::uint8_t *>{"memory    ", ps2::g_ram + s->base + at}, {"translated", s->bytes.data() + at}}) {
        std::fprintf(events_, "  %s", name);
        for (std::uint32_t i = 0; i + 4 <= size; i += 4) {
            std::uint32_t w;
            std::memcpy(&w, p + i, 4);
            std::fprintf(events_, " %08X", w);
        }
        std::fputc('\n', events_);
    }
    std::fflush(events_);
    return false;
}

void Audit::write(std::uint32_t address, std::uint32_t bytes, std::uint32_t, const char *) {
    const std::uint32_t end = address + std::max(bytes, 4u);
    for (Segment &s : segments_) {
        const std::uint32_t size = static_cast<std::uint32_t>(s.bytes.size());
        if (end <= s.base || address >= s.base + size) continue;
        const std::uint32_t from = std::max(address, s.base) - s.base, to = std::min(end, s.base + size) - s.base;
        for (std::uint32_t b = from / kBlock; b <= (to - 1) / kBlock; ++b) s.verified[b] = 0;
        ++s.writes;
    }
}

void Audit::syscall(std::uint32_t number, const char *name, std::uint32_t pc) {
    event(2, (static_cast<std::uint64_t>(number) << 32) | pc);
    ++syscalls_[{number, name ? name : "?"}];
}

void Audit::vu_upload(int unit, std::uint32_t address, const std::uint32_t *data, std::uint32_t count) {
    const std::uint64_t h = hash(data, count * 8u, address);
    vu_event(unit, 3, h);
    Upload &u = uploads_[{unit, h}];
    if (!u.count++) {
        u.address = address, u.bytes = count * 8, u.first_frame = ps2::frame_count();
        char name[64];
        std::snprintf(name, sizeof name, "/mpg_vu%d_%04X_%016llX.bin", unit, address, static_cast<unsigned long long>(h));
        if (std::FILE *f = std::fopen((o_.out + name).c_str(), "wb")) std::fwrite(data, 8, count, f), std::fclose(f);
    }
    code_dirty_[static_cast<std::size_t>(unit)] = true;
}

void Audit::vu_start(int unit, std::uint32_t address) {
    const auto n = static_cast<std::size_t>(unit);
    const std::uint8_t *code = unit ? ps2::g_vu1_code : ps2::g_vu0_code;
    const std::size_t size = unit ? sizeof ps2::g_vu1_code : sizeof ps2::g_vu0_code;
    if (code_dirty_[n]) {
        code_hash_[n] = hash(code, size);
        code_dirty_[n] = false;
    }
    vu_event(unit, 4, (static_cast<std::uint64_t>(unit) << 32) | address);
    Program &p = programs_[{unit, code_hash_[n], address & static_cast<std::uint32_t>(size - 1)}];
    if (!p.starts++) {
        p.first_frame = ps2::frame_count();
        char name[64];
        std::snprintf(name, sizeof name, "/vu%d_%016llX_%04X.bin", unit, static_cast<unsigned long long>(code_hash_[n]), address & static_cast<std::uint32_t>(size - 1));
        if (std::FILE *f = std::fopen((o_.out + name).c_str(), "wb")) std::fwrite(code, 1, size, f), std::fclose(f);
    }
    p.last_frame = ps2::frame_count();
    running_[n] = &p;
    started_[n] = host_ns();
}

void Audit::vu_end(int unit) {
    const auto n = static_cast<std::size_t>(unit);
    if (!running_[n]) return;
    const auto ns = static_cast<std::uint64_t>(host_ns() - started_[n]);
    running_[n]->ns += ns;
    running_[n]->max_ns = std::max(running_[n]->max_ns, ns);
    running_[n] = nullptr;
}

// Where the segments differ from the image, in whole blocks, each block once.
void Audit::compare_segments() {
    for (Segment &s : segments_) {
        const std::uint32_t size = static_cast<std::uint32_t>(s.bytes.size());
        const bool same = std::memcmp(ps2::g_ram + s.base, s.bytes.data(), size) == 0;
        if (same && !s.loaded) {
            s.loaded = true;
            std::fprintf(events_, "frame %llu: segment 0x%08X+0x%X equals the composed image byte for byte\n", static_cast<unsigned long long>(ps2::frame_count()), s.base, size);
        }
        if (same || !s.loaded) continue;
        for (std::uint32_t at = 0; at < size; at += kBlock) {
            const std::uint32_t n = std::min(kBlock, size - at);
            if (s.reported[at / kBlock] || std::memcmp(ps2::g_ram + s.base + at, s.bytes.data() + at, n) == 0) continue;
            std::uint32_t end = at;
            while (end < size && !s.reported[end / kBlock] &&
                   std::memcmp(ps2::g_ram + s.base + end, s.bytes.data() + end, std::min(kBlock, size - end)) != 0) {
                s.reported[end / kBlock] = 1;
                end += kBlock;
            }
            std::fprintf(events_, "frame %llu: 0x%08X..0x%08X no longer equals the image\n", static_cast<unsigned long long>(ps2::frame_count()), s.base + at, s.base + std::min(end, size));
            at = end - kBlock;
        }
    }
}

void Audit::vblank() {
    const std::uint64_t frame = ps2::frame_count();
    ps2::flush_vu_thread();
    merge();
    // Negative controls: the guard and the comparison of two runs must notice these.
    if (o_.corrupt_frame && frame == o_.corrupt_frame) {
        std::uint32_t hot = 0;
        std::uint64_t most = 0;
        for (const auto &[pc, n] : targets_)
            if (n > most) hot = pc, most = n;
        ps2::g_ram[hot] ^= 1;
        write(hot, 4, 0, "negative control");
        std::fprintf(events_, "frame %llu: NEGATIVE CONTROL, one bit of the code at 0x%08X flipped\n", static_cast<unsigned long long>(frame), hot);
    }
    if (o_.perturb_frame && frame == o_.perturb_frame) ps2::g_spr[0x3FFF] ^= 1;
    compare_segments();
    std::fprintf(frames_, "%s %016llx %llu\n", state_line().c_str(), static_cast<unsigned long long>(events_hash_), static_cast<unsigned long long>(events_count_));
    if (frame % 50 == 0) std::fflush(frames_), std::fflush(events_);
    if (o_.dump_ram_frame && frame == o_.dump_ram_frame)
        if (std::FILE *f = std::fopen((o_.out + "/ram.bin").c_str(), "wb")) std::fwrite(ps2::g_ram, 1, ps2::kRamSize, f), std::fclose(f);
}

void Audit::report() {
    const auto u = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
    std::fprintf(events_, "dispatches %llu, distinct targets %zu, stale code stops %llu\n", u(dispatches_), targets_.size(), u(stale_));
    for (const Segment &s : segments_) std::fprintf(events_, "segment 0x%08X: %llu guest writes into it\n", s.base, u(s.writes));
    std::fprintf(events_, "end: %s, frame %llu, cycles %llu\n", ps2::halt_reason().c_str(), u(ps2::frame_count()), u(ps2::now()));
    std::fclose(events_);
    std::fclose(frames_);
    if (std::FILE *f = std::fopen((o_.out + "/targets.txt").c_str(), "w")) {
        for (const auto &[pc, n] : targets_) std::fprintf(f, "%08X %llu\n", pc, u(n));
        std::fclose(f);
    }
    if (std::FILE *f = std::fopen((o_.out + "/syscalls.txt").c_str(), "w")) {
        for (const auto &[key, n] : syscalls_) std::fprintf(f, "0x%02X %s %llu\n", key.first, key.second.c_str(), u(n));
        std::fclose(f);
    }
    if (std::FILE *f = std::fopen((o_.out + "/vu.txt").c_str(), "w")) {
        std::fputs("upload unit address bytes hash count first_frame\n", f);
        for (const auto &[key, v] : uploads_) std::fprintf(f, "upload %d %04X %u %016llX %llu %llu\n", std::get<0>(key), v.address, v.bytes, u(std::get<1>(key)), u(v.count), u(v.first_frame));
        std::fputs("program unit code_hash entry starts first_frame last_frame host_ns max_ns\n", f);
        for (const auto &[key, v] : programs_)
            std::fprintf(f, "program %d %016llX %04X %llu %llu %llu %llu %llu\n", std::get<0>(key), u(std::get<1>(key)), std::get<2>(key), u(v.starts), u(v.first_frame), u(v.last_frame), u(v.ns), u(v.max_ns));
        std::fclose(f);
    }
}

}
