// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
#include "protocol.hpp"

#include <cstring>

namespace t5::net {

Refusal compare(const Identity &a, const Identity &b) {
    if (a.protocol != b.protocol) return Refusal::protocol;
    if (a.edition != b.edition) return Refusal::edition;
    if (a.cheats || b.cheats) return Refusal::cheats;
    if (a.engine != b.engine) return Refusal::engine;
    if (a.game != b.game) return Refusal::game;
    return Refusal::none;
}

const char *name(Refusal r) {
    static constexpr const char *kNames[] = {"none", "protocol", "edition", "engine", "game", "cheats", "connection", "terms"};
    return r <= Refusal::terms ? kNames[static_cast<int>(r)] : "protocol";
}

namespace {

struct Writer {
    std::vector<std::uint8_t> b;
    template <typename T> void put(T v) { const auto n = b.size(); b.resize(n + sizeof v); std::memcpy(b.data() + n, &v, sizeof v); }
};

struct Reader {
    std::span<const std::uint8_t> b;
    bool ok = true;
    template <typename T> T get() {
        T v{};
        if (b.size() < sizeof v) { ok = false; return v; }
        std::memcpy(&v, b.data(), sizeof v);
        b = b.subspan(sizeof v);
        return v;
    }
};

// The same list of fields both ways, so that they can never disagree. Fields are written one by one: no padding, no pointers.
template <typename S, typename P> void decision(S &&s, P &d) { s(d.method); s(d.delay); s(d.rollback); }

template <typename S, typename P>
void fields(S &&s, P &p) {
    switch (p.type) {
    case Type::hello:
        s(p.id.protocol);  // first, and where it will always be: another version says at least which one it is
        s(p.host); s(p.heard); s(p.id.edition); s(p.id.cheats); s(p.id.engine); s(p.id.game);
        s(p.cap.frame_us); s(p.cap.resim_us); s(p.cap.restore_us);
        s(p.terms.language); s(p.terms.wide); s(p.terms.roster); s(p.terms.clock); s(p.least); s(p.name); decision(s, p.plan);
        break;
    case Type::refuse: case Type::bye: s(p.reason); break;
    case Type::ping: case Type::pong: s(p.seq); break;
    case Type::propose: case Type::accept: s(p.match); decision(s, p.decision); break;
    case Type::want_rematch: s(p.match); break;
    case Type::input: s(p.match); s(p.ack); s(p.first); s(p.hash_frame); s(p.hash); s(p.lead); break;
    }
}

}

std::vector<std::uint8_t> encode(const Packet &p) {
    Writer w;
    w.put(static_cast<std::uint8_t>(p.type));
    fields([&](const auto &v) {
        using T = std::remove_cvref_t<decltype(v)>;
        if constexpr (std::is_same_v<T, bool>) w.put(static_cast<std::uint8_t>(v));
        else if constexpr (std::is_enum_v<T>) w.put(static_cast<std::uint8_t>(v));
        else w.put(v);
    }, p);
    if (p.type == Type::input) {
        w.put(static_cast<std::uint8_t>(p.inputs.size()));
        for (const Input &i : p.inputs) {
            w.put(i.buttons);
            for (const std::uint8_t a : i.axes) w.put(a);
            w.put(i.delay);
        }
    }
    return std::move(w.b);
}

bool decode(std::span<const std::uint8_t> d, Packet &p) {
    if (d.empty() || d.size() > kMaxPacket) return false;
    Reader r{d};
    const auto type = r.get<std::uint8_t>();
    if (type < 1 || type > static_cast<std::uint8_t>(Type::bye)) return false;
    p = {};
    p.type = static_cast<Type>(type);
    fields([&](auto &v) {
        using T = std::remove_cvref_t<decltype(v)>;
        if constexpr (std::is_same_v<T, bool>) v = r.get<std::uint8_t>() != 0;
        else if constexpr (std::is_enum_v<T>) {
            const auto raw = r.get<std::uint8_t>();
            if (raw > static_cast<std::uint8_t>(Method::rollback)) r.ok = false;
            v = static_cast<T>(raw);
        } else v = r.get<T>();
    }, p);
    if (p.type == Type::hello && r.ok && p.id.protocol != kProtocol) return true;  // the rest is written as that version does
    if (p.type == Type::input) {
        const std::size_t n = r.get<std::uint8_t>();
        if (n > kMaxInputs || r.b.size() != n * 7) return false;
        p.inputs.resize(n);
        for (Input &i : p.inputs) {
            i.buttons = r.get<std::uint16_t>();
            for (std::uint8_t &a : i.axes) a = r.get<std::uint8_t>();
            i.delay = r.get<std::uint8_t>();
        }
    }
    return r.ok && r.b.empty();
}

}
