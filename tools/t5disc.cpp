// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// t5disc verify <iso> [--full]     identify the disc and check the program it carries
// t5disc extract <iso> <dir>       write the analysis inputs (protected content: use private/, which is ignored)
// t5disc vu <iso> <recipe> <dir>   put the VU1 programs back together from the disc (data/vu1_recipe.txt), for vurecomp
#include "disc/disc.hpp"

#include <cstdio>
#include <cstring>
#include <exception>
#include <map>
#include <sstream>

using namespace t5::disc;

namespace {

void save(const std::filesystem::path &p, const Bytes &b) {
    std::ofstream out(p, std::ios::binary);
    out.write(reinterpret_cast<const char *>(b.data()), static_cast<std::streamsize>(b.size()));
    if (!out.flush()) throw std::runtime_error("cannot write " + p.string());
    std::printf("%s  %zu  %s\n", sha256(b).c_str(), b.size(), p.filename().string().c_str());
}

// The files extract writes, kept in memory: the pieces the recipe names.
// The edition of the disc given: this tool knows both.
const t5::region::Disc &edition(const Iso &iso) {
    const t5::region::Disc *d = edition_of(iso);
    if (!d) throw std::runtime_error("neither SCES_532.02 nor SLUS_210.59 is on this disc");
    return *d;
}
GameImage compose(Iso &iso) {
    return &edition(iso) == &t5::region::kUsDisc ? compose_main_image<t5::region::kUsDisc>(iso) : compose_main_image<t5::region::kPalDisc>(iso);
}

std::map<std::string, Bytes> sources(Iso &iso) {
    std::map<std::string, Bytes> out;
    const File &archive = iso.file("TK5DATA3.BIN");
    const std::uint64_t base = std::uint64_t{archive.lba} * 2048u;
    const auto index = read_archive_index(iso.read(base, 2048), archive.size);
    for (std::size_t i = 0; i < 7 && i < index.size(); ++i) {
        const Bytes packed = iso.read(base + index[i].offset, index[i].size);
        std::size_t used = 0;
        out["module" + std::to_string(i) + ".bin"] = lzss_decode(packed, 16u << 20, used);
        if (used != packed.size()) throw std::runtime_error("module " + std::to_string(i) + ": trailing compressed bytes");
    }
    out["main_image.elf"] = to_elf(compose(iso));
    return out;
}

// The loader deciphers its unpacker (46 words) to another address, runs it once and wipes it. For eerecomp it goes as
// one more segment of the ELF, in the second program header, which the file leaves unused.
Bytes loader_with_unpacker(Bytes elf, const std::uint32_t kFrom, const std::uint32_t kTo) {
    constexpr std::uint32_t kSize = 46 * 4, kKey = 0xFF0FFF0Fu;
    const auto get = [&](std::size_t at) {
        if (at + 4 > elf.size()) throw std::runtime_error("TK5DATA4.BIN: too short");
        std::uint32_t v;
        std::memcpy(&v, elf.data() + at, 4);
        return v;
    };
    const std::uint32_t headers = get(28), offset = get(headers + 4), address = get(headers + 8), size = get(headers + 16);
    if (kFrom < address || kFrom + kSize > address + size) throw std::runtime_error("TK5DATA4.BIN: not the expected loader");
    Bytes routine(kSize);
    for (std::uint32_t i = 0; i < kSize; i += 4) {
        const std::uint32_t word = get(offset + kFrom - address + i) ^ kKey;
        std::memcpy(routine.data() + i, &word, 4);
    }
    while (elf.size() % 0x1000 != kTo % 0x1000) elf.push_back(0);
    const std::uint32_t segment[8] = {1, static_cast<std::uint32_t>(elf.size()), kTo, kTo, kSize, kSize, 7, 0x1000};
    std::memcpy(elf.data() + headers + 32, segment, sizeof segment);
    elf.insert(elf.end(), routine.begin(), routine.end());
    return elf;
}

int vu(Iso &iso, const std::filesystem::path &recipe, const std::filesystem::path &dir) {
    const auto src = sources(iso);
    std::ifstream in(recipe);
    if (!in) throw std::runtime_error("cannot read " + recipe.string());
    std::filesystem::create_directories(dir);
    std::string line, name, hash;
    Bytes code;
    int programs = 0;
    auto finish = [&] {
        if (name.empty()) return;
        if (sha256(code) != hash) throw std::runtime_error("VU program " + name + ": not the expected bytes (different disc?)");
        save(dir / (name + ".bin"), code);
        ++programs;
    };
    while (std::getline(in, line)) {
        std::istringstream words(line);
        std::string kind;
        words >> kind;
        if (kind == "program") {
            finish();
            std::size_t size = 16384;
            words >> name >> hash;
            if (!(words >> size)) size = 16384;  // VU1's; VU0's are written with 4096
            if (size != 16384 && size != 4096) throw std::runtime_error("recipe: bad line: " + line);
            code.assign(size, 0);
        } else if (kind == "run") {
            std::size_t dest = 0, offset = 0, length = 0;
            std::string file;
            words >> dest >> file >> offset >> length;
            const auto it = src.find(file);
            if (name.empty() || !words || it == src.end() || dest + length > code.size() || offset + length > it->second.size())
                throw std::runtime_error("recipe: bad line: " + line);
            std::memcpy(code.data() + dest, it->second.data() + offset, length);
        } else if (!kind.empty() && kind[0] != '#') {
            throw std::runtime_error("recipe: bad line: " + line);
        }
    }
    finish();
    std::printf("%d VU programs put back together\n", programs);
    return programs ? 0 : 1;
}

int run(int argc, char **argv) {
    if (argc == 5 && !std::strcmp(argv[1], "vu")) {
        Iso iso(argv[2]);
        return vu(iso, argv[3], argv[4]);
    }
    const bool verify = argc >= 3 && !std::strcmp(argv[1], "verify"), extract = argc == 4 && !std::strcmp(argv[1], "extract");
    if (!verify && !extract) {
        std::fprintf(stderr, "usage: t5disc verify <iso> [--full] | t5disc extract <iso> <dir> | t5disc vu <iso> <recipe> <dir>\n");
        return 2;
    }
    Iso iso(argv[2]);
    if (verify) {
        for (const File &f : iso.files()) std::printf("lba %8u  %10u  %s\n", f.lba, f.size, f.name.c_str());
        if (argc == 4 && !std::strcmp(argv[3], "--full")) {
            const std::string h = iso.sha256_whole();
            std::printf("disc sha256 %s %s\n", h.c_str(), h == edition(iso).iso_sha ? "OK" : "DIFFERENT");
            if (h != edition(iso).iso_sha) return 1;
        }
    }
    const GameImage image = compose(iso);
    const t5::region::Disc &disc = edition(iso);
    for (const Segment &s : image.segments)
        std::printf("%-12s 0x%08X-0x%08zX %s\n", s.name.c_str(), s.address, s.address + s.bytes.size(), s.executable ? "x" : "-");
    if (verify) {
        std::printf("%s (%s): supported\n", disc.name, disc.boot);
        return 0;
    }
    const std::filesystem::path dir = argv[3];
    std::filesystem::create_directories(dir);
    const File &archive = iso.file("TK5DATA3.BIN");
    const std::uint64_t base = std::uint64_t{archive.lba} * 2048u;
    const auto index = read_archive_index(iso.read(base, 2048), archive.size);
    for (std::size_t i = 0; i < 7 && i < index.size(); ++i) {
        const Bytes packed = iso.read(base + index[i].offset, index[i].size);
        std::size_t used = 0;
        const Bytes out = lzss_decode(packed, 16u << 20, used);
        if (used != packed.size()) throw std::runtime_error("module " + std::to_string(i) + ": trailing compressed bytes");
        save(dir / ("module" + std::to_string(i) + ".bin"), out);
    }
    // The programs Tekken 5 changes itself for, with the names host/modes.cpp knows them by.
    const std::filesystem::path programs = dir / "programs";
    std::filesystem::create_directories(programs);
    constexpr std::pair<int, const char *> kModes[] = {{0, "T1.BIN"}, {1, "T2.BIN"}, {2, "T3.BIN"}, {4, "DW.BIN"}};
    for (const auto &[i, name] : kModes) std::filesystem::copy_file(dir / ("module" + std::to_string(i) + ".bin"), programs / name, std::filesystem::copy_options::overwrite_existing);
    save(programs / "TK5DATA4.BIN", loader_with_unpacker(iso.read(iso.file("TK5DATA4.BIN")), disc.unpacker_from, disc.unpacker_to));
    save(dir / (std::string(disc.boot) + ".elf"), iso.read(iso.file(disc.boot)));
    save(dir / "main_image.elf", to_elf(image));
    return 0;
}

}

int main(int argc, char **argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception &e) {
        std::fprintf(stderr, "t5disc: %s\n", e.what());
        return 1;
    }
}
