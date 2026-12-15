// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// The user's own disc: SHA-256, read-only ISO9660 access, module archive and its LZSS, and the program image.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <vector>

namespace t5::disc {

using Bytes = std::vector<std::uint8_t>;

class Sha256 {
public:
    void update(std::span<const std::uint8_t> data);
    std::string hex();  // finishes the hash

private:
    void block(const std::uint8_t *p);
    std::array<std::uint32_t, 8> h_{0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A, 0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19};
    std::array<std::uint8_t, 64> tail_{};
    std::uint64_t length_{};
};
std::string sha256(std::span<const std::uint8_t> data);

struct File {
    std::string name;
    std::uint32_t lba;
    std::uint32_t size;
};

// Root directory only: this disc has no other. Every size and extent is checked against the image.
class Iso {
public:
    explicit Iso(const std::filesystem::path &path);
    const std::vector<File> &files() const { return files_; }
    const File &file(const std::string &name) const;
    std::uint64_t size() const { return size_; }
    Bytes read(std::uint64_t offset, std::size_t count);
    Bytes read(const File &f) { return read(std::uint64_t{f.lba} * 2048u, f.size); }
    std::string sha256_whole();

private:
    std::ifstream in_;
    std::uint64_t size_{};
    std::vector<File> files_;
};

// LZSS of the module archive. Throws on any truncated stream, reference before the start or output over max_output.
// consumed: compressed bytes used, which must equal the declared size.
Bytes lzss_decode(std::span<const std::uint8_t> in, std::size_t max_output, std::size_t &consumed);

struct ArchiveEntry {
    std::uint32_t offset, size;
};
std::vector<ArchiveEntry> read_archive_index(std::span<const std::uint8_t> header, std::uint64_t archive_size);

// What this project was built for: Tekken 5, PAL, SCES_532.02.
inline constexpr const char *kIsoSha256 = "aeb8f1cf7cd2670538dfefb5947d2dbaffd68f70ec2a5122b2f5d6ff9f8d2cce";
inline constexpr const char *kBootSha256 = "bcbd96495f5cfe677ca9b17b75b959912755d54a03c3aed9ecb5d0290c4fc236";
inline constexpr const char *kMainSha256 = "6bbf1ddd3c38b3f27493bb16862c1fbbc57edda84986247ffd57216966d8b0d2";
inline constexpr const char *kSecondSha256 = "534afab7e1930017d0708a76020ad47b355c67b9281bd39c781a927c17427291";
inline constexpr std::uint32_t kMainAddress = 0x1F9F80, kSecondAddress = 0x4A8200;
// End of the EE code of each module: the last "jr ra" and its delay slot (tools/inventory.py), padding included.
inline constexpr std::uint32_t kMainCodeEnd = 0x38A890, kSecondCodeEnd = 0x536CB0;

struct Segment {
    std::string name;
    std::uint32_t address;
    Bytes bytes;
    bool executable;
};

struct GameImage {
    std::uint32_t entry;
    std::vector<Segment> segments;  // sorted, without overlaps
};

// Boot ELF plus modules 5 and 6 at their load addresses. Throws when a hash, a range or an overlap is not the expected.
GameImage compose_main_image(Iso &iso);
// The image as one ELF32 little-endian MIPS file, the input of the recompiler's analysis. Protected content:
// it only ever goes to an ignored directory.
Bytes to_elf(const GameImage &image);

}
