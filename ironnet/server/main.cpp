// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// ironnet-directory: the meeting server as a program. One process, one UDP port, no database, no web and nothing written but its own key.
// It needs neither the game nor anything of it.
#include "ironnet/server/server.hpp"
#include "ironnet/transport/udp.hpp"

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>

#include <chrono>

using namespace ironnet;

namespace {
std::atomic<bool> g_end{false};
constexpr const char *kHelp =
    "ironnet-directory [--name HOST] [--port 5310] [--key FILE] [--local] [--max 2000] [--per-address 8] [--relays 200] [--relay-mbit 50] [--titles 1,2,3] [--words FILE]\n"
    "  --name HOST    how players reach this computer: a name or an address; only to write the line they need\n"
    "  --key FILE     who this server is (made the first time: keep a copy, and keep it secret)\n"
    "  --local        only for this same computer (127.0.0.1), to try it out\n"
    "  --relays N     matches carried at once for who has no straight way (0: none); --relays-each 8: of one address; --relay-mbit: the most going out for all\n"
    "  --titles LIST  only for these games: 1 Tekken 5, 2 Tekken Tag Tournament, 3 Tekken 4 (any, if it is not given)\n"
    "  --words FILE   nicknames with any of these words, one a line, are not shown\n";

double now_ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

bool load_key(const std::filesystem::path &file, KeyPair &me) {
    Bytes b;
    if (std::filesystem::exists(file)) {
        std::ifstream f(file);
        std::string t;
        Block secret;
        if (!(f >> t) || !from_letters(t, 32, b) || b.size() != 32) return false;
        std::copy_n(b.begin(), 32, secret.begin());
        return pair_from(secret, me);
    }
    if (!make_pair(me)) return false;
    std::ofstream f(file);
#ifndef _WIN32
    std::filesystem::permissions(file, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
#endif
    f << letters(me.secret) << "\n";
    return static_cast<bool>(f.flush());
}

int number(const char *s, int least, int most) {
    char *end = nullptr;
    const long v = std::strtol(s, &end, 10);
    if (!*s || *end || v < least || v > most) { std::fprintf(stderr, "not valid: %s\n", s); std::exit(2); }
    return static_cast<int>(v);
}
}

int main(int argc, char **argv) {
    std::string name, key = "ironnet-directory.key", words;
    int port = kDirectoryPort;
    bool local = false;
    Limits limits;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--local") { local = true; continue; }
        if (i + 1 == argc) { std::fputs(kHelp, a == "--help" ? stdout : stderr); return a == "--help" ? 0 : 2; }
        const char *v = argv[++i];
        if (a == "--name") name = v;
        else if (a == "--key") key = v;
        else if (a == "--words") words = v;
        else if (a == "--titles") {
            for (std::string rest = v; !rest.empty();) {
                const auto comma = rest.find(',');
                limits.titles.push_back(static_cast<std::uint8_t>(number(rest.substr(0, comma).c_str(), 1, 255)));
                rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
            }
        }
        else if (a == "--port") port = number(v, 1, 65535);
        else if (a == "--max") limits.clients = static_cast<std::size_t>(number(v, 2, 20000));
        else if (a == "--relays") limits.relays = static_cast<std::size_t>(number(v, 0, 10000));
        else if (a == "--relays-each") limits.relays_each = number(v, 1, 10000);
        else if (a == "--relay-mbit") limits.relay_total = number(v, 1, 10000) * 125000.0;
        else if (a == "--per-address") limits.per_address = number(v, 1, 1000);
        else { std::fputs(kHelp, stderr); return 2; }
    }
    if (!words.empty()) {
        std::ifstream f(words);
        if (!f) { std::fprintf(stderr, "cannot read %s\n", words.c_str()); return 1; }
        for (std::string w; f >> w;) { for (char &c : w) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); limits.words.push_back(w); }
    }
    KeyPair me;
    if (!load_key(key, me)) { std::fprintf(stderr, "the key cannot be read or written: %s\n", key.c_str()); return 1; }
    Udp udp;
    std::string error;
    if (!udp.open(local ? 0x7F000001u : 0u, static_cast<std::uint16_t>(port), error)) { std::fprintf(stderr, "UDP port %d cannot be used (%s)\n", port, error.c_str()); return 1; }
    udp.room(4 << 20);
    std::signal(SIGINT, [](int) { g_end = true; });
    std::signal(SIGTERM, [](int) { g_end = true; });
    DirectoryServer server(me, limits, [&](const Address &to, const Bytes &b) { udp.send(to, b); });
    std::printf("IronNet Directory on UDP %d. Players write this line in the launcher (Online, More options, Meeting service):\n%s\n", port,
                write(ServerLine{name.empty() ? local ? "127.0.0.1" : "YOUR-ADDRESS" : name, static_cast<std::uint16_t>(port), me.open}).c_str());
    std::fflush(stdout);
    Bytes d;
    Address from;
    for (double told = now_ms(), ticked = 0; !g_end;) {
        udp.wait(20);
        const double now = now_ms();
        for (int n = 0; n < 2000 && udp.receive(d, from); ++n) server.receive(now, d, from);
        if (now - ticked >= 20) ticked = now, server.tick(now);
        if (now - told < 60000) continue;
        told = now;
        const auto s = server.stats();  // how many, never who
        char when[32];
        const std::time_t t = std::time(nullptr);
        std::tm utc{};
#ifdef _WIN32
        gmtime_s(&utc, &t);
#else
        gmtime_r(&t, &utc);
#endif
        std::strftime(when, sizeof when, "%Y-%m-%d %H:%M", &utc);
        std::printf("%s  players %zu, rooms %zu, seeking %zu; carrying %zu (%llu since the beginning, %.1f MB, %llu refused); meetings %llu, played %llu, failed %llu; packets %llu, dropped %llu, limited %llu\n", when, s.players, s.rooms, s.seeking, s.relays, static_cast<unsigned long long>(s.carried), static_cast<double>(s.carried_bytes) / 1e6, static_cast<unsigned long long>(s.refused), static_cast<unsigned long long>(s.meetings),
                    static_cast<unsigned long long>(s.played), static_cast<unsigned long long>(s.failed), static_cast<unsigned long long>(s.packets), static_cast<unsigned long long>(s.dropped), static_cast<unsigned long long>(s.limited));
        for (const auto &[title, n] : s.titles) std::printf("  game %d: %zu\n", title, n);
        std::fflush(stdout);
    }
    return 0;
}
