// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// t5disc verify <iso> [--full]     identify the disc and check the program it carries
// t5disc extract <iso> <dir>       write the analysis inputs (protected content: use private/, which is ignored)
#include "disc/disc.hpp"

#include <cstdio>
#include <cstring>
#include <exception>

using namespace t5::disc;

namespace {

void save(const std::filesystem::path &p, const Bytes &b) {
    std::ofstream out(p, std::ios::binary);
    out.write(reinterpret_cast<const char *>(b.data()), static_cast<std::streamsize>(b.size()));
    if (!out.flush()) throw std::runtime_error("cannot write " + p.string());
    std::printf("%s  %zu  %s\n", sha256(b).c_str(), b.size(), p.filename().string().c_str());
}

int run(int argc, char **argv) {
    const bool verify = argc >= 3 && !std::strcmp(argv[1], "verify"), extract = argc == 4 && !std::strcmp(argv[1], "extract");
    if (!verify && !extract) {
        std::fprintf(stderr, "usage: t5disc verify <iso> [--full] | t5disc extract <iso> <dir>\n");
        return 2;
    }
    Iso iso(argv[2]);
    if (verify) {
        for (const File &f : iso.files()) std::printf("lba %8u  %10u  %s\n", f.lba, f.size, f.name.c_str());
        if (argc == 4 && !std::strcmp(argv[3], "--full")) {
            const std::string h = iso.sha256_whole();
            std::printf("disc sha256 %s %s\n", h.c_str(), h == kIsoSha256 ? "OK" : "DIFFERENT");
            if (h != kIsoSha256) return 1;
        }
    }
    const GameImage image = compose_main_image(iso);
    for (const Segment &s : image.segments)
        std::printf("%-12s 0x%08X-0x%08zX %s\n", s.name.c_str(), s.address, s.address + s.bytes.size(), s.executable ? "x" : "-");
    if (verify) {
        std::printf("Tekken 5 PAL (SCES_532.02): supported\n");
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
    save(dir / "SCES_532.02.elf", iso.read(iso.file("SCES_532.02")));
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
