// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "disc/disc.hpp"

#include <algorithm>
#include <bit>
#include <cstring>
#include <stdexcept>
#if defined(__ANDROID__)
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
#endif

namespace t5::disc {

namespace {

constexpr std::uint32_t kSector = 2048;

// Little-endian reads with a bounds check; every offset here comes from a file.
template <typename T>
T le(std::span<const std::uint8_t> d, std::size_t at) {
    if (at > d.size() || d.size() - at < sizeof(T)) throw std::runtime_error("truncated data");
    T v = 0;
    for (std::size_t i = 0; i < sizeof(T); ++i) v = static_cast<T>(v | static_cast<T>(static_cast<T>(d[at + i]) << (8 * i)));
    return v;
}

template <typename T>
void put(Bytes &out, T v) {
    for (std::size_t i = 0; i < sizeof(T); ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

}

void Sha256::block(const std::uint8_t *p) {
    static constexpr std::uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
        0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
        0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
        0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
        0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = static_cast<std::uint32_t>(p[i * 4]) << 24 | static_cast<std::uint32_t>(p[i * 4 + 1]) << 16 | static_cast<std::uint32_t>(p[i * 4 + 2]) << 8 | p[i * 4 + 3];
    for (int i = 16; i < 64; ++i) {
        const std::uint32_t a = w[i - 15], b = w[i - 2];
        w[i] = w[i - 16] + w[i - 7] + (std::rotr(a, 7) ^ std::rotr(a, 18) ^ (a >> 3)) + (std::rotr(b, 17) ^ std::rotr(b, 19) ^ (b >> 10));
    }
    auto s = h_;
    for (int i = 0; i < 64; ++i) {
        const std::uint32_t t1 = s[7] + (std::rotr(s[4], 6) ^ std::rotr(s[4], 11) ^ std::rotr(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + k[i] + w[i];
        const std::uint32_t t2 = (std::rotr(s[0], 2) ^ std::rotr(s[0], 13) ^ std::rotr(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        s = {t1 + t2, s[0], s[1], s[2], s[3] + t1, s[4], s[5], s[6]};
    }
    for (std::size_t i = 0; i < 8; ++i) h_[i] += s[i];
}

void Sha256::update(std::span<const std::uint8_t> d) {
    std::size_t used = length_ % 64;
    length_ += d.size();
    while (!d.empty()) {
        if (!used && d.size() >= 64) {
            block(d.data());
            d = d.subspan(64);
            continue;
        }
        const std::size_t n = std::min(64 - used, d.size());
        std::memcpy(tail_.data() + used, d.data(), n);
        d = d.subspan(n);
        used += n;
        if (used == 64) {
            block(tail_.data());
            used = 0;
        }
    }
}

std::string Sha256::hex() {
    const std::uint64_t bits = length_ * 8;
    Bytes pad{0x80};
    while ((length_ + pad.size()) % 64 != 56) pad.push_back(0);
    for (int i = 7; i >= 0; --i) pad.push_back(static_cast<std::uint8_t>(bits >> (8 * i)));
    update(pad);
    std::string out;
    for (const std::uint32_t v : h_)
        for (int i = 28; i >= 0; i -= 4) out += "0123456789abcdef"[(v >> i) & 15u];
    return out;
}

std::string sha256(std::span<const std::uint8_t> data) {
    Sha256 h;
    h.update(data);
    return h.hex();
}

#if defined(__ANDROID__)
// Android: a disc from the system's picker is a descriptor, /proc/self/fd/<n>; a copy of it is read with pread (the name cannot
// always be opened again, and no position is shared with the runtime's reader).
Iso::Iso(const std::filesystem::path &path) {
    const std::string name = path.string();
    fd_ = name.rfind("/proc/self/fd/", 0) == 0 ? ::dup(std::atoi(name.c_str() + 14)) : ::open(name.c_str(), O_RDONLY | O_CLOEXEC);
    struct stat st{};
    if (fd_ < 0 || ::fstat(fd_, &st) != 0) throw std::runtime_error("cannot open the disc image");
    size_ = static_cast<std::uint64_t>(st.st_size);
#else
Iso::Iso(const std::filesystem::path &path) : in_(path, std::ios::binary) {
    if (!in_) throw std::runtime_error("cannot open the disc image");
    size_ = std::filesystem::file_size(path);
#endif
    const Bytes pvd = read(16u * kSector, kSector);
    if (pvd[0] != 1 || std::memcmp(pvd.data() + 1, "CD001", 5) != 0) throw std::runtime_error("not an ISO9660 image");
    const Bytes root = read(std::uint64_t{le<std::uint32_t>(pvd, 158)} * kSector, std::min(le<std::uint32_t>(pvd, 166), 1u << 20));
    for (std::size_t at = 0; at < root.size();) {
        const std::size_t length = root[at];
        if (!length) {  // records do not cross sectors
            at = (at / kSector + 1) * kSector;
            continue;
        }
        const std::span<const std::uint8_t> r = std::span(root).subspan(at, std::min(length, root.size() - at));
        if (r.size() < 34 || r[32] + 33u > r.size()) throw std::runtime_error("bad directory record");
        if (!(r[25] & 2u)) {
            File f{std::string(r.begin() + 33, r.begin() + 33 + r[32]), le<std::uint32_t>(r, 2), le<std::uint32_t>(r, 10)};
            f.name.resize(std::min(f.name.find(';'), f.name.size()));
            if (std::uint64_t{f.lba} * kSector + f.size > size_) throw std::runtime_error(f.name + " lies outside the image");
            files_.push_back(std::move(f));
        }
        at += length;
    }
}

const File &Iso::file(const std::string &name) const {
    for (const File &f : files_)
        if (f.name == name) return f;
    throw std::runtime_error("the disc has no " + name);
}

Bytes Iso::read(std::uint64_t offset, std::size_t count) {
    if (offset > size_ || size_ - offset < count) throw std::runtime_error("read outside the disc image");
    Bytes out(count);
#if defined(__ANDROID__)
    for (std::size_t done = 0; done < count;) {
        const ssize_t n = ::pread(fd_, out.data() + done, count - done, static_cast<off_t>(offset + done));
        if (n <= 0) throw std::runtime_error("short read");
        done += static_cast<std::size_t>(n);
    }
#else
    in_.clear();
    in_.seekg(static_cast<std::streamoff>(offset));
    in_.read(reinterpret_cast<char *>(out.data()), static_cast<std::streamsize>(count));
    if (static_cast<std::size_t>(in_.gcount()) != count) throw std::runtime_error("short read");
#endif
    return out;
}

#if defined(__ANDROID__)
Iso::~Iso() {
    if (fd_ >= 0) ::close(fd_);
}
#endif

std::string Iso::sha256_whole() {
    Sha256 h;
    for (std::uint64_t at = 0; at < size_;) {
        const Bytes b = read(at, static_cast<std::size_t>(std::min<std::uint64_t>(size_ - at, 8u << 20)));
        h.update(b);
        at += b.size();
    }
    return h.hex();
}

Bytes lzss_decode(std::span<const std::uint8_t> in, std::size_t max_output, std::size_t &consumed) {
    Bytes out;
    std::size_t at = 0;
    const auto next = [&] {
        if (at >= in.size()) throw std::runtime_error("LZSS: truncated stream");
        return in[at++];
    };
    const auto room = [&](std::size_t n) {
        if (max_output - out.size() < n) throw std::runtime_error("LZSS: output over the limit");
    };
    while (const unsigned first = next()) {
        // Seven operations per flag byte, low bit first; the highest set bit is the end mark.
        for (unsigned flags = first; flags != 1; flags >>= 1) {
            if (flags & 1u) {
                room(1);
                out.push_back(next());
                continue;
            }
            const unsigned hi = next(), lo = next();
            const std::size_t length = (hi >> 3) ? hi >> 3 : 32;
            const std::size_t code = ((hi & 7u) << 8) | lo, distance = code ? code : 2048;
            if (distance > out.size()) throw std::runtime_error("LZSS: reference before the start");
            room(length);
            for (std::size_t i = 0; i < length; ++i) out.push_back(out[out.size() - distance]);
        }
    }
    consumed = at;
    return out;
}

std::vector<ArchiveEntry> read_archive_index(std::span<const std::uint8_t> header, std::uint64_t archive_size) {
    const std::uint32_t count = le<std::uint32_t>(header, 0);
    if (!count || count > 255) throw std::runtime_error("archive: implausible entry count");
    std::vector<ArchiveEntry> out;
    std::uint64_t end = 4u + std::uint64_t{count} * 8u;
    for (std::uint32_t i = 0; i < count; ++i) {
        const ArchiveEntry e{le<std::uint32_t>(header, 4u + i * 8u), le<std::uint32_t>(header, 8u + i * 8u)};
        if (e.offset < end || std::uint64_t{e.offset} + e.size > archive_size) throw std::runtime_error("archive: entry out of order or outside the file");
        end = std::uint64_t{e.offset} + e.size;
        out.push_back(e);
    }
    return out;
}

template <const region::Disc &D>
GameImage compose_main_image(Iso &iso) {
    const Bytes boot = iso.read(iso.file(D.boot));
    if (sha256(boot) != D.boot_sha) throw std::runtime_error(std::string(D.boot) + " is not the supported executable");
    const File &archive = iso.file("TK5DATA3.BIN");
    const std::uint64_t base = std::uint64_t{archive.lba} * kSector;
    const auto index = read_archive_index(iso.read(base, kSector), archive.size);
    const auto module = [&](std::size_t i, const char *hash) {
        if (i >= index.size()) throw std::runtime_error("archive: missing module");
        const Bytes packed = iso.read(base + index[i].offset, index[i].size);
        std::size_t used = 0;
        Bytes out = lzss_decode(packed, 16u << 20, used);
        if (used != packed.size() || sha256(out) != hash) throw std::runtime_error("module " + std::to_string(i) + " does not decode to the expected image");
        return out;
    };

    GameImage image;
    if (boot.size() < 52 || std::memcmp(boot.data(), "\x7f" "ELF\x01\x01", 6) != 0) throw std::runtime_error("boot: not an ELF32");
    image.entry = le<std::uint32_t>(boot, 24);
    const std::size_t phoff = le<std::uint32_t>(boot, 28), phsize = le<std::uint16_t>(boot, 42), phnum = le<std::uint16_t>(boot, 44);
    for (std::size_t i = 0; i < phnum; ++i) {
        const std::size_t ph = phoff + i * phsize;
        const std::size_t offset = le<std::uint32_t>(boot, ph + 4), filesz = le<std::uint32_t>(boot, ph + 16);
        if (le<std::uint32_t>(boot, ph) != 1 || !filesz) continue;
        if (offset > boot.size() || boot.size() - offset < filesz) throw std::runtime_error("boot: segment outside the file");
        image.segments.push_back({"boot" + std::to_string(i), le<std::uint32_t>(boot, ph + 8), Bytes(boot.begin() + static_cast<std::ptrdiff_t>(offset), boot.begin() + static_cast<std::ptrdiff_t>(offset + filesz)),
                                  (le<std::uint32_t>(boot, ph + 24) & 1u) != 0});
    }
    // Code first, then data: only the code part is executable, so the analysis never reads data as instructions.
    const auto split = [&](const std::string &name, std::uint32_t address, const Bytes &b, std::uint32_t code_end) {
        const auto cut = b.begin() + static_cast<std::ptrdiff_t>(code_end - address);
        image.segments.push_back({name + ".text", address, Bytes(b.begin(), cut), true});
        image.segments.push_back({name + ".data", code_end, Bytes(cut, b.end()), false});
    };
    split("main", D.main_address, module(5, D.main_sha), D.main_code_end);
    split("second", D.second_address, module(6, D.second_sha), D.second_code_end);
    std::sort(image.segments.begin(), image.segments.end(), [](const Segment &a, const Segment &b) { return a.address < b.address; });
    for (std::size_t i = 0; i < image.segments.size(); ++i) {
        const Segment &s = image.segments[i];
        if (s.address + s.bytes.size() > (32u << 20)) throw std::runtime_error(s.name + " does not fit in RAM");
        if (i && image.segments[i - 1].address + image.segments[i - 1].bytes.size() > s.address) throw std::runtime_error(s.name + " overlaps " + image.segments[i - 1].name);
    }
    return image;
}
template GameImage compose_main_image<region::kPalDisc>(Iso &);
template GameImage compose_main_image<region::kUsDisc>(Iso &);

const region::Disc *edition_of(const Iso &iso) {
    for (const region::Disc *d : {&region::kPalDisc, &region::kUsDisc})
        for (const File &f : iso.files())
            if (f.name == d->boot) return d;
    return nullptr;
}

Bytes to_elf(const GameImage &image) {
    Bytes out{0x7F, 'E', 'L', 'F', 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    const auto count = static_cast<std::uint16_t>(image.segments.size());
    put<std::uint16_t>(out, 2);           // ET_EXEC
    put<std::uint16_t>(out, 8);           // EM_MIPS
    put<std::uint32_t>(out, 1);
    put<std::uint32_t>(out, image.entry);
    put<std::uint32_t>(out, 52);          // e_phoff
    put<std::uint32_t>(out, 0);           // e_shoff
    put<std::uint32_t>(out, 0x20924001);  // R5900
    for (const std::uint16_t v : {std::uint16_t{52}, std::uint16_t{32}, count, std::uint16_t{40}, std::uint16_t{0}, std::uint16_t{0}}) put(out, v);
    auto offset = static_cast<std::uint32_t>(52 + 32 * image.segments.size());
    for (const Segment &s : image.segments) {
        const auto size = static_cast<std::uint32_t>(s.bytes.size());
        for (const std::uint32_t v : {1u, offset, s.address, s.address, size, size, s.executable ? 7u : 6u, 16u}) put(out, v);
        offset += size;
    }
    for (const Segment &s : image.segments) out.insert(out.end(), s.bytes.begin(), s.bytes.end());
    return out;
}

}
