// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// IronNet: a private match between two computers. Both run the whole game with the same buttons; only the buttons travel.
// No sockets, clock or threads: whoever uses it gives it the time and the packets, so a test can be exact about both.
#pragma once

#include "ironnet/session/protocol.hpp"
#include "ironnet/sync/plan.hpp"

#include <functional>
#include <optional>

namespace ironnet {

// lobby: both know each other and the line is being measured; the host says when to begin.
enum class Phase { greeting, lobby, agreeing, playing, closed };

struct Settings {
    bool host = false;
    Identity id;
    Capability cap;
    Terms terms;                  // the host's
    int least_delay = 0;          // what this player asks for at least; the larger of the two counts
    int fixed_delay = -1;         // below 0: decided by the line
    Wish wish = Wish::delay;      // how this player wants to play; together() says what comes of both
    int grace = 0, most_back = 2; // of this game and its program: see Allowed. The same in every copy of it
    int pings = 40;               // answers wanted before the line is known
    double lost_after_ms = 8000;
    std::string name;             // what this player wants to be called
    bool neutral = false;         // the host of two who have found each other by chance: the terms come from both, as agree() says
    // The adapter of the game. fits: these terms, which came from a stranger, can be played. agree: between what each of the two would like.
    std::function<bool(const Terms &)> fits;
    std::function<Terms(const Terms &host, const Terms &guest)> agree;
};

class Session {
public:
    using Send = std::function<void(const std::vector<std::uint8_t> &)>;
    Session(const Settings &s, Send send);

    void receive(double now, std::span<const std::uint8_t> data);
    void tick(double now);  // every few milliseconds: repeats what may have been lost

    // Playing. Frames count from 0 in each match. Once per frame: put() the buttons of this player, which are played decision().delay
    // frames later; then run it as sync/timeline.hpp says with source(), or wait until ready() and take() those of both (host first).
    void put(double now, std::uint32_t frame, const Input &mine);
    // The lobby.
    bool measured() const { return line_.samples >= s_.pings; }
    bool hosting() const { return s_.host; }
    void set_delay(int fixed, int least) { s_.fixed_delay = fixed, s_.least_delay = least; }  // before the match
    void start() { start_ = true; }                 // the host: begin as soon as the line is known
    std::optional<Decision> plan() const;           // how it would be played now
    const std::string &peer_name() const { return peer_name_; }  // as the other wrote it, already clean; may be empty
    const Terms &terms() const { return s_.terms; }  // the guest: valid from the lobby on

    bool ready(std::uint32_t frame) const { return phase_ == Phase::playing && frame < theirs_; }
    std::array<Input, 2> take(std::uint32_t frame) const;
    std::uint32_t known() const { return theirs_; }       // the other's buttons are here for every frame before this one
    std::array<Input, 2> guess(std::uint32_t frame) const;  // take(); for a frame that is not here yet, as if the other kept the last ones pressed
    // IronNet Adaptive, without stopping, for the time between two fights and never in one. The order travels inside the host's own buttons, so
    // it is read in the same frame of both consoles and no answer can be lost. settle(), before put(), looks at what was ordered in the frames
    // already sure, and puts it in force, or not if this is not the moment: "allowed" has to come from the console as it was with sure buttons.
    std::optional<Decision> better() const;  // the host: what the line and the computers ask for now, if it is not what is being played
    void order(const Decision &d) { if (s_.host && d.delay <= kMaxDelay && (d.method == Method::delay || can_roll_back())) order_ = order_of(d); }
    bool settle(std::uint32_t sure, bool allowed);  // sure: every frame before it has run with the real buttons. true: something changes from here on
    void set_capability(const Capability &c) { s_.cap = c; }  // measured again while playing; the other is told
    const Capability &peer_capability() const { return peer_cap_; }
    bool can_roll_back() const { return wish() != Wish::delay; }
    Wish wish() const { return together(s_.wish, peer_wish_); }
    double changes() const { return busiest_ * 60000 / (kBusy * kFrameMs); }  // times a minute that the busier player presses or lets go
    void state_hash(std::uint32_t frame, std::uint64_t hash);  // of the machine before that frame; both must be equal

    // Frames this computer is ahead of the other (below 0: behind), for the one ahead to slow down a little instead of waiting in jerks.
    double lead(double now, std::uint32_t frame);

    void want_rematch(double now);
    void leave(double now, Bye reason = Bye::left);

    Phase phase() const { return phase_; }
    int match() const { return match_; }  // grows when a new match begins
    const Decision &decision() const { return decision_; }
    const LinkStats &line() const { return line_; }
    Refusal refusal() const { return refusal_; }
    std::optional<Bye> bye() const { return bye_; }
    bool bye_from_other() const { return bye_other_; }
    std::uint32_t desync_frame() const { return desync_frame_; }
    std::uint64_t rejected() const { return rejected_; }  // packets dropped for not being valid

private:
    static constexpr std::uint32_t kRing = 256;
    struct Hash { std::uint32_t frame = ~0u; std::uint64_t value = 0; };
    void send(const Packet &p);
    void ping(double now);
    void send_inputs(double now);
    void hello(double now);
    void refuse(Refusal r);
    void close(Bye reason, bool other);
    void begin(int match, const Decision &d);
    void propose(double now, int match);
    void measure();
    void check(std::uint32_t frame);
    void count(std::uint32_t known);

    Settings s_;
    Send send_;
    Phase phase_ = Phase::greeting;
    bool known_ = false, start_ = false;  // known_: the other has said who it is
    Capability peer_cap_;
    std::string peer_name_;
    Wish peer_wish_ = Wish::delay;
    bool tried_ = false;  // adaptive: it was played by rollback and left. Not again in this match, or it would come and go
    // The changes of each player in the last kBusy frames, and the most there have been.
    static constexpr std::uint32_t kBusy = 240;
    std::array<std::uint32_t, 2> changes_{};
    std::uint32_t counted_ = 0;
    double busiest_ = 0;
    Allowed allowed() const { return {wish() == Wish::adaptive && tried_ ? Wish::delay : wish(), s_.grace, s_.most_back, busiest_ ? changes() : 300}; }
    int peer_least_ = 0;
    Decision host_plan_{Method::delay, kUnknown, 0};
    double last_heard_ = -1, last_sent_ = -1e9;
    // pings: the last ones, by their number
    static constexpr std::uint32_t kPings = 128;
    struct Ping { std::uint32_t seq = ~0u; double at = 0, rtt = -1; };
    std::array<Ping, kPings> pings_;
    std::uint32_t pings_sent_ = 0;
    double last_ping_ = -1e9;
    LinkStats line_;
    // match
    int match_ = -1;
    Decision decision_, proposed_;
    int proposed_match_ = -1;
    std::array<Input, kRing> my_, their_;
    std::uint8_t order_ = 0;
    std::uint32_t settled_ = 0;  // the orders of the frames before this one have been looked at
    std::uint32_t mine_ = 0, theirs_ = 0, acked_ = 0;  // frames known without a gap: of each player, and of mine by the other
    std::array<bool, kRing> have_{};
    std::array<Hash, kRing> my_hash_, their_hash_;
    std::uint32_t last_hash_ = ~0u;
    double my_lead_ = 0, their_lead_ = 0;
    double top_ = -1, top_at_ = 0;  // the other's frame, and when it was heard
    bool want_ = false, other_wants_ = false;
    Refusal refusal_ = Refusal::none;
    std::optional<Bye> bye_;
    bool bye_other_ = false;
    std::uint32_t desync_frame_ = ~0u;
    std::uint64_t rejected_ = 0;
};

}
