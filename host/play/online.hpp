// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet in the game: a private match of "VS BATTLE" between two computers.
//
// Both consoles are switched on from nothing, with the same date, language and picture, and without a memory card: no save can be read,
// written or damaged. The same buttons take both to the VS character selection, out of sight; from there each frame is played with the
// buttons of both players, which is all that travels. Characters, handicap, stage, rounds and rematch are the game's own.
//
// Only exists with --online. Without it Arguments::online is null and the game does not pass through here.
#pragma once

#if T5_NO_ONLINE
// Android Preview 1: no IronNet (it needs OpenSSL, which Android does not offer). The same interface, with nothing behind it:
// Arguments::online is always null, lobby() never starts a match, and nothing of the offline game changes.
#include "input.hpp"
#include "ps2/system.hpp"

#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace t5::net {
enum class Bye { left };
}
namespace t5::play {

class Online {
public:
    static std::unique_ptr<Online> lobby() { return nullptr; }
    static int look_around() { return 0; }
    int language() const { return 1; }
    bool wide() const { return false; }
    std::int64_t clock() const { return 0; }
    std::vector<ps2::Press> presses;
    std::uint64_t break_at = ~0ull;
    bool playing() const { return false; }
    bool prepare(std::uint64_t) { return false; }
    double ahead() { return 0; }
    bool step(const PadState &, const std::atomic<bool> &) { return false; }
    double waited() const { return 0; }
    void leave(net::Bye = net::Bye::left) {}
    int player() const { return 0; }
    bool may_repeat() { return false; }
    bool rolling() const { return false; }
    bool repeating() const { return false; }
    void ended() {}
    void hand(const PadState &) {}
    bool turn(const std::atomic<bool> &) { return false; }
    bool first_time(std::uint64_t) { return true; }
    void shown(std::uint64_t, double) {}
    std::vector<std::string> badge(const std::string &) { return {}; }
    void toggle() {}
    void ask_to_leave() {}
    bool asked() const { return false; }
};

}
#else

#include "input.hpp"
#include "ironnet/link/link.hpp"
#include "ironnet/transport/router.hpp"

#include "ps2/system.hpp"

#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace t5 {
namespace net = ironnet;
}
namespace t5::play {

class Online {
public:
    // Talks to the launcher: what it wants arrives on the standard input (never on the command line, which every program can see), and what
    // happens goes to the standard output, a line starting with "@" each. Returns when the match begins; null: it did not, and why was said.
    static std::unique_ptr<Online> lobby();
    ~Online();
    // The launcher looks for rooms and players on this local network: no console, no disc and no window. Until the launcher closes its side.
    static int look_around();

    int language() const { return language_; }  // what the room plays with
    bool wide() const { return wide_; }
    std::int64_t clock() const { return clock_; }
    std::vector<ps2::Press> presses;       // tests: this player's buttons, by frame of the match
    std::uint64_t break_at = ~0ull;        // test: one bit of this console goes wrong at that frame

    // Emulation thread.
    bool playing() const { return playing_; }
    bool prepare(std::uint64_t frame);     // until the selection. false: the match is over before it began
    double ahead();                        // milliseconds to add to this frame, for the other to catch up
    bool step(const PadState &mine, const std::atomic<bool> &quit);  // gives both players' buttons to the game. false: the match is over
    double waited() const { return last_wait_; }  // milliseconds, in the last step()
    void leave(net::Bye why = net::Bye::left);
    int player() const { return host_ ? 0 : 1; }

    // Window thread.
    // IronNet Rollback, when both players allow it. The match then goes on in turn(), between two frames, and not in step(). With it some frames
    // run twice: of a repeated one nothing is heard or shown.
    bool may_repeat() { return link_.hold()->can_roll_back(); }  // from the lobby on
    bool rolling() const { return roll_ != nullptr; }
    bool repeating() const;                // emulation thread: the frame running now, or the one that has just ended, is a repeated one
    void ended();                          // a new frame has ended
    void hand(const PadState &mine) { mine_ = mine; }
    bool turn(const std::atomic<bool> &quit);  // false: the match is over
    bool first_time(std::uint64_t frame);  // the thread that shows: this picture has not been shown before
    void shown(std::uint64_t frame, double card_ms);  // and now it has; card_ms: what the graphics card needs for one, 0: not known

    std::vector<std::string> badge(const std::string &language);  // what is shown over the game
    void toggle() { full_ = !full_; }
    void ask_to_leave();                   // shows how
    bool asked() const;                    // a moment ago

private:
    Online();
    struct Roll;
    void tally(double t0, double waited);
    net::Input pressed(const PadState &mine) const;
    void told_method();
    void over(const std::string &why);
    void closed();
    net::Link link_;
    std::unique_ptr<Roll> roll_;
    PadState mine_;
    net::Decision told_{net::Method::delay, net::kUnknown, 0};
    net::RouterPort router_;
    int language_ = 1;
    bool wide_ = false, roster_ = true;
    std::int64_t clock_ = 0;
    bool host_ = false, ended_ = false;
    std::atomic<bool> playing_{false}, full_{true}, waiting_{false};
    std::atomic<std::uint64_t> asked_at_{0}, changed_at_{0};
    bool fight_ = false;
    int fights_ = 0;
    std::uint32_t calm_ = 0;  // the frame the last fight ended or began
    std::uint32_t frame_ = 0;
    std::uint64_t chain_ = 0;
    double second_at_ = 0;
    int late_ = 0;
    std::atomic<int> quality_{0};  // 0 good, 1 irregular, 2 bad: of the last second
    std::uint64_t waits_ = 0, frames_ = 0;
    double waited_ = 0, longest_ = 0, last_wait_ = 0;
};

}
#endif
