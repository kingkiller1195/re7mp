#pragma once
// (13.129, 29 Dec, docs/BADGES.md, the owner: "we should work on name badges to show like ranks and such ... lets make a section of the exe for player rank cards and customisation of colour of cassettes")
// THE RANK CARD: which badges there are and what each is earned for, the rank, the player's cassettes, the file they are kept in, and the line that shows them to the other launchers.
//   * The script (re7mp.lua, CFG.badges) and RE7's speedrun file say FACTS; only this file decides what they are worth. An earned badge is never taken away.
//   * Everything is decoration: nothing may ever depend on another player's badges. The files are on the player's PC and the code is public, so it can be cheated; the checksum only notices a
//     damaged or carelessly edited file.
// No Windows in here: tests/rank_card_tests.hpp.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "biorand_seed.hpp"  // sha256_hex
#include "json_mini.hpp"
#include "lobby.hpp"  // lobby_parse_u64
#include "packet.hpp"  // valid_text

namespace re7mp {

// ---- the badges
struct Badge { const char* key; const char* name; int metal; const char* how; const char* sign; };  // metal: 1 bronze, 2 silver, 3 gold; sign: what is drawn on it (gui_look.inl)
inline const std::vector<Badge>& badges() {
    static const std::vector<Badge> all = {
        {"fin", "Out of the house", 1, "Finish the main game together", "house"},
        {"two", "Two of us", 2, "The same, preset Two players", "two"},
        {"nig", "Nightmare", 3, "The same, preset Nightmare", "moon"},
        {"mad", "Nightmare in the madhouse", 3, "The same, on Madhouse", "bars"},
        {"e6", "Lantern out", 1, "Endless: Marguerite, round 6", "lamp"},
        {"e11", "Heavy lifting", 1, "Endless: fat Molded, round 11", "fat"},
        {"e16", "Good night, Jack", 2, "Endless: Jack, round 16", "axe"},
        {"e21", "Snip", 2, "Endless: scissors Jack, round 21", "snip"},
        {"e26", "Queen of the nest", 3, "Endless: Marguerite, round 26", "fly"},
        {"e30", "Still standing", 3, "Endless: reach round 30", "30"},
        {"h1", "On tape: 1 hour", 1, "Play together for 1 hour", "1h"},
        {"h10", "On tape: 10 hours", 1, "Play together for 10 hours", "10h"},
        {"h50", "On tape: 50 hours", 2, "Play together for 50 hours", "50h"},
        {"h100", "On tape: 100 hours", 3, "Play together for 100 hours", "100h"},
        {"sr", "Rewind", 2, "Finish a speedrun", "rew"},
        {"sr4", "Fast forward", 3, "A speedrun under 4 hours", "ff"},
    };
    return all;
}
inline int badge_at(const std::string& key) {
    for (size_t i = 0; i < badges().size(); ++i) if (key == badges()[i].key) return static_cast<int>(i);
    return -1;
}
constexpr size_t kWornMax = 3, kTapesMax = 12, kTapeLineMax = 24;
constexpr int kRanks = 5;
inline const char* rank_name(int r) {
    static const char* n[kRanks] = {"Visitor", "Guest", "Survivor", "One of the family", "Head of the house"};
    return n[std::clamp(r, 0, kRanks - 1)];
}
inline int rank_from(int r) {  // the points it begins at
    static const int p[kRanks] = {0, 3, 8, 16, 28};
    return p[std::clamp(r, 0, kRanks - 1)];
}
inline int rank_of(int points) {
    int r = 0;
    while (r + 1 < kRanks && points >= rank_from(r + 1)) ++r;
    return r;
}

// ---- a cassette
struct Tape {
    uint32_t body = 0x0A0A0C, label = 0xEFE7D0, stripe = 0xF0982E, reel = 0x5A3F2C;  // (the plain tape everybody had before)
    std::string line;
    bool operator==(const Tape& o) const { return body == o.body && label == o.label && stripe == o.stripe && reel == o.reel && line == o.line; }
    bool operator!=(const Tape& o) const { return !(*this == o); }
};
inline std::string tape_colours(const Tape& t) {
    char b[32];
    std::snprintf(b, sizeof b, "%06X%06X%06X%06X", t.body & 0xFFFFFFu, t.label & 0xFFFFFFu, t.stripe & 0xFFFFFFu, t.reel & 0xFFFFFFu);
    return b;
}
inline bool parse_tape_colours(const std::string& s, Tape& t) {
    if (s.size() != 24) return false;
    uint32_t v[4] = {0, 0, 0, 0};
    for (size_t i = 0; i < 24; ++i) {
        const char c = s[i];
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (d < 0) return false;
        v[i / 6] = v[i / 6] * 16 + static_cast<uint32_t>(d);
    }
    t.body = v[0], t.label = v[1], t.stripe = v[2], t.reel = v[3];
    return true;
}
// What may stand on a label: kTapeLineMax characters, no control characters, nothing that turns the direction of writing or cannot be seen (the line is other people's text too). Broken UTF-8: "".
inline std::string clean_tape_line(const std::string& s) {
    if (!valid_utf8(s)) return "";
    std::string out;
    size_t n = 0;
    for (size_t i = 0; i < s.size() && n < kTapeLineMax;) {
        const auto c = static_cast<unsigned char>(s[i]);
        const size_t len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        uint32_t cp = len == 1 ? c : c & (0x7Fu >> len);
        for (size_t k = 1; k < len; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3Fu);
        const bool bad = cp < 0x20 || (cp >= 0x7F && cp < 0xA0) || (cp >= 0x200B && cp <= 0x200F) || (cp >= 0x2028 && cp <= 0x202E) || (cp >= 0x2060 && cp <= 0x206F) || cp == 0xFEFF;
        if (!bad) out += s.substr(i, len), ++n;
        i += len;
    }
    return out;
}
// Dark or light ink on a colour, so that a name can always be read
inline uint32_t ink_on(uint32_t rgb) { return ((rgb >> 16) & 255u) * 30 + ((rgb >> 8) & 255u) * 59 + (rgb & 255u) * 11 > 12500 ? 0x1C1A17u : 0xF4F0E4u; }

// ---- what the others see: one line, launcher to launcher, the way of kMsgHours (peers.hpp). An older launcher hands it to the game's script, which has no use for the kind and drops it.
constexpr uint16_t kMsgCard = 65008;
struct ShownCard {
    bool have = false;  // no card (an older launcher): the plain tape
    int rank = 0, minutes = 0, round = 0;
    std::vector<std::string> worn;  // keys this launcher knows
    Tape tape;
    bool operator==(const ShownCard& o) const { return have == o.have && rank == o.rank && minutes == o.minutes && round == o.round && worn == o.worn && tape == o.tape; }
    bool operator!=(const ShownCard& o) const { return !(*this == o); }
};
// "card|1|<id>|<rank>|<minutes>|<round>|<badge,badge,badge>|<4 colours>|<line>" (the line last: it may hold '|')
inline std::string card_text(uint64_t id, const ShownCard& c) {
    std::string w;
    for (size_t i = 0; i < c.worn.size() && i < kWornMax; ++i) w += (i ? "," : "") + c.worn[i];
    return "card|1|" + std::to_string(id) + "|" + std::to_string(c.rank) + "|" + std::to_string(c.minutes) + "|" + std::to_string(c.round) + "|" + w + "|" + tape_colours(c.tape) + "|" + clean_tape_line(c.tape.line);
}
inline bool parse_card(const std::string& s, uint64_t& id, ShownCard& out) {
    static const char kHead[] = "card|1|";
    size_t at = sizeof(kHead) - 1;
    if (s.size() > kMaxPayloadBytes || s.compare(0, at, kHead) != 0) return false;
    std::string f[6];
    for (auto& x : f) {
        const size_t bar = s.find('|', at);
        if (bar == std::string::npos) return false;
        x = s.substr(at, bar - at);
        at = bar + 1;
    }
    uint64_t r = 0, m = 0, e = 0;
    ShownCard c;
    if (!lobby_parse_u64(f[0], id) || id == 0 || !lobby_parse_u64(f[1], r) || r >= kRanks || !lobby_parse_u64(f[2], m) || m > 10000000 || !lobby_parse_u64(f[3], e) || e > 100000) return false;
    if (!parse_tape_colours(f[5], c.tape)) return false;
    for (size_t i = 0; i < f[4].size() && c.worn.size() < kWornMax;) {
        const size_t end = std::min(f[4].find(',', i), f[4].size());
        const std::string k = f[4].substr(i, end - i);
        if (badge_at(k) >= 0 && std::find(c.worn.begin(), c.worn.end(), k) == c.worn.end()) c.worn.push_back(k);  // (a badge of a newer launcher is left out)
        i = end + 1;
    }
    c.have = true;
    c.rank = static_cast<int>(r), c.minutes = static_cast<int>(m), c.round = static_cast<int>(e);
    c.tape.line = clean_tape_line(s.substr(at));
    out = c;
    return true;
}

// ---- the facts
struct CardFacts {
    struct Run { int rank = 0, diff = 0, with = 0; bool together = false; };  // a main game that came to its end: how hard it counts as (CFG.runs), parts passed together, was the other player there at the end
    std::vector<Run> runs;
    int round = 0;             // the highest round of endless Nightmare that was reached
    double speedrun_s = -1;    // the best valid speedrun, -1 = none
};
constexpr int kPartsTogether = 6;  // of 8 (UNLOCKS.md)
inline int json_int(const mini::Value* v, int low, int high, int otherwise) {
    return v && v->type == mini::Value::Type::Num && v->num >= low && v->num <= high ? static_cast<int>(v->num) : otherwise;
}
inline void read_script_facts(const std::string& text, CardFacts& f) {  // re7mp_badges_out.json
    mini::Value v;
    if (!mini::parse(text, v)) return;
    f.round = std::max(f.round, json_int(v.get("round"), 0, 100000, 0));
    if (const auto* runs = v.get("runs"); runs && runs->type == mini::Value::Type::Arr)
        for (const auto& r : runs->arr) {
            CardFacts::Run x;
            x.rank = json_int(r.get("rank"), 0, 3, 0), x.diff = json_int(r.get("diff"), 0, 2, 0), x.with = json_int(r.get("with"), 0, 8, 0);
            const auto* t = r.get("together");
            x.together = t && t->type == mini::Value::Type::Bool && t->b;
            f.runs.push_back(x);
        }
}
inline void read_speedruns(const std::string& text, CardFacts& f) {  // re7mp/speedrun.json: "best" holds only valid runs, by category; the eighth split is the end
    mini::Value v;
    if (!mini::parse(text, v)) return;
    const auto* best = v.get("best");
    if (!best) return;
    for (const auto& kv : best->obj) {
        const auto* s = kv.second.get("splits");
        if (!s || s->type != mini::Value::Type::Arr || s->arr.size() < 8 || s->arr[7].type != mini::Value::Type::Num) continue;
        const double t = s->arr[7].num;
        if (t > 0 && (f.speedrun_s < 0 || t < f.speedrun_s)) f.speedrun_s = t;
    }
}

// ---- the card itself
struct RankCard {
    std::map<std::string, std::string> earned;  // key -> the day
    double together_s = 0;                      // played with a real second player
    int round = 0;
    double speedrun_s = -1;
    std::vector<std::string> worn;
    Tape tape;                                  // the one the others see
    std::vector<Tape> saved;

