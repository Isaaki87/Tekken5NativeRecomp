// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "online.hpp"
#include "menu_text.hpp"
#include "rollback.hpp"

#include "../modes.hpp"
#include "../threads.hpp"
#include "region/edition.hpp"

#include "ironnet/sync/meter.hpp"

#include "ps2/memory.hpp"
#include "ps2/state_request.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <chrono>
#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <poll.h>
#include <thread>
#include <unistd.h>
#endif

namespace t5::play {
namespace {

// What a room of Tekken 5 plays with, inside the bytes that IronNet carries without reading them.
struct Rules {
    std::uint8_t language = 1;  // the console's: 1 en, 2 fr, 3 es, 4 de, 5 it
    std::uint8_t wide = 0;      // 16:9
    std::uint8_t roster = 1;    // every fighter open from the beginning
    std::int64_t clock = 0;     // the console's date, seconds since 1970
};
net::Terms pack(const Rules &r) {
    net::Terms t{r.language, r.wide, r.roster};
    std::memcpy(t.data() + 8, &r.clock, 8);
    return t;
}
std::optional<Rules> unpack(const net::Terms &t) {
    Rules r{t[0], t[1], t[2], 0};
    std::memcpy(&r.clock, t.data() + 8, 8);
    const bool good = r.language >= 1 && r.language <= 5 && r.wide <= 1 && r.roster <= 1 && r.clock >= 0 && r.clock < 4102444800 && !t[3] && !t[4] && !t[5] && !t[6] && !t[7];
    return good ? std::optional(r) : std::nullopt;
}
// Two who have found each other by chance: their language if it is the same, English if not; and the wide picture if both want it.
net::Terms agree(const net::Terms &host, const net::Terms &guest) {
    Rules r = unpack(host).value_or(Rules{});
    const Rules g = unpack(guest).value_or(Rules{});
    if (g.language != r.language) r.language = 1;
    if (!g.wide) r.wide = 0;
    return pack(r);
}

// The mode being played (3: VS BATTLE) and the count that opens the hidden fighters, in the game's memory. Found by comparing the memory in
// each of the modes; seen to hold from the selection to the end of a fight, in the pause and in the selection after it.
constexpr std::uint32_t kModeAt = region::kPal ? 0x003F8A9C : 0x00154A70, kVersus = 3;
constexpr std::uint32_t kRosterAt = region::kPal ? 0x003F8AD0 + 0x24 : 0x003E4530 + 0x24, kWholeRoster = 9;
// 1 from the presentation of a fight to its last pose, 0 in the selection and while loading; and where a round is: 1 and 2 the presentation,
// 4 "ready", 5 the fight itself, 8 the knock-out, 9 to 12 the replay and the winner. START only stops the game in 5 (pressed in every one of
// them, in both editions); in the presentation and the replay it skips them, and in the selection it chooses the clothes.
constexpr std::uint32_t kFightAt = region::kPal ? 0x001537A0 : 0x00155100, kRoundAt = region::kPal ? 0x00153B34 : 0x0015512C;
constexpr std::uint16_t kStartBit = 1u << kStart;
// Devil Jin is not in that count: the game opens him when Devil Within has been completed (bit 1 of a byte of the save, copied here).
constexpr std::uint32_t kDevilAt = region::kPal ? 0x00179128 : 0x001553C0, kDevilOpen = 2;
constexpr std::uint64_t kBegin = 1000;  // the selection is there, in both editions

// From the console without a card to the selection: "continue without a memory card", START through the film and the difficulty, VS BATTLE.
struct Step { std::uint64_t at; Button button; };
constexpr Step kWay[] = {{520, kLeft}, {560, kCross}, {700, kStart}, {800, kStart}, {880, kDown}, {900, kDown}, {920, kDown}, {960, kCross}};

std::mutex g_say;
void say(const std::string &line) {
    const std::lock_guard l(g_say);
    std::fprintf(stdout, "@%s\n", line.c_str());
    std::fflush(stdout);
    std::fprintf(stderr, "[net] %s\n", line.rfind("code ", 0) == 0 ? "code (not written here)" : line.c_str());
}

// What the launcher writes. It is only read when there is something: a read left waiting on this pipe would stop any process that inherits it
// (the renderer starts one to compile its shaders) at its very first step.
#ifdef _WIN32
class Orders {
public:
    Orders() : in_(GetStdHandle(STD_INPUT_HANDLE)) {
        if (in_ && in_ != INVALID_HANDLE_VALUE) SetHandleInformation(in_, HANDLE_FLAG_INHERIT, 0);
        SetStdHandle(STD_INPUT_HANDLE, nullptr);
    }
    bool next(std::string &line) {
        fill();
        const auto e = text_.find('\n');
        if (e == std::string::npos) return false;
        line = text_.substr(0, e);
        text_.erase(0, e + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return true;
    }
    bool gone() const { return end_ && text_.find('\n') == std::string::npos; }

private:
    void fill() {
        char b[512];
        DWORD n = 0;
        while (!end_ && text_.size() < 65536) {
            if (GetFileType(in_) == FILE_TYPE_PIPE && !PeekNamedPipe(in_, nullptr, 0, nullptr, &n, nullptr)) end_ = true;
            else if (GetFileType(in_) == FILE_TYPE_PIPE && !n) return;
            else if (!ReadFile(in_, b, sizeof b, &n, nullptr) || !n) end_ = true;
            else text_.append(b, n);
        }
    }
    HANDLE in_;
    std::string text_;
    bool end_ = false;
};
#else
// The same on Linux: the launcher's pipe is moved away from descriptor 0 (closed in any program started from here) and read only when poll says so.
class Orders {
public:
    Orders() : in_(fcntl(STDIN_FILENO, F_DUPFD_CLOEXEC, 3)) {
        const int null = open("/dev/null", O_RDONLY);
        if (null >= 0) dup2(null, STDIN_FILENO), close(null);
        if (in_ < 0) end_ = true;
    }
    ~Orders() {
        if (in_ >= 0) close(in_);
    }
    bool next(std::string &line) {
        fill();
        const auto e = text_.find('\n');
        if (e == std::string::npos) return false;
        line = text_.substr(0, e);
        text_.erase(0, e + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return true;
    }
    bool gone() const { return end_ && text_.find('\n') == std::string::npos; }

private:
    void fill() {
        char b[512];
        while (!end_ && text_.size() < 65536) {
            pollfd p{in_, POLLIN, 0};
            if (poll(&p, 1, 0) <= 0) return;  // nothing yet
            const ssize_t n = read(in_, b, sizeof b);
            if (n <= 0) end_ = true;
            else text_.append(b, static_cast<std::size_t>(n));
        }
    }
    int in_;
    std::string text_;
    bool end_ = false;
};
void Sleep(unsigned ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
std::uint64_t GetTickCount64() { return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
#endif

int number(const std::string &s, int least, int most, int otherwise) {
    if (s.empty() || s.size() > 6 || !std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); })) return otherwise;
    return std::clamp(std::stoi(s), least, most);
}

// This program, whole: two computers play together only with the same one.
std::uint64_t engine() {
#ifdef _WIN32
    std::wstring self(32768, L'\0');
    self.resize(GetModuleFileNameW(nullptr, self.data(), static_cast<DWORD>(self.size())));
    net::Block h;
    std::uint64_t v = 0;
    if (net::sha256_file(self, h)) std::memcpy(&v, h.data(), 8);
    return v;
#else
    std::ifstream in("/proc/self/exe", std::ios::binary);
    const std::string self((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::uint64_t v = 0;
    if (!self.empty()) {
        const net::Block h = net::sha256(net::view(self));
        std::memcpy(&v, h.data(), 8);
    }
    return v;
#endif
}
std::uint64_t game() {  // the disc this program was made from; check_disc() has looked at the player's
    const net::Block h = net::sha256(net::view(std::string(region::kDisc.boot_sha) + region::kDisc.main_sha + region::kDisc.second_sha));
    std::uint64_t v;
    std::memcpy(&v, h.data(), 8);
    return v;
}

// The registers and a 64th of the memory, another piece each frame: all of it goes by in a second, for a few hundredths of a millisecond.
std::uint64_t machine_hash(std::uint32_t frame) {
    constexpr std::size_t kPiece = ps2::kRamSize / 64;
    std::uint64_t h = 0x49524F4E4E4554ull, k = 0;
    const auto mix = [&](const std::uint8_t *p, std::size_t n) {
        for (std::size_t i = 0; i + 8 <= n; i += 8) { std::memcpy(&k, p + i, 8); h = (h ^ k) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; }
    };
    mix(reinterpret_cast<const std::uint8_t *>(ps2::g_cpu.r), sizeof ps2::g_cpu.r);
    mix(ps2::g_spr, ps2::kScratchpadSize);
    mix(ps2::g_ram + (frame % 64) * kPiece, kPiece);
    return h;
}

std::uint32_t guest(std::uint32_t at) {
    std::uint32_t v;
    std::memcpy(&v, ps2::g_ram + at, 4);
    return v;
}

bool in_round() { const std::uint32_t r = guest(kRoundAt); return r >= 3 && r <= 8; }

void give(int p, const net::Input &in) {
    ps2::set_pad_connected(p, true);
    ps2::set_pad_buttons(in.buttons, p);
    for (int a = 0; a < 4; ++a) ps2::set_pad_axis(a, in.axes[static_cast<std::size_t>(a)], p);
    for (int b = 0; b < kButtons; ++b) ps2::set_pad_pressure(b, 255, p);
}

using Wishes = std::map<std::string, std::string>;
// What the launcher wants, up to "go". false: it has gone.
bool listen(Orders &orders, Wishes &want) {
    for (std::string l;;) {
        if (orders.next(l)) {
            if (l == "go") return true;
            if (const auto e = l.find('='); e != std::string::npos) want[l.substr(0, e)] = l.substr(e + 1);
        } else if (orders.gone()) return false;
        else Sleep(5);
    }
}

net::Identity identity() {
    net::Identity id;
    id.title = net::kTekken5;
    id.edition = region::kPal ? 1 : 2;
    id.engine = engine();
    id.game = game();
    return id;
}

constexpr std::uint32_t kThisComputer = 0x7F000001;
std::uint16_t room_port(Wishes &want) { return static_cast<std::uint16_t>(number(want["port"], 1024, 65500, 5305)); }

// Who this player is for a meeting server: 32 bytes the launcher keeps. Without them, somebody new each time.
net::KeyPair myself(Wishes &want) {
    net::KeyPair k;
    const std::string &h = want["me"];
    net::Block b{};
    bool good = h.size() == 64;
    for (std::size_t i = 0; good && i < 64; ++i) {
        const char c = h[i];
        const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (v < 0) good = false;
        else b[i / 2] = static_cast<std::uint8_t>(b[i / 2] << 4 | v);
    }
    if (!good || !net::pair_from(b, k)) net::make_pair(k);
    return k;
}

const char *state_name(const net::DirectoryClient &d) {
    using S = net::DirectoryClient::State;
    switch (d.state()) {
    case S::in: return d.standing() == net::Standing::wait ? "wait" : d.standing() == net::Standing::no_relay ? "norelay" : d.standing() == net::Standing::other_game ? "other" : "in";
    case S::refused: return d.refusal() == 2 ? "version" : "full";
    case S::unreachable: return "down";
    default: return "calling";
    }
}
std::string server_text(const net::DirectoryClient &d) { return "server " + std::string(state_name(d)) + " " + std::to_string(d.online()) + " " + std::to_string(d.seeking()); }

// Where the local network is asked who is there.
std::vector<net::Address> everybody(bool local, std::uint16_t room) {
    std::vector<std::uint32_t> where = local ? std::vector<std::uint32_t>{kThisComputer} : net::local_broadcasts();
    if (!local) where.push_back(kThisComputer);  // another copy on this same computer
    std::vector<net::Address> all;
    for (const std::uint32_t ip : where) for (int i = 0; i <= net::kLookers; ++i) all.push_back({ip, static_cast<std::uint16_t>(room + i)});
    return all;
}

std::string method_text(const net::Decision &d) { return (d.method == net::Method::rollback ? "method rollback " : "method delay ") + std::to_string(d.delay) + " " + std::to_string(d.rollback); }

std::string line_text(const net::Session &s) {
    const net::LinkStats &l = s.line();
    const auto plan = s.phase() == net::Phase::playing ? std::optional(s.decision()) : s.plan();
    char b[96];
    std::snprintf(b, sizeof b, "line %.1f %.1f %.1f %d %d", l.rtt_ms, l.jitter_ms, l.loss * 100, l.samples, plan ? plan->delay : 0);
    return b;
}

}

// A match in which frames may be repeated. What is decided by looking at the console is noted for each frame, again when it is repeated, and counts
// once its buttons are sure: that is the same in both computers.
struct Online::Roll : Rewinder {
    struct Seen { bool fight = false, round = false, versus = false; };
    struct Tick { std::atomic<double> at{0}; std::atomic<int> repeated{0}; std::atomic<bool> fair{false}, fight{false}; };
    Roll(std::uint64_t first, std::uint64_t break_at) : Rewinder(first, {}), break_at(break_at) { begin(kMostBack); }
    std::uint64_t hash(std::uint32_t f) override {
        seen[f % 64] = {guest(kFightAt) != 0, in_round(), guest(kModeAt) == kVersus && !*mode_running()};
        if (f == break_at) ps2::g_ram[0x01F00000] ^= 1;
        return machine_hash(f);
    }
    // Neither player can stop a fight, and so neither can leave the mode from its pause.
    net::Both masked(std::uint32_t f, net::Both b) const {
        if (seen[f % 64].round) for (net::Input &i : b) i.buttons &= static_cast<std::uint16_t>(~kStartBit);
        return b;
    }
    void give(std::uint32_t f, const net::Both &in) override {
        const net::Both b = masked(f, in);
        for (int p = 0; p < 2; ++p) play::give(p, b[static_cast<std::size_t>(p)]);
        Rewinder::give(f, b);
    }
    void amend(std::uint32_t f, const net::Both &was, const net::Both &now) override { Rewinder::amend(f, masked(f, was), masked(f, now)); }
    bool unread(std::uint32_t f) override {
        const bool yes = Rewinder::unread(f);
        if (seen[f % 64].round) meter.asked(!yes);
        return yes;
    }
    void back(std::uint32_t f) override {
        const double t = net::now_ms();
        Rewinder::back(f);
        meter.back(net::now_ms() - t);
    }

    static constexpr int kMostBack = 2, kDrills = 8;
    std::uint64_t break_at;
    std::array<Seen, 64> seen{};
    net::Meter meter;
    net::Timeline line{*this, 0};
    net::Session *s = nullptr;  // while it is held
    const net::Timeline::Source source{[this] { return s->known(); }, [this](std::uint32_t f) { return s->guess(f); }};
    std::uint32_t told = 0, drilled = 0;
    double mark = 0, tick = 0, waited = 0;
    double cpu[2] = {};
    std::uint64_t again = 0;  // repeated up to the last tick
    std::array<Tick, 64> ticks;
    std::uint64_t shown = 0;  // the thread that shows
    double shown_at = 0;
    std::uint64_t all() const { return line.counters().repeated + line.counters().drills; }
};

Online::Online() = default;

Online::~Online() {
    if (roll_) {
        const auto &c = roll_->line.counters();
        const net::Capability k = roll_->meter.get();
        const auto u = [](std::uint64_t v) { return static_cast<unsigned long long>(v); };
        std::fprintf(stderr, "[net] late buttons put right %llu times without repeating and %llu repeating: %llu frames; %llu had been looked at; %llu measures\n", u(c.amended), u(c.backs), u(c.repeated), u(c.looked), u(c.drills));
        std::fprintf(stderr, "[net] this computer: frame %u us, repeated %u, going back %u, picture later %u; pictures late %u and buttons looked at too soon %u in 1000\n", k.frame_us, k.resim_us, k.restore_us, k.picture_us, k.late_pm, k.looked_pm);
    }
    if (frames_) std::fprintf(stderr, "[net] %llu frames; waited %.2f ms on average, %.1f at most, %llu frames over 4 ms; %llu packets sent, %.1f KB/s, %llu received, %llu dropped; chain %016llx\n",
                              static_cast<unsigned long long>(frames_), waited_ / static_cast<double>(frames_), longest_, static_cast<unsigned long long>(waits_), static_cast<unsigned long long>(link_.counters().sent),
                              static_cast<double>(link_.counters().bytes) / 1024 / (static_cast<double>(frames_) / 60), static_cast<unsigned long long>(link_.counters().received),
                              static_cast<unsigned long long>(link_.counters().rejected), static_cast<unsigned long long>(chain_));
    link_.stop();
    router_.close();
}

void Online::over(const std::string &why) {
    if (ended_) return;
    ended_ = true;
    say("end " + why);
}

// Why the session closed, in the launcher's words.
void Online::closed() {
    auto s = link_.hold();
    if (s->phase() != net::Phase::closed) return;
    const net::Bye b = s->bye().value_or(net::Bye::left);
    if (s->refusal() != net::Refusal::none) return over(std::string("refused ") + net::name(s->refusal()));
    if (b == net::Bye::desync) {
        over("desync");
        std::fprintf(stderr, "[net] the two consoles are different since frame %u of the match\n", s->desync_frame());
    } else over(b == net::Bye::lost ? "lost" : b == net::Bye::mode ? "mode" : s->bye_from_other() ? "other_left" : "left");
}

void Online::leave(net::Bye why) {
    link_.hold()->leave(net::now_ms(), why);
    closed();
}

std::unique_ptr<Online> Online::lobby() {
    std::unique_ptr<Online> o(new Online);
    Orders orders;
    Wishes want;
    if (!listen(orders, want)) return o->over("cancelled"), nullptr;
    o->host_ = want["role"] == "host";
    const bool quick = want["role"] == "quick";
    net::ServerLine server;
    const bool served = net::read(want["server"], server);
    net::KeyPair me;
    if (served) me = myself(want);
    const std::string scope = want["scope"];  // host: local (this computer alone), lan, internet
    net::Settings set;
    set.host = o->host_;
    set.id = identity();
    set.name = net::clean_name(want["name"]);
    const int asked = quick ? 0 : number(want["delay"], 0, net::kMaxDelay, 0);  // 0: the line decides
    set.fixed_delay = asked ? asked : -1;
    set.least_delay = o->host_ ? 1 : std::max(1, asked);  // the guest's own number is the least it wants
    if (Rewinder::known_places() && Rewinder::possible()) {
        set.wish = want["method"] == "rollback" ? net::Wish::rollback : want["method"] == "adaptive" ? net::Wish::adaptive : net::Wish::delay;
        set.grace = 1, set.most_back = Roll::kMostBack;
    }
    if (!set.id.engine) return o->over("program"), nullptr;
    net::Invite room;
    std::string error;
    net::Report wish;  // for the meeting server
    wish.id = set.id, wish.name = set.name, wish.version = net::clean_version(want["version"]);
    wish.hide = want["hide"] == "1";
    {
        static const std::map<std::string, std::uint8_t> kLanguages = {{"en", 1}, {"fr", 2}, {"es", 3}, {"de", 4}, {"it", 5}};
        const auto l = kLanguages.find(want["language"]);
        Rules r;
        r.language = l == kLanguages.end() ? std::uint8_t{1} : l->second;
        r.wide = want["aspect"] == "16:9";
        r.roster = 1;  // always, whatever each player has opened offline
        r.clock = std::time(nullptr);
        set.terms = pack(r);
        set.fits = [](const net::Terms &t) { return unpack(t).has_value(); };
        set.agree = agree;
    }
    const auto mine_at = [&](std::uint16_t port) { if (scope != "local") for (const std::uint32_t ip : net::local_addresses()) if (wish.local.size() < 3) wish.local.push_back({ip, port}); };
    std::string later;  // the invitation that goes straight here, for when the meeting server does not answer
    net::Invite through;
    if (quick) {
        net::Card c;
        c.place = net::Place::seeking, c.id = set.id, c.version = wish.version, c.name = set.name;
        if (!net::random_bytes(c.secret)) return o->over("crypto"), nullptr;
        const std::uint16_t first = room_port(want);
        std::vector<std::uint16_t> ports;
        for (int i = 1; i <= net::kLookers; ++i) ports.push_back(static_cast<std::uint16_t>(first + i));
        ports.push_back(first);
        wish.want = net::Want::quick;
        if (served) o->link_.reach(server, me, wish);
        if (!o->link_.seek(set, c, everybody(scope == "local", first), scope == "local" ? kThisComputer : 0u, ports, error)) return o->over(error), nullptr;
    } else if (o->host_) {
        std::uint16_t port = room_port(want);
        const std::uint32_t bind = scope == "local" ? kThisComputer : 0u;
        if (scope != "internet") {  // only a router opened by hand needs that one. With another, the invitation and the meeting server say which it is
            bool open = false;
            for (int i = 0; i <= net::kLookers && !open; ++i) {
                net::Udp u;
                if ((open = u.open(bind, static_cast<std::uint16_t>(port + i), error))) port = static_cast<std::uint16_t>(port + i);
            }
        }
        room.title = set.id.title, room.edition = set.id.edition;
        if (!net::random_bytes(room.secret)) return o->over("crypto"), nullptr;
        if (scope == "local") room.at = {{bind, port}};
        else {
            const auto mine = net::local_addresses();
            if (mine.empty()) return o->over("network"), nullptr;
            if (scope == "internet") {
                net::Address open;
                const bool given = !want["public"].empty();
                if (given && !net::parse_address(want["public"], port, open)) return o->over("address"), nullptr;
                if (want["upnp"] == "1") {
                    say("router");
                    o->router_ = net::open_router_port(mine[0], port);
                    say(o->router_.ok ? "router_ok" : "router_no");
                    if (!given && o->router_.ok && o->router_.public_ip && !net::is_private(o->router_.public_ip)) open = {o->router_.public_ip, port};
                }
                if (!open.ip) return o->over("address"), nullptr;  // no outside service is asked for it
                room.at.push_back(open);
            }
            for (const std::uint32_t ip : mine) if (room.at.size() < (scope == "internet" ? 2 : 3)) room.at.push_back({ip, port});
        }
        if (want["auto"] == "1") o->link_.keep();
        if (scope != "internet" && served) {
            wish.want = net::Want::room, wish.room = net::room_of(room.secret), wish.secret = room.secret;
            wish.place = want["listed"] == "1" ? net::Place::open : net::Place::closed;
            mine_at(port);
            o->link_.reach(server, me, wish);
            through.way = net::Way::meeting, through.title = set.id.title, through.edition = set.id.edition, through.server = net::server_mark(server.key), through.secret = room.secret;
        }
        if (scope != "internet") {  // seen on this network; a room for Internet is only for who has the invitation
            net::Card c;
            c.place = want["open"] == "1" ? net::Place::open : net::Place::closed;
            c.id = set.id, c.secret = room.secret, c.version = wish.version, c.name = set.name;
            o->link_.announce(c);
        }
        if (!o->link_.host(room, set, bind, port, error)) return o->over(error), nullptr;
        if (through.edition) later = net::write(room);
        else say("code " + net::write(room));
    } else {
        if (!net::read(want["code"], room, error)) return o->over(error), nullptr;
        if (room.title != set.id.title) return o->over("refused title"), nullptr;
        if (room.edition != set.id.edition) return o->over("refused edition"), nullptr;
        if (room.way != net::Way::direct) {
            if (!served || net::server_mark(server.key) != room.server) return o->over("server"), nullptr;
            wish.want = net::Want::enter, wish.room = room.room;
            o->link_.reach(server, me, wish);
        }
        const bool here = scope == "local" || (room.way == net::Way::direct && std::all_of(room.at.begin(), room.at.end(), [](const net::Address &a) { return net::is_loopback(a); }));
        if (!o->link_.join(room, set, here ? kThisComputer : 0u, error)) return o->over(error), nullptr;
    }
    const auto session = [&](const net::Secret &secret) {  // the same in both computers, to put their records side by side; nothing of the secret can be had from it
        net::Bytes b(secret.begin(), secret.end());
        b.push_back('r');
        say("session " + net::hex(net::View(net::sha256(b)).first(4)));
    };
    const bool open_room = o->host_ && want["auto"] == "1";
    const std::string idle = quick ? "seeking" : o->host_ ? "waiting" : "calling";
    say(idle);
    bool known = false, tried = false;
    int turn = 0;
    const double called = net::now_ms();
    double served_at = -1e9;
    std::string served_text;
    for (double told = -1e9;;) {
        for (std::string l; orders.next(l);) {
            if (l == "cancel") { o->leave(); return o->over("cancelled"), nullptr; }
            if (l == "start" && o->host_) o->link_.hold()->start();
            if (l.rfind("delay=", 0) == 0) {
                const int d = number(l.substr(6), 0, net::kMaxDelay, 0);
                o->link_.hold()->set_delay(d ? d : -1, o->host_ ? 1 : std::max(1, d));
            }
        }
        if (orders.gone()) { o->leave(); return o->over("cancelled"), nullptr; }  // the launcher is not there any more
        auto s = o->link_.hold();
        const net::Phase p = s->phase();
        if (p == net::Phase::playing || (p == net::Phase::closed && !quick && !open_room)) break;
        const double now = net::now_ms();
        if (o->link_.turn(s) != turn) turn = o->link_.turn(s), known = tried = false, say(idle);  // that one has gone; who comes next
        if (quick && !tried && o->link_.trying(s)) tried = true, say("found");
        if (const net::DirectoryClient *d = o->link_.directory(s)) {
            using S = net::DirectoryClient::State;
            if (std::string t = server_text(*d); now - served_at > 1000 && t != served_text) served_at = now, served_text = t, say(t);
            if (!later.empty() && (d->state() == S::in || d->state() == S::refused || d->state() == S::unreachable || now - called > 4500))
                say("code " + (d->state() == S::in ? net::write(through) : later)), later.clear();
            if (!o->host_ && !quick && p == net::Phase::greeting) {
                if (d->state() == S::unreachable || d->state() == S::refused) return s->leave(now), o->over("server_down"), nullptr;
                if (d->state() == S::in && d->standing() == net::Standing::no_room) return s->leave(now), o->over("no_answer"), nullptr;
                if (d->state() == S::in && d->standing() == net::Standing::no_relay) return s->leave(now), o->over("norelay"), nullptr;
            }
        }
        if (!known && p != net::Phase::greeting) {
            known = true;
            if (!s->peer_name().empty()) say("name " + s->peer_name());
            say(std::string("joined ") + (o->link_.same_computer(s) ? "here" : o->link_.local_peer(s) ? "near" : o->link_.relayed(s) ? "relay" : "far"));
        }
        if (known && now - told > 300 && s->line().samples >= 5) {
            told = now;
            say(line_text(*s));
            if (const auto d = s->plan(); d && *d != o->told_) o->told_ = *d, say(method_text(*d));
        }
        if (!o->host_ && !quick && p == net::Phase::greeting && now - called > 12000) break;  // the room is not there any more, or somebody is in it
        s.wait(20);
    }
    if (o->link_.hold()->phase() == net::Phase::greeting) return o->over("no_answer"), nullptr;
    {
        auto s = o->link_.hold();
        if (s->phase() == net::Phase::playing) {
            o->host_ = s->hosting();
            const Rules r = *unpack(s->terms());
            o->language_ = r.language, o->wide_ = r.wide, o->roster_ = r.roster, o->clock_ = r.clock;
            session(o->link_.secret(s));
            say("begin " + std::to_string(s->decision().delay));
            o->told_ = s->decision();
            say(method_text(o->told_));
            return o;
        }
    }
    o->closed();
    return nullptr;
}

int Online::look_around() {
    Orders orders;
    Wishes want;
    if (!listen(orders, want)) return 0;
    const bool local = want["scope"] == "local";
    const std::uint16_t room = room_port(want);
    net::Card me;
    me.id = identity(), me.version = net::clean_version(want["version"]), me.name = net::clean_name(want["name"]);
    std::uint64_t who = 0;
    std::array<std::uint8_t, 8> chance{};
    if (net::random_bytes(chance)) std::memcpy(&who, chance.data(), 8);
    // The first free of the ports where players are looked for; with none this one sees the rest and the rest do not see it until it asks.
    std::unique_ptr<net::Udp> udp;
    std::string error;
    bool open = false;
    for (int i = 1; i <= net::kLookers + 1 && !open; ++i) {
        udp = std::make_unique<net::Udp>();
        open = udp->open(local ? kThisComputer : 0u, i <= net::kLookers ? static_cast<std::uint16_t>(room + i) : std::uint16_t{0}, error);
    }
    if (!who || !open) { say("end network"); return 1; }
    const std::vector<net::Address> everyone = everybody(local, room);
    const auto own = net::local_addresses();
    const auto out_to = [&](const net::Address &to, const net::Bytes &b) { udp->send(to, b); };
    net::Nearby near_by(who, me, everyone, out_to);
    std::unique_ptr<net::DirectoryClient> far_;
    if (net::ServerLine server; net::read(want["server"], server)) {
        far_ = std::make_unique<net::DirectoryClient>(net::Lookup(server.host, server.port), server.key, myself(want), out_to);
        far_->wish.want = net::Want::look, far_->wish.id = me.id, far_->wish.name = me.name, far_->wish.version = me.version;
    }
    say("looking " + std::to_string(everyone.size() / (net::kLookers + 1)));
    net::Bytes d;
    net::Address from;
    static constexpr const char *kPlaces[] = {"open", "closed", "full", "playing", "player", "seeking"};
    for (double told = 0; !orders.gone();) {
        for (std::string l; orders.next(l);) if (l == "cancel") return 0;
        udp->wait(20);
        const double now = net::now_ms();
        for (int n = 0; n < 128 && udp->receive(d, from); ++n) if (!far_ || !far_->receive(net::now_ms(), d, from)) near_by.receive(net::now_ms(), d, from);
        near_by.tick(now);
        if (far_) far_->tick(now);
        if (now - told < 700) continue;
        told = now;
        // The whole list each time, closed with its count. The code of an open room is for the launcher only and is not written in any record.
        std::string out;
        std::size_t count = 0;
        const auto line = [&](std::uint64_t id, const char *place, int edition, net::Refusal match, double ping, const char *where, const std::string &code, const std::string &version, const std::string &name, std::uint32_t mark) {
            char b[220];
            std::snprintf(b, sizeof b, "@found %016llx %s %s %s %.1f %s %s %s %s ", static_cast<unsigned long long>(id), place, edition == 1 ? "pal" : "us", net::name(match), ping, where, code.c_str(), version.empty() ? "-" : version.c_str(), mark ? net::mark_text(mark).c_str() : "-");
            out += b + name + "\n";
            ++count;
        };
        std::vector<std::uint64_t> here_too;
        for (const net::Found &f : near_by.found()) {
            const net::Card &c = f.card;
            if (c.id.title != me.id.title) continue;  // the players of another game
            const bool here = net::is_loopback(f.at) || std::find(own.begin(), own.end(), f.at.ip) != own.end();
            std::string code = "-";
            if (c.place == net::Place::open) code = net::write({net::Way::direct, c.id.title, c.id.edition, {f.at}, c.secret}), here_too.push_back(net::room_of(c.secret));
            line(f.who, kPlaces[static_cast<int>(c.place)], c.id.edition, net::compare(me.id, c.id), f.ping, here ? "here" : "near", code, c.version, c.name, 0);
        }
        if (far_) {
            for (const net::Listed &l : far_->rooms()) {
                if (std::find(here_too.begin(), here_too.end(), l.room) != here_too.end()) continue;  // the same room, seen by both ways
                net::Invite i;
                i.way = net::Way::listed, i.title = me.id.title, i.edition = l.edition, i.server = far_->server(), i.room = l.room;
                line(l.room, "open", l.edition, l.match, l.ping, "far", net::write(i), l.version, l.name, l.mark);
            }
            out += "@" + server_text(*far_) + "\n";
        }
        out += "@list " + std::to_string(count) + "\n";
        std::fwrite(out.data(), 1, out.size(), stdout);
        if (std::fflush(stdout)) return 0;  // the launcher is not there
    }
    if (far_) far_->leave();
    return 0;
}

bool Online::prepare(std::uint64_t frame) {
    if (frame == 1) say("loading");
    if (link_.hold()->phase() == net::Phase::closed) return closed(), false;
    net::Input in;
    for (const Step &s : kWay) if (frame >= s.at && frame < s.at + 4) in.buttons |= static_cast<std::uint16_t>(1u << s.button);
    give(0, in);
    give(1, {});
    if (roster_ && frame == 900) {  // in both, or in neither; only in the memory of this console, which has no card
        std::memcpy(ps2::g_ram + kRosterAt, &kWholeRoster, 4);
        std::memcpy(ps2::g_ram + kDevilAt, &kDevilOpen, 4);
    }
    if (frame < kBegin) return true;
    if (guest(kModeAt) != kVersus) { leave(); over("script"); return false; }
    say("ready");
    if (link_.hold()->can_roll_back()) roll_ = std::make_unique<Roll>(frame, break_at), roll_->line.allow(link_.hold()->decision().rollback);
    playing_ = true;
    waiting_ = true;
    second_at_ = net::now_ms();
    return true;
}

double Online::ahead() {
    // The one ahead lets itself be caught, three hundredths of a frame at a time.
    return std::clamp(link_.hold()->lead(net::now_ms(), frame_) * 0.5, 0.0, 0.5);
}

bool Online::step(const PadState &mine, const std::atomic<bool> &quit) {
    if (quit) return leave(), false;
    if (guest(kModeAt) != kVersus || *mode_running()) return leave(net::Bye::mode), false;  // another mode, Devil Within and the arcade ones included
    // What follows reads the memory of the game, which is the same in both consoles: they decide the same.
    const bool fight = guest(kFightAt) != 0, round = in_round();
    if (fight != fight_) {
        fight_ = fight;
        fights_ += fight;
        std::fprintf(stderr, "[net] frame %u: fight %d %s\n", frame_, fights_, fight ? "begins" : "ends");
        calm_ = frame_;
    }
    if (host_ && !fight && (frame_ - calm_) % 180 == 60)  // in the selection, every three seconds: nobody may be measured in a hurry
        if (auto s = link_.hold(); const auto d = s->better()) s->order(*d);
    if (frame_ == break_at) ps2::g_ram[0x01F00000] ^= 1;
    const std::uint64_t h = machine_hash(frame_);
    chain_ = (chain_ ^ h) * 0x9E3779B97F4A7C15ull + frame_;
    if (frame_ % 300 == 0) std::fprintf(stderr, "[net] mark %u %016llx\n", frame_, static_cast<unsigned long long>(chain_));
    const net::Input in = pressed(mine);
    const double t0 = net::now_ms();
    std::array<net::Input, 2> both;
    {
        auto s = link_.hold();
        s->state_hash(frame_, h);
        if (const int was = s->decision().delay; s->settle(frame_, !fight)) {
            std::fprintf(stderr, "[net] frame %u: delay %d, was %d\n", frame_, s->decision().delay, was);
            changed_at_ = GetTickCount64();
            told_ = s->decision();
            say(method_text(told_));
        }
        s->put(t0, frame_, in);
        while (!s->ready(frame_) && s->phase() == net::Phase::playing) {
            s.wait(1);
            if (net::now_ms() - t0 > 250) waiting_ = true;
            if (quit) s->leave(net::now_ms());
        }
        if (s->phase() == net::Phase::playing) {
            both = s->take(frame_);
        }
    }
    // Neither player can stop a fight, and so neither can leave the mode from its pause.
    if (round) for (net::Input &i : both) i.buttons &= static_cast<std::uint16_t>(~kStartBit);
    if (link_.hold()->phase() != net::Phase::playing) return closed(), false;
    waiting_ = false;
    give(0, both[0]);
    give(1, both[1]);
    tally(t0, net::now_ms() - t0);
    return true;
}

net::Input Online::pressed(const PadState &mine) const {
    if (presses.empty()) return {mine.buttons, mine.axes};
    net::Input in;
    for (const ps2::Press &p : presses) if (frame_ >= p.frame && frame_ < p.frame + p.frames) in.buttons |= p.buttons;
    return in;
}

// A new frame has its buttons, after waiting w for them.
void Online::tally(double t0, double w) {
    const double now = t0 + w;
    last_wait_ = w;
    if (frame_++) {
        ++frames_, waited_ += w, longest_ = std::max(longest_, w);
        if (w > 4) ++late_, ++waits_;
    }
    if (now - second_at_ >= 1000) {
        second_at_ = now;
        quality_ = late_ >= 10 ? 2 : late_ >= 2 ? 1 : 0;
        const std::string line = line_text(*link_.hold());
        say("play " + line.substr(5) + " " + std::to_string(late_));
        late_ = 0;
    }
}

bool Online::repeating() const { return roll_ && roll_->line.repeating(); }

void Online::ended() {
    Roll &r = *roll_;
    const double now = net::now_ms();
    double most = now - r.mark;
    const double frames = static_cast<double>(1 + r.all() - r.again);
    for (int i = 0; i < 2; ++i) {  // the VU1 and the GS; with what was repeated, of which each frame is a part
        const double c = Runner::cpu_ms(i + 1);
        if (r.cpu[i] > 0) most = std::max(most, (c - r.cpu[i]) / frames);
        r.cpu[i] = c;
    }
    r.again = r.all();
    if (frame_ && fight_ && r.seen[(frame_ - 1) % 64].round) r.meter.frame(most);
}

bool Online::turn(const std::atomic<bool> &quit) {
    Roll &r = *roll_;
    const double t0 = net::now_ms();
    const bool fresh = !r.line.repeating();
    bool on = false;
    {
        auto s = link_.hold();
        r.s = &*s;
        if (fresh) {
            r.tick = t0, r.waited = 0;
            if (quit) s->leave(t0);
            std::uint32_t to; std::uint64_t unused;
            if (r.line.settled(r.source, to, unused))
                for (; r.told <= to && s->phase() == net::Phase::playing; ++r.told) {  // one by one: both computers then see the same in the same order
                    const std::uint32_t f = r.told;
                    const Roll::Seen &at = r.seen[f % 64];
                    const std::uint64_t h = r.line.hash_of(f);
                    chain_ = (chain_ ^ h) * 0x9E3779B97F4A7C15ull + f;
                    if (f % 300 == 0) std::fprintf(stderr, "[net] mark %u %016llx\n", f, static_cast<unsigned long long>(chain_));
                    s->state_hash(f, h);
                    if (!at.versus) { s->leave(t0, net::Bye::mode); break; }
                    if (at.fight != fight_) {
                        fight_ = at.fight, fights_ += at.fight, calm_ = f, r.drilled = 0;
                        std::fprintf(stderr, "[net] frame %u: fight %d %s\n", f, fights_, fight_ ? "begins" : "ends");
                    }
                    if (const net::Decision was = s->decision(); s->settle(f, !at.fight)) {
                        told_ = s->decision();
                        std::fprintf(stderr, "[net] frame %u: %s, was %s\n", f, method_text(told_).c_str(), method_text(was).c_str());
                        say(method_text(told_));
                        r.line.allow(told_.rollback);
                        changed_at_ = GetTickCount64();
                    }
                }
            if (!fight_ && frame_ > calm_ + 60) {  // the selection
                // Measures what it costs to repeat a frame, the same one: only the time it takes can be noticed, and here it is not.
                if (r.drilled < (fights_ ? 3u : static_cast<std::uint32_t>(Roll::kDrills)) && frame_ % 45 == 0) ++r.drilled, r.line.drill();
                if (frame_ % 180 == 90) {
                    s->set_capability(r.meter.get());
                    if (const auto d = host_ ? s->better() : std::nullopt) s->order(*d);
                }
            }
            s->put(t0, frame_, pressed(mine_));
        } else r.meter.repeated(t0 - r.mark);
        while (s->phase() == net::Phase::playing && !((!fresh || s->decision().method == net::Method::rollback || s->ready(frame_)) && r.line.step(r.source))) {
            const double w = net::now_ms();
            s.wait(1);
            r.waited += net::now_ms() - w;
            if (r.waited > 250) waiting_ = true;
            if (quit) s->leave(net::now_ms());
        }
        on = s->phase() == net::Phase::playing;
        r.s = nullptr;
        if (!r.line.repeating()) {  // the new frame is the one that runs now
            Roll::Tick &t = r.ticks[(ps2::frame_count() + 1) % 64];
            t.repeated = static_cast<int>(r.all() - r.again), t.fair = r.waited < 1, t.fight = fight_ && r.seen[frame_ % 64].round, t.at = r.tick + r.waited;
        }
        r.mark = net::now_ms();
    }
    if (!on) return closed(), false;
    if (fresh) {
        waiting_ = false;
        tally(t0, r.waited);
    }
    return true;
}

bool Online::first_time(std::uint64_t frame) { return !roll_ || frame > roll_->shown; }

void Online::shown(std::uint64_t frame, double card) {
    if (!roll_) return;
    Roll &r = *roll_;
    const Roll::Tick &t = r.ticks[frame % 64];
    const double now = net::now_ms();
    if (card > 0) r.meter.card(card);
    if (t.at > 0) r.meter.picture(now - t.at, t.repeated, now - r.shown_at, t.fair && frame == r.shown + 1, t.fight);
    r.shown = frame, r.shown_at = now;
}

void Online::ask_to_leave() { asked_at_ = GetTickCount64(); }
bool Online::asked() const { return asked_at_ && GetTickCount64() - asked_at_ < 3000; }

std::vector<std::string> Online::badge(const std::string &language) {
    const auto t = [&](const char *es) { return menu_text(es, language); };
    std::vector<std::string> out;
    if (!playing_) return {"IRONNET", t("PREPARANDO EL COMBATE...")};
    if (asked()) return {"IRONNET", t("REPITE PARA SALIR DEL ONLINE")};
    if (waiting_) return {"IRONNET", t("ESPERANDO AL OTRO JUGADOR...")};
    if (!full_ && GetTickCount64() - changed_at_ > 4000) return out;  // a new delay is always shown
    auto s = link_.hold();
    char b[96];
    static constexpr const char *kQuality[] = {"ESTABLE", "IRREGULAR", "MALA"};
    std::snprintf(b, sizeof b, "%.0f MS  ", s->line().rtt_ms);
    const net::Decision &d = s->decision();
    return {std::string("PING ") + b + t(kQuality[quality_]), d.method == net::Method::rollback ? "ROLLBACK " + std::to_string(d.delay) + "+" + std::to_string(d.rollback) : t("RETARDO ") + std::to_string(d.delay)};
}

}
