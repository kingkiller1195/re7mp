#pragma once
// (13.24) THE LOBBY FOR UP TO 4 PLAYERS (experimental, alpha channel only; design: docs/superpowers/specs/2026-12-21-four-player-lobby-design.md).
//
// The host is the hub: every joiner talks only to the host, as in a two-player game. Exe to exe (never handed to the script, and an older exe hands an
// unknown kind to the script, which has no handler for it and drops it):
//   kMsgRoster  host -> every joiner: who is in, who hosts, who hosts NEXT (picked at random by the host whenever the members change). A joiner answers
//               with "roster-hello|1" once, so the host knows that exe can take part (an older one stays the two-player partner it always was).
//   kMsgKick    host -> one player: "you are removed". That exe stops its link; the host also refuses that player until its session ends.
// When the host is gone for kHostGoneMs every joiner applies the same NEXT host from the last roster, so they agree without a vote.
// Pure text and choices: nothing here talks to Steam, to sockets or to windows (tests/core_tests.cpp covers it).
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "invite.hpp"  // invite_encode_name / invite_decode_name: a name without '|' or '~'
#include "lobby.hpp"

namespace re7mp {

constexpr uint16_t kMsgRoster = 65004;
constexpr uint16_t kMsgKick = 65005;
constexpr int kMaxPlayers = 4;            // the host and 3 joiners
constexpr int kHostGoneMs = 30000;        // the host silent this long = left: the next host takes over (a short drop is not a leave)
constexpr int kJoinerGoneMs = 30000;      // a joiner (not the two-player partner) silent this long leaves the lobby and frees the slot
constexpr char kRosterHello[] = "roster-hello|1";

struct RosterEntry {
    uint64_t id = 0;
    std::string name;
};
struct Roster {
    uint32_t epoch = 0;
    uint64_t host = 0;
    uint64_t next = 0;  // 0 = nobody (a lobby of one or two)
    std::vector<RosterEntry> members;
};

// "roster|1|<epoch>|<host>|<next>|<id>~<name>|<id>~<name>..." (names percent-encoded, so neither '|' nor '~' is in them)
inline std::string roster_text(const Roster& r) {
    std::string s = "roster|1|" + std::to_string(r.epoch) + "|" + std::to_string(r.host) + "|" + std::to_string(r.next);
    for (const auto& m : r.members) s += "|" + std::to_string(m.id) + "~" + invite_encode_name(m.name);
    return s;
}

inline bool parse_roster(const std::string& s, Roster& out) {
    static const char kHead[] = "roster|1|";
    const size_t hn = sizeof(kHead) - 1;
    if (s.size() <= hn || s.size() > 600 || s.compare(0, hn, kHead) != 0) return false;
    std::vector<std::string> f;
    for (size_t at = hn;;) {
        const size_t bar = s.find('|', at);
        f.push_back(s.substr(at, bar == std::string::npos ? std::string::npos : bar - at));
        if (bar == std::string::npos) break;
        at = bar + 1;
    }
    if (f.size() < 4 || f.size() > 3 + static_cast<size_t>(kMaxPlayers)) return false;
    Roster r;
    uint64_t e = 0;
    if (!lobby_parse_u64(f[0], e) || e > 0xFFFFFFFFull || !lobby_parse_u64(f[1], r.host) || r.host == 0) return false;
    if (!f[2].empty() && !lobby_parse_u64(f[2], r.next)) return false;
    r.epoch = static_cast<uint32_t>(e);
    bool host_in = false;
    for (size_t i = 3; i < f.size(); ++i) {
        const size_t t = f[i].find('~');
        if (t == std::string::npos) return false;
        RosterEntry m;
        if (!lobby_parse_u64(f[i].substr(0, t), m.id) || m.id == 0) return false;
        if (!invite_decode_name(f[i].substr(t + 1), m.name)) return false;
        for (const auto& o : r.members) if (o.id == m.id) return false;  // a member twice: not ours
        if (m.id == r.host) host_in = true;
        r.members.push_back(std::move(m));
    }
    if (!host_in) return false;
    out = std::move(r);
    return true;
}

// "kick|1|<id of the player removed>"
inline std::string kick_text(uint64_t id) { return "kick|1|" + std::to_string(id); }
inline bool parse_kick(const std::string& s, uint64_t& id) {
    static const char kHead[] = "kick|1|";
    const size_t hn = sizeof(kHead) - 1;
    if (s.size() <= hn || s.size() > 40 || s.compare(0, hn, kHead) != 0) return false;
    return lobby_parse_u64(s.substr(hn), id) && id != 0;
}

// (13.88, the owner: "show how many hours they have on re7") kMsgHours, exe to exe: "hours|1|<id of the player>|<minutes>". Every exe reads its own player's minutes from Steam's files on that PC
// (parse_app_playtime) and tells the others in the lobby, the host passes the joiners' on; Steam itself does not tell one player another's hours. An older exe never sends one: nothing is shown.
constexpr uint16_t kMsgHours = 65007;
inline std::string hours_text(uint64_t id, int minutes) { return "hours|1|" + std::to_string(id) + "|" + std::to_string(minutes); }
inline bool parse_hours(const std::string& s, uint64_t& id, int& minutes) {
    static const char kHead[] = "hours|1|";
    const size_t hn = sizeof(kHead) - 1;
    if (s.size() <= hn || s.size() > 60 || s.compare(0, hn, kHead) != 0) return false;
    const size_t bar = s.find('|', hn);
    uint64_t m = 0;
    if (bar == std::string::npos || !lobby_parse_u64(s.substr(hn, bar - hn), id) || id == 0 || !lobby_parse_u64(s.substr(bar + 1), m) || m > 10000000) return false;
    minutes = static_cast<int>(m);
    return true;
}
// for the lobby row: "313 h on RE7"; "" = not known
inline std::string hours_shown(int minutes) {
    if (minutes < 0) return std::string();
    return (minutes < 60 ? std::string("under 1") : std::to_string(minutes / 60)) + " h on RE7";
}

// The next host, at random among the joiners (not the host itself). 0 when there is nobody to pass it to.
inline uint64_t pick_next_host(const std::vector<uint64_t>& joiners, std::mt19937_64& rng) {
    if (joiners.empty()) return 0;
    std::uniform_int_distribution<size_t> d(0, joiners.size() - 1);
    return joiners[d(rng)];
}

}  // namespace re7mp