    int points() const {
        int p = 0;
        for (const auto& e : earned) if (const int i = badge_at(e.first); i >= 0) p += badges()[static_cast<size_t>(i)].metal == 3 ? 4 : badges()[static_cast<size_t>(i)].metal;
        return p;
    }
    bool wears(const std::string& k) const { return std::find(worn.begin(), worn.end(), k) != worn.end(); }
    bool toggle(const std::string& k) {  // false: not earned, or there are three already
        if (const auto it = std::find(worn.begin(), worn.end(), k); it != worn.end()) { worn.erase(it); return true; }
        if (!earned.count(k) || badge_at(k) < 0 || worn.size() >= kWornMax) return false;
        worn.push_back(k);
        return true;
    }
    // What is new after these facts
    std::vector<std::string> take(const CardFacts& f, const std::string& today) {
        round = std::max(round, f.round);
        if (f.speedrun_s > 0 && (speedrun_s < 0 || f.speedrun_s < speedrun_s)) speedrun_s = f.speedrun_s;
        std::vector<std::string> fresh;
        const auto give = [&](const char* k, bool yes) { if (yes && !earned.count(k)) earned[k] = today, fresh.push_back(k); };
        for (const auto& r : f.runs) {
            if (!r.together || r.with < kPartsTogether) continue;
            give("fin", true);
            give("two", r.rank >= 1);
            give("nig", r.rank >= 3 && r.diff >= 1);
            give("mad", r.rank >= 3 && r.diff >= 2);
        }
        for (const int n : {6, 11, 16, 21, 26}) give(("e" + std::to_string(n)).c_str(), round > n);  // (the round after it: the boss is dead)
        give("e30", round >= 30);
        for (const int h : {1, 10, 50, 100}) give(("h" + std::to_string(h)).c_str(), together_s >= h * 3600.0);
        give("sr", speedrun_s > 0);
        give("sr4", speedrun_s > 0 && speedrun_s < 4 * 3600);
        return fresh;
    }
    ShownCard shown() const {
        ShownCard c;
        c.have = true, c.rank = rank_of(points()), c.minutes = static_cast<int>(std::min(together_s / 60, 9999999.0)), c.round = std::min(round, 100000), c.worn = worn, c.tape = tape;
        c.tape.line = clean_tape_line(tape.line);
        return c;
    }
};

// ---- re7mp_card.json beside re7mp.ini: {"about":..,"sum":"<sha256>",\n"card":{...}}. A second file first, then swapped; the last good one stays as .bak.
inline std::string card_quote(const std::string& s) {
    std::string o = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        if (static_cast<unsigned char>(c) >= 0x20) o += c;
    }
    return o + "\"";
}
inline std::string card_sum(const std::string& body) {
    const std::string s = "re7mp rank card 1:" + body;
    return sha256_hex(reinterpret_cast<const uint8_t*>(s.data()), s.size());
}
inline std::string card_file_text(const RankCard& c) {
    const auto tape = [](const Tape& t) { return "[\"" + tape_colours(t) + "\"," + card_quote(clean_tape_line(t.line)) + "]"; };
    std::string b = "{\"v\":1,\"earned\":{";
    bool first = true;
    for (const auto& e : c.earned) b += (first ? "" : ",") + card_quote(e.first) + ":" + card_quote(e.second), first = false;
    b += "},\"together_s\":" + std::to_string(static_cast<long long>(c.together_s)) + ",\"round\":" + std::to_string(c.round) + ",\"speedrun_s\":" + std::to_string(c.speedrun_s) + ",\"worn\":[";
    for (size_t i = 0; i < c.worn.size(); ++i) b += (i ? "," : "") + card_quote(c.worn[i]);
    b += "],\"tape\":" + tape(c.tape) + ",\"saved\":[";
    for (size_t i = 0; i < c.saved.size(); ++i) b += (i ? "," : "") + tape(c.saved[i]);
    b += "]}";
    return "{\"about\":\"Molded Together Launcher: your rank card and cassettes. Edited by hand it is not used.\",\"sum\":\"" + card_sum(b) + "\",\n\"card\":" + b + "}\n";
}
inline bool parse_card_file(const std::string& text, RankCard& out) {
    static const std::string kMark = "\n\"card\":";
    mini::Value v;
    const size_t at = text.find(kMark), end = text.rfind('}');
    if (at == std::string::npos || end == std::string::npos || end <= at + kMark.size() || !mini::parse(text, v)) return false;
    const auto *sum = v.get("sum"), *c = v.get("card");
    if (!sum || !c || sum->str != card_sum(text.substr(at + kMark.size(), end - at - kMark.size()))) return false;
    using T = mini::Value::Type;
    const auto tape = [](const mini::Value& t, Tape& x) {
        if (t.type != T::Arr || t.arr.size() != 2 || !parse_tape_colours(t.arr[0].str, x)) return false;
        x.line = clean_tape_line(t.arr[1].str);
        return true;
    };
    RankCard r;
    if (const auto* e = c->get("earned")) for (const auto& kv : e->obj) if (kv.second.type == T::Str) r.earned[kv.first] = kv.second.str;  // (a newer launcher's badge is kept, only not shown)
    if (const auto* t = c->get("together_s"); t && t->type == T::Num && t->num >= 0) r.together_s = t->num;
    r.round = json_int(c->get("round"), 0, 100000, 0);
    if (const auto* s = c->get("speedrun_s"); s && s->type == T::Num && s->num > 0) r.speedrun_s = s->num;
    if (const auto* w = c->get("worn")) for (const auto& k : w->arr) if (!r.wears(k.str)) r.toggle(k.str);
    if (const auto* t = c->get("tape")) tape(*t, r.tape);
    if (const auto* s = c->get("saved")) for (const auto& t : s->arr) if (Tape x; r.saved.size() < kTapesMax && tape(t, x)) r.saved.push_back(x);
    out = r;
    return true;
}
inline std::string card_read(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    return f ? std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()) : std::string();
}
inline std::filesystem::path card_bak(std::filesystem::path p) { return p += ".bak"; }
enum class CardLoad { New, Good, FromBackup, Lost };  // Lost: there was a file, but neither it nor the copy can be used
inline CardLoad load_card(const std::filesystem::path& file, RankCard& out) {
    if (parse_card_file(card_read(file), out)) return CardLoad::Good;
    if (parse_card_file(card_read(card_bak(file)), out)) return CardLoad::FromBackup;
    std::error_code ec;
    return std::filesystem::exists(file, ec) || std::filesystem::exists(card_bak(file), ec) ? CardLoad::Lost : CardLoad::New;
}
inline bool save_card(const std::filesystem::path& file, const RankCard& c) {
    std::error_code ec;
    const std::string text = card_file_text(c);
    RankCard check;
    if (!parse_card_file(text, check)) return false;
    if (parse_card_file(card_read(file), check)) std::filesystem::copy_file(file, card_bak(file), std::filesystem::copy_options::overwrite_existing, ec);  // (only a good one becomes the copy)
    std::filesystem::path fresh = file;
    fresh += ".new";
    {
        std::ofstream f(fresh, std::ios::binary | std::ios::trunc);
        f.write(text.data(), static_cast<std::streamsize>(text.size()));
        f.close();
        if (!f) return false;
    }
    std::filesystem::rename(fresh, file, ec);
    return !ec;
}

}  // namespace re7mp
