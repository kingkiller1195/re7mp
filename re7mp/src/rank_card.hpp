#pragma once
// (13.129, 29 Dec, docs/BADGES.md, the owner: "we should work on name badges to show like ranks and such ... lets make a section of the exe for player rank cards and customisation of colour of cassettes")
// THE RANK CARD: which badges there are and what each is earned for, the rank, the player's cassettes, the file they are kept in, and the line that shows them to the other launchers.
//   * The script (re7mp.lua, CFG.badges) and RE7's speedrun file say FACTS; only this file decides what they are worth. An earned badge is never taken away.
//   * (13.130, the owner: "how are we gonna make sure people earn it?") A fact counts only when this launcher SAW it happen (RankCard::watch): RE7 running, round after round, part after part with the other
//     player's link up. And the other launchers in the lobby can confirm what they saw end at the same time (kMsgWitness): the badge gets a mark.
//   * Everything is decoration: nothing may ever depend on another player's badges. The files are on the player's PC and the code is public, so it can be cheated; the checksum only notices a
//     damaged or carelessly edited file. Whoever changes the launcher itself can write anything into it, the marks too.
// No Windows in here: tests/rank_card_tests.hpp.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "biorand_seed.hpp"  // sha256_hex
#include "json_mini.hpp"
#include "lobby.hpp"  // lobby_parse_u64
#include "packet.hpp"  // valid_text

namespace re7mp {

// ---- the badges
struct Badge { const char* key; const char* name; int metal; const char* how; char code; bool later = false; };  // code: what a profile sends (13.143): its own letter for ever, never another badge's. metal: 1 bronze, 2 silver, 3 gold. Its picture: the same place on the sheet of tools/make_badges.py (13.141)
inline const std::vector<Badge>& badges() {
    static const std::vector<Badge> all = {
        {"fin", "Out of the house", 1, "Finish the main game together", 'a'},
        {"two", "Just the two of us", 2, "Finish it on preset Two players", 'b'},
        {"nig", "Nightmare", 3, "Finish it on preset Nightmare", 'c'},
        {"mad", "Nightmare in the madhouse", 3, "Finish it on Nightmare, Madhouse", 'd'},
        {"e6", "Lights out", 1, "Endless: Marguerite, round 6", 'e'},
        {"e11", "Heavy lifting", 1, "Endless: fat Molded, round 11", 'f'},
        {"e16", "Good night, Jack", 2, "Endless: Jack, round 16", 'g'},
        {"e21", "Snip", 2, "Endless: scissors Jack, round 21", 'h'},
        {"e26", "Queen of the nest", 3, "Endless: Marguerite, round 26", 'i'},
        {"e30", "Still standing", 3, "Endless: reach round 30", 'j'},
        {"h1", "On tape: 1 hour", 1, "Play together for 1 hour", 'k'},
        {"h10", "On tape: 10 hours", 1, "Play together for 10 hours", 'l'},
        {"h50", "On tape: 50 hours", 2, "Play together for 50 hours", 'm'},
        {"h100", "On tape: 100 hours", 3, "Play together for 100 hours", 'n'},
        {"sr", "Rewind", 2, "Finish a speedrun", 'o'},
        {"sr4", "Fast forward", 3, "A speedrun under 4 hours", 'p'},
        // (13.142) Resident Evil 8, from here on (kRe7Badges): earned in watch_re8
        {"vfin", "Out of the village", 1, "RE8: finish the story together", 'q'},
        {"vhard", "Leader of the pack", 2, "RE8: finish the story on Hardcore", 'r'},
        {"vos", "Village of Shadows", 3, "RE8: finish it on Village of Shadows", 's'},
        {"vrose", "Shadows of Rose", 2, "RE8: finish Shadows of Rose together", 't'},
        {"vmerc", "Against the clock", 1, "RE8: clear a Mercenaries stage together", 'u'},
        // (13.149, the owner: "I think we should have more achievements ... one for 21 versus and some ready for the real versus game mode") from here on (kTeamBadges): the tab Together ...
        {"rev", "Not today", 1, "Revive a friend", 'v'},
        {"rev25", "Field medic", 2, "Revive friends 25 times", 'w'},
        {"nob", "No one left behind", 3, "Finish the main game, nobody goes down", 'x'},
        {"four", "Full house", 2, "Finish the main game with four players", 'y'},
        {"shuf", "Shuffled", 2, "Finish a BioRand seed together", 'z'},
        {"dbed", "Good patient", 1, "Escape the Bedroom together", 'A'},
        {"ddau", "Family dinner", 1, "Finish Daughters together", 'B'},
        {"dbir", "Party guests", 1, "Clear a stage of Jack's birthday together", 'C'},
        {"demd", "Ethan lived", 3, "Beat Ethan Must Die together", 'D'},
        {"dnah", "Heroes after all", 2, "Finish Not a Hero together", 'E'},
        {"deoz", "Bare hands", 2, "Finish End of Zoe together", 'F'},
        {"dall", "The whole collection", 3, "Finish all six DLCs together", 'G'},
        {"dnma", "One more wave", 2, "Beat Nightmare together", 'P'},  // (13.185, the owner: "beating the original nightmare and night terror with a friend")
        {"dnte", "Night shift", 3, "Beat Night Terror together", 'Q'},
        // ... and the tab Versus (kVersusBadges): 21, and those that wait for the versus mode (later = nobody has them yet, a creator neither)
        {"t21w", "Hit me", 1, "21 versus: win a game", 'H'},
        {"t21x", "Twenty-one", 2, "21 versus: win a round with exactly 21", 'I'},
        {"t21c", "Not a scratch", 3, "21 versus: win without losing a life", 'J'},
        {"vs1", "First blood", 1, "Versus mode, not out yet: win a match", 'K', true},
        {"vs10", "Champion", 3, "Versus mode, not out yet: win 10 matches", 'L', true},
        {"vsrun", "Run, rabbit", 2, "Escape as the hunted player", 'M', true},
        {"vsmold", "It's in the walls", 2, "Win as a Molded", 'N', true},
        {"vsrace", "High score", 2, "Win a Nightmare score race", 'O', true},
    };
    return all;
}
constexpr int kRe7Badges = 16;  // (13.142) the first of RE8: its own tab, its own sheet of pictures
constexpr int kTeamBadges = 21, kVersusBadges = 35;  // (13.149) the first of each new tab; one sheet for both (data/badges/more.png)
inline int badges_there_are() { int n = 0; for (const auto& b : badges()) n += !b.later; return n; }
inline int badge_at(const std::string& key) {
    for (size_t i = 0; i < badges().size(); ++i) if (key == badges()[i].key) return static_cast<int>(i);
    return -1;
}
// (13.187, 1 Jan, the owner: "the re7 achievements should be like badges and you can use them on your cassette") one of RE7's on Steam, worn like a badge: "s1" to "s64" (its number there); RE8's "a1" to "a64", here 101 to 164. It gives no points. An older launcher
// leaves it out (parse_card).
inline int steam_badge(const std::string& k) {
    if (k.size() < 2 || k.size() > 3 || (k[0] != 's' && k[0] != 'a') || k[1] < '1' || k[1] > '9' || (k.size() == 3 && (k[2] < '0' || k[2] > '9'))) return 0;
    const int n = std::stoi(k.substr(1));
    return n > 64 ? 0 : k[0] == 'a' ? n + 100 : n;
}
inline std::string steam_key(int n) { return n > 100 ? "a" + std::to_string(n - 100) : "s" + std::to_string(n); }
inline bool wearable(const std::string& k) { return badge_at(k) >= 0 || steam_badge(k) > 0; }
constexpr size_t kWornMax = 3, kTapesMax = 12, kTapeLineMax = 24, kTapeLineBytes = 72;
// (13.187, 1 Jan, the owner: "up the point ceiling as more are added, adding more ranks") nine, and the last one asks for every point there is, so the ceiling rises with each new badge. An older launcher throws a whole card away
// whose rank it does not know: they are told 4 at the most (kRanksTold), a newer one reads the real one from the badges (profile).
constexpr int kRanks = 9, kRanksTold = 5;
inline int badge_points(const Badge& b) { return b.metal == 3 ? 4 : b.metal; }
inline int points_there_are() { int n = 0; for (const auto& b : badges()) if (!b.later) n += badge_points(b); return n; }
inline const char* rank_name(int r) {
    static const char* n[kRanks] = {"Visitor", "Guest", "Survivor", "One of the family", "Head of the house", "Keeper of the farm", "Blood of the Bakers", "Eveline's favourite", "The mold itself"};
    return n[std::clamp(r, 0, kRanks - 1)];
}
inline int rank_from(int r) {  // the points it begins at
    static const int p[kRanks] = {0, 3, 8, 16, 28, 42, 56, 72, points_there_are()};
    return p[std::clamp(r, 0, kRanks - 1)];
}
inline int rank_of(int points) {
    int r = 0;
    while (r + 1 < kRanks && points >= rank_from(r + 1)) ++r;
    return r;
}

// ---- (13.131, the owner: "add special tape colours and stickers that unlock with points, maybe a cutout of characters for showing selected characters") WHAT POINTS UNLOCK. Looks only.
// A finish lies over the plastic, a sticker is on the label. The numbers in the lists are what is saved and sent: only add at the end.
struct Extra { const char* name; int points; const char* badge = nullptr; };  // (13.147) badge: opened by this badge and not by points
constexpr int kCreatorOnly = 1000000, kFinishMaster = 7;  // (13.133) with the creator's pass (creator_pass.hpp); the receiver takes it away from everybody whose pass is not good
inline const std::vector<Extra>& finishes() {
    static const std::vector<Extra> v = {{"Plain", 0}, {"Static", 3}, {"Clear", 5}, {"Rust", 8}, {"Wood", 12}, {"Mold", 16}, {"Gold", 28}, {"Master tape", kCreatorOnly}};
    return v;
}
inline const std::vector<Extra>& stickers() {
    static const std::vector<Extra> v = {{"None", 0}, {"Key", 1}, {"Bandage", 3}, {"Crow", 5}, {"Fly", 8}, {"Hand", 10}, {"Lantern", 13}, {"Saw", 16}, {"Skull", 20}, {"Crown", 28},
        // (13.147, the owner: "more detailed and more variety of stickers, related to re7 and 8") drawn by tools/mold/stickers.js in this order
        {"Antique coin", 2}, {"Birthday cake", 4}, {"Shears", 6}, {"Axe", 7}, {"Biohazard", 9}, {"Baker farm", 11}, {"Evidence", 3}, {"Green herb", 1}, {"Loser", 14}, {"Mold", 18}, {"Welcome", 24},
        {"Wolf seal", 0, "vfin"}, {"Goat ward", 0, "vfin"}, {"Winter rose", 0, "vrose"}, {"Castle wine", 0, "vos"}, {"Iron hammer", 0, "vhard"}, {"Factory gear", 0, "vhard"}, {"Lei", 0, "vfin"}, {"Crystal", 0, "vos"},
        {"Doll", 0, "vrose"}, {"Fish", 0, "vmerc"}, {"The Duke's", 0, "vmerc"}, {"Stopwatch", 0, "vmerc"}};
    return v;
}
// (13.132, the owner: "use pictures that you screenshot in the game", "do it for every model that we let them use as a character so they can use it as a reward") A photo of each character, taken in front of the
// trailer (data/portraits, in the program as resources 201 and up in this order). key: character.hpp. Saved and sent by key.
struct Picture { const char* key; const char* name; int points; };
inline const std::vector<Picture>& pictures() {
    static const std::vector<Picture> v = {{"ethan", "Ethan", 0}, {"mia", "Mia", 1}, {"pete", "Pete", 2}, {"clancy", "Clancy", 2}, {"andre", "Andre", 3}, {"deputy", "Deputy", 4}, {"alan", "Alan", 5}, {"crew", "Ship's crew", 6},
        {"crew_dirty", "Filthy crew", 7}, {"worker", "Worker", 8}, {"zoe", "Zoe", 9}, {"beret", "Headless", 10}, {"lucas", "Lucas", 11}, {"marguerite", "Marguerite", 12}, {"jack", "Jack", 13}, {"chris", "Chris", 14}, {"joe", "Joe", 15},
        {"soldier", "Soldier", 17}, {"eveline", "Eveline", 19}, {"zoe_infected", "Infected Zoe", 21}, {"molded", "Molded", 23}, {"jack_saw", "Saw Jack", 26}, {"molded_blade", "Blade arm", 30}, {"molded_fat", "Fat Molded", 34},
        // (13.187)
        {"zoe_story", "House Zoe", 10}, {"mia_daughters", "Mia 2017", 6}, {"mia_jacket", "Jacket Mia", 4}, {"soldier_dirty", "Bloodied", 18}, {"soldier_wet", "Wet soldier", 19}, {"jack_before", "Jack 2014", 14}, {"marguerite_before", "Marge 2014", 13}, {"lucas_before", "Lucas 2014", 12}, {"hoffman", "Hoffman", 16}, {"lucas_nah", "Hero Lucas", 20}, {"swamp_man", "Swamp Man", 27}, {"molded_white", "White one", 29}, {"molded_white_fat", "Fat white", 31}, {"molded_swamp", "Bog Molded", 25}, {"lucas_mutated", "Lucas, last", 36}};
    return v;
}
inline int picture_at(const std::string& key) {
    for (size_t i = 0; i < pictures().size(); ++i) if (key == pictures()[i].key) return static_cast<int>(i);
    return -1;
}
inline bool picture_open(const std::string& key, int points) { const int i = picture_at(key); return key.empty() || (i >= 0 && points >= pictures()[static_cast<size_t>(i)].points); }
inline bool extra_open(const std::vector<Extra>& list, int i, int points) { return i >= 0 && i < static_cast<int>(list.size()) && points >= list[static_cast<size_t>(i)].points; }

// ---- (13.147) A STICKER ON A CASSETTE: which one, where its middle is (in thousandths of the cassette's width and height) and how far it is turned (degrees)
constexpr size_t kSticksMax = 3;
struct Stick {
    int id = 0, x = 500, y = 500, turn = 0;
    bool operator==(const Stick& o) const { return id == o.id && x == o.x && y == o.y && turn == o.turn; }
};
inline Stick clean_stick(int id, int x, int y, int turn) { return {id, std::clamp(x, 40, 960), std::clamp(y, 60, 940), ((turn % 360) + 360) % 360}; }
inline Stick old_stick(int id) { return {id, 885, 640, 12}; }  // the one sticker of a tape before 13.147
template <class Has>
bool sticker_open(int i, int points, Has has_badge) {  // points: a creator's are enough for everything
    if (i <= 0 || i >= static_cast<int>(stickers().size())) return false;
    const Extra& e = stickers()[static_cast<size_t>(i)];
    return points >= kCreatorOnly - 1 || (e.badge ? has_badge(std::string(e.badge)) : points >= e.points);
}
inline std::string sticks_code(const std::vector<Stick>& v) {  // eight digits of base 36 for each: number, x, y, turn
    static const char kDigits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    std::string s;
    for (size_t i = 0; i < v.size() && i < kSticksMax; ++i) for (const int n : {v[i].id, v[i].x, v[i].y, v[i].turn}) s += kDigits[std::clamp(n, 0, 1295) / 36], s += kDigits[std::clamp(n, 0, 1295) % 36];
    return s;
}
inline bool parse_sticks_code(const std::string& s, std::vector<Stick>& out) {
    if (s.size() % 8 != 0 || s.size() > 8 * kSticksMax) return false;
    std::vector<Stick> v;
    for (size_t at = 0; at < s.size(); at += 8) {
        int n[4] = {};
        for (int i = 0; i < 8; ++i) {
            const char c = s[at + static_cast<size_t>(i)];
            const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : -1;
            if (d < 0) return false;
            n[i / 2] = n[i / 2] * 36 + d;
        }
        if (n[0] > 0 && n[0] < static_cast<int>(stickers().size())) v.push_back(clean_stick(n[0], n[1], n[2], n[3]));  // (one of a newer launcher is left out)
    }
    out = v;
    return true;
}

// ---- a cassette
struct Tape {
    uint32_t body = 0x0A0A0C, label = 0xEFE7D0, stripe = 0xF0982E, reel = 0x5A3F2C;  // (the plain tape everybody had before)
    std::string line;
    int finish = 0, sticker = 0;  // (13.131) sticker: only for launchers before 13.147 (RankCard::shown, the file); here it is `sticks`
    std::string pic;              // (13.132) the picture on it, "" = none
    std::vector<Stick> sticks;    // (13.147)
    bool operator==(const Tape& o) const { return body == o.body && label == o.label && stripe == o.stripe && reel == o.reel && line == o.line && finish == o.finish && sticker == o.sticker && pic == o.pic && sticks == o.sticks; }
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
        if (out.size() + len > kTapeLineBytes) break;  // (13.131: the lobby's line has other things to carry)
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
    std::vector<std::string> seen;  // (13.130) which of them another launcher confirmed
    bool marked(const std::string& k) const { return std::find(seen.begin(), seen.end(), k) != seen.end(); }
    Tape tape;
    bool operator==(const ShownCard& o) const { return have == o.have && rank == o.rank && minutes == o.minutes && round == o.round && worn == o.worn && seen == o.seen && tape == o.tape; }
    bool operator!=(const ShownCard& o) const { return !(*this == o); }
};
// "card|1|<id>|<rank>|<minutes>|<round>|<badge,badge,badge>|<4 colours>[.<finish>.<sticker>.<character>]|<line>" (the line last: it may hold '|')
// (13.131: 13.129 and 13.130, never released, do not know what follows the colours and show the plain tape)
inline std::string card_text(uint64_t id, const ShownCard& c) {
    std::string w;
    for (size_t i = 0; i < c.worn.size() && i < kWornMax; ++i) w += (i ? "," : "") + c.worn[i] + (c.marked(c.worn[i]) ? "*" : "");
    return "card|1|" + std::to_string(id) + "|" + std::to_string(std::min(c.rank, kRanksTold - 1)) + "|" + std::to_string(c.minutes) + "|" + std::to_string(c.round) + "|" + w + "|" + tape_colours(c.tape) +
           (c.tape.finish || c.tape.sticker || !c.tape.pic.empty() ? "." + std::to_string(c.tape.finish) + "." + std::to_string(c.tape.sticker) + "." + c.tape.pic : "") + "|" + clean_tape_line(c.tape.line);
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
    if (!lobby_parse_u64(f[0], id) || id == 0 || !lobby_parse_u64(f[1], r) || r >= kRanksTold || !lobby_parse_u64(f[2], m) || m > 10000000 || !lobby_parse_u64(f[3], e) || e > 100000) return false;
    if (!parse_tape_colours(f[5].substr(0, 24), c.tape)) return false;
    if (f[5].size() > 24) {  // (13.131) a finish or sticker of a newer launcher, or one their rank cannot have, is left out; so is a picture
        const size_t a = f[5].find('.', 25), b = a == std::string::npos ? a : f[5].find('.', a + 1);
        uint64_t fin = 0, st = 0;
        if (f[5][24] != '.' || b == std::string::npos || !lobby_parse_u64(f[5].substr(25, a - 25), fin) || !lobby_parse_u64(f[5].substr(a + 1, b - a - 1), st)) return false;
        const int most = r + 1 < kRanksTold ? rank_from(static_cast<int>(r) + 1) - 1 : 1000000;
        if (fin < finishes().size() && extra_open(finishes(), static_cast<int>(fin), most)) c.tape.finish = static_cast<int>(fin);
        if (st < stickers().size() && extra_open(stickers(), static_cast<int>(st), most)) c.tape.sticker = static_cast<int>(st);
        if (const std::string pic = f[5].substr(b + 1); picture_open(pic, most)) c.tape.pic = pic;
    }
    for (size_t i = 0; i < f[4].size() && c.worn.size() < kWornMax;) {
        const size_t end = std::min(f[4].find(',', i), f[4].size());
        std::string k = f[4].substr(i, end - i);
        const bool mark = !k.empty() && k.back() == '*';  // (13.130)
        if (mark) k.pop_back();
        if (wearable(k) && std::find(c.worn.begin(), c.worn.end(), k) == c.worn.end()) {
            c.worn.push_back(k);
            if (mark) c.seen.push_back(k);
        }  // (a badge of a newer launcher is left out)
        i = end + 1;
    }
    c.have = true;
    c.rank = static_cast<int>(r), c.minutes = static_cast<int>(m), c.round = static_cast<int>(e);
    c.tape.line = clean_tape_line(s.substr(at));
    out = c;
    return true;
}

// ---- (13.143, the owner: "being able to see all of someones profile details like how many hours on re7, rank and what achievements they have") THE WHOLE PROFILE, for the page that a click on a player opens.
// "prof|1|<id>|<best speedrun in seconds, 0 = none>|<character>|<letter><day>[*]<letter><day>..." (day: three digits of base 36, days since 2020; * = witnessed). Sent with the card, passed on by the host as the
// card is. An older launcher hands it to the game's script, which drops it. The rank, the hours together and the round are the card's; the hours on RE7 come with kMsgHours.
constexpr uint16_t kMsgProfile = 65012;
inline int day_number(const std::string& d) {  // "2026-12-30" -> days since 2020-01-01, 0 = no such day
    int y = 0, m = 0, k = 0;
    if (d.size() != 10 || std::sscanf(d.c_str(), "%4d-%2d-%2d", &y, &m, &k) != 3 || y < 2020 || y > 2140 || m < 1 || m > 12 || k < 1 || k > 31) return 0;
    y -= m <= 2;
    const int e = y / 400, yoe = y - e * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + k - 1;
    return e * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 737730;  // (2020-01-01 is 737730 days after 0000-03-01)
}
inline std::string day_words(int n) {  // "30 Dec 2026"
    if (n <= 0) return "";
    static const char* const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const int z = n + 737730, e = z / 146097, doe = z - e * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153, m = mp < 10 ? mp + 3 : mp - 9;
    return std::to_string(doy - (153 * mp + 2) / 5 + 1) + " " + kMonths[m - 1] + " " + std::to_string(yoe + e * 400 + (m <= 2));
}
struct ShownProfile {
    struct Got { std::string key; int day = 0; bool seen = false; bool operator==(const Got& o) const { return key == o.key && day == o.day && seen == o.seen; } };
    bool have = false;  // an older launcher sends none
    int speedrun_s = 0;
    std::string character;  // a key of character.hpp, "auto" or ""
    std::vector<Got> got;
    bool have_sticks = false;  // (13.147) they come in a message of their own (kMsgSticks): 13.143 to 13.146 would throw away the whole profile for something new at its end
    std::vector<Stick> sticks;
    const Got* find(const std::string& k) const { for (const auto& g : got) if (g.key == k) return &g; return nullptr; }
    int points() const { int p = 0; for (const auto& g : got) if (const int i = badge_at(g.key); i >= 0) p += badges()[static_cast<size_t>(i)].metal == 3 ? 4 : badges()[static_cast<size_t>(i)].metal; return p; }
    bool operator==(const ShownProfile& o) const { return have == o.have && speedrun_s == o.speedrun_s && character == o.character && got == o.got && have_sticks == o.have_sticks && sticks == o.sticks; }
    bool operator!=(const ShownProfile& o) const { return !(*this == o); }
};
// "stk|1|<id>|<eight digits for each sticker>"
constexpr uint16_t kMsgSticks = 65013;
inline std::string sticks_text(uint64_t id, const std::vector<Stick>& v) { return "stk|1|" + std::to_string(id) + "|" + sticks_code(v); }
inline bool parse_sticks(const std::string& s, uint64_t& id, std::vector<Stick>& out) {
    if (s.size() > kMaxPayloadBytes || s.compare(0, 6, "stk|1|") != 0) return false;
    const size_t bar = s.find('|', 6);
    return bar != std::string::npos && lobby_parse_u64(s.substr(6, bar - 6), id) && id != 0 && parse_sticks_code(s.substr(bar + 1), out);
}
// What of it they may wear, by the badges and points of the same profile
inline std::vector<Stick> worn_sticks(const ShownProfile& p, bool creator) {
    std::vector<Stick> v;
    for (const auto& k : p.sticks) if (sticker_open(k.id, creator ? kCreatorOnly : p.points(), [&](const std::string& b) { return p.find(b) != nullptr; })) v.push_back(k);
    return v;
}
inline bool plain_key(const std::string& k) { return k.size() <= 20 && std::all_of(k.begin(), k.end(), [](char c) { return (c >= 'a' && c <= 'z') || c == '_'; }); }
// (13.149) The badges from kTeamBadges on have a message of their own, "pro2|1|<id>|<letter><day>[*]...": together they would not fit into one, and what does not fit is left out.
constexpr uint16_t kMsgProfileMore = 65014;
inline std::string codes_text(const std::vector<ShownProfile::Got>& got, bool more, size_t used) {
    static const char kDigits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    std::string s;
    for (const auto& g : got) {
        const int i = badge_at(g.key), d = std::clamp(g.day, 0, 46655);
        if (i < 0 || (i >= kTeamBadges) != more || used + s.size() + 5 > kMaxPayloadBytes) continue;
        s += badges()[static_cast<size_t>(i)].code, s += kDigits[d / 1296], s += kDigits[d / 36 % 36], s += kDigits[d % 36];
        if (g.seen) s += '*';
    }
    return s;
}
inline bool parse_codes(const std::string& s, size_t at, std::vector<ShownProfile::Got>& out) {
    std::vector<ShownProfile::Got> v;
    while (at < s.size()) {
        if (at + 4 > s.size()) return false;
        int d = 0;
        for (size_t i = 1; i < 4; ++i) {
            const char c = s[at + i];
            const int n = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : -1;
            if (n < 0) return false;
            d = d * 36 + n;
        }
        const char code = s[at];
        at += 4;
        const bool seen = at < s.size() && s[at] == '*';
        at += seen;
        for (const auto& b : badges()) if (b.code == code && !b.later && std::none_of(v.begin(), v.end(), [&](const ShownProfile::Got& g) { return g.key == b.key; })) v.push_back({b.key, d, seen});  // (a badge of a newer launcher is left out)
    }
    out = v;
    return true;
}
inline bool parse_profile_more(const std::string& s, uint64_t& id, std::vector<ShownProfile::Got>& out) {
    if (s.size() > kMaxPayloadBytes || s.compare(0, 7, "pro2|1|") != 0) return false;
    const size_t bar = s.find('|', 7);
    std::vector<ShownProfile::Got> v;
    if (bar == std::string::npos || !lobby_parse_u64(s.substr(7, bar - 7), id) || id == 0 || !parse_codes(s, bar + 1, v)) return false;
    out.clear();
    for (const auto& g : v) if (badge_at(g.key) >= kTeamBadges) out.push_back(g);
    return true;
}
// The two halves of a profile come by themselves: `now` takes the half (more or not) of `from`
inline void take_half(std::vector<ShownProfile::Got>& now, const std::vector<ShownProfile::Got>& from, bool more) {
    std::vector<ShownProfile::Got> v;
    for (const bool half : {false, true}) for (const auto& g : half == more ? from : now) if ((badge_at(g.key) >= kTeamBadges) == half) v.push_back(g);
    now = v;
}
inline std::string profile_text(uint64_t id, const ShownProfile& p) {
    std::string s = "prof|1|" + std::to_string(id) + "|" + std::to_string(std::clamp(p.speedrun_s, 0, 999999)) + "|" + (plain_key(p.character) ? p.character : std::string()) + "|";
    return s + codes_text(p.got, false, s.size());
}
inline std::string profile_more_text(uint64_t id, const ShownProfile& p) {
    const std::string s = "pro2|1|" + std::to_string(id) + "|";
    return s + codes_text(p.got, true, s.size());
}
inline bool parse_profile(const std::string& s, uint64_t& id, ShownProfile& out) {
    static const char kHead[] = "prof|1|";
    size_t at = sizeof(kHead) - 1;
    if (s.size() > kMaxPayloadBytes || s.compare(0, at, kHead) != 0) return false;
    std::string f[3];
    for (auto& x : f) {
        const size_t bar = s.find('|', at);
        if (bar == std::string::npos) return false;
        x = s.substr(at, bar - at), at = bar + 1;
    }
    uint64_t run = 0;
    if (!lobby_parse_u64(f[0], id) || id == 0 || !lobby_parse_u64(f[1], run) || run > 999999 || !plain_key(f[2])) return false;
    ShownProfile p;
    p.have = true, p.speedrun_s = static_cast<int>(run), p.character = f[2];
    if (!parse_codes(s, at, p.got)) return false;
    out = p;
    return true;
}

// ---- the facts
struct CardFacts {
    struct Run { std::string id; int rank = 0, diff = 0, with = 0; bool together = false; int players = 2, falls = -1; bool seed = false; };  // a main game that came to its end: how hard it counts as (CFG.runs), parts passed together, was the other player there at the end
    std::vector<Run> runs;
    int round = 0;             // the highest round of endless Nightmare that was reached
    double speedrun_s = -1;    // the best valid speedrun, -1 = none
    struct Episode { int n = 0; std::string key; bool both = false; int rank = 0, diff = 0, s = 0; };  // (13.187: the easiest balancing and difficulty it was played on together, and for how long)
     // (13.149) a DLC that came to its end: 1, 2, 3 ...; was the other player in it
    std::vector<Episode> eps;
    int helped = 0, won21 = 0, clean21 = 0, exact21 = 0, rounds21 = 0;  // friends helped up; 21 against each other: games, games without losing a life, rounds with exactly 21
    struct Live { int round = 0, k = 0; std::string id, ep; bool both = false; } live;  // (13.130) what is going on now: endless round (0 = none), the main game's run and its part
    std::string clock_id;      // the speedrun that is going on, "" = none
    double clock_s = 0;
    bool folder = false;       // the game's data folder was there to be read
};
constexpr int kPartsTogether = 6;  // of 8 (UNLOCKS.md)
// (13.157, the owner: "fix the badge rule") A run that was taken up from a save without a record ("L4-...": four parts were over then) can not have six parts: the rest of the game is asked for, six parts at the most.
// It earns "Out of the house" and nothing that says how the whole game was played. -1: a run from its beginning.
inline int late_from(const std::string& id) { return id.size() > 2 && id[0] == 'L' && id[1] >= '0' && id[1] <= '7' && id[2] == '-' ? id[1] - '0' : -1; }
inline int parts_needed(const std::string& id) { const int from = late_from(id); return from < 0 ? kPartsTogether : std::min(kPartsTogether, 8 - from); }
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
            if (const auto* id = r.get("id")) x.id = id->str.substr(0, 40);
            x.rank = json_int(r.get("rank"), 0, 3, 0), x.diff = json_int(r.get("diff"), 0, 2, 0), x.with = json_int(r.get("with"), 0, 8, 0);
            const auto* t = r.get("together");
            x.together = t && t->type == mini::Value::Type::Bool && t->b;
            const auto* seed = r.get("seed");  // (13.149)
            x.players = json_int(r.get("players"), 1, 4, 2), x.falls = json_int(r.get("falls"), 0, 100000, -1), x.seed = seed && seed->type == mini::Value::Type::Bool && seed->b;
            f.runs.push_back(x);
        }
    if (const auto* l = v.get("live"); l && l->type == mini::Value::Type::Obj) {  // (13.130)
        f.live.round = json_int(l->get("round"), 0, 100000, 0), f.live.k = json_int(l->get("k"), 0, 8, 0);
        if (const auto* id = l->get("id")) f.live.id = id->str.substr(0, 40);
        if (const auto* ep = l->get("ep")) f.live.ep = ep->str.substr(0, 8);  // (13.149)
        const auto* both = l->get("both");
        f.live.both = both && both->type == mini::Value::Type::Bool && both->b;
    }
    if (const auto* e = v.get("eps"); e && e->type == mini::Value::Type::Arr)  // (13.149)
        for (const auto& x : e->arr) {
            const auto *key = x.get("key"), *both = x.get("both");
            if (const int n = json_int(x.get("n"), 1, 1000000, 0); n && key) f.eps.push_back({n, key->str.substr(0, 8), both && both->type == mini::Value::Type::Bool && both->b, json_int(x.get("rank"), 0, 3, 0), json_int(x.get("diff"), 0, 2, 0), json_int(x.get("s"), 0, 1000000, 0)});
        }
    f.helped = json_int(v.get("helped"), 0, 1000000, 0);
    if (const auto* d = v.get("duel")) f.won21 = json_int(d->get("won"), 0, 1000000, 0), f.clean21 = json_int(d->get("clean"), 0, 1000000, 0), f.exact21 = json_int(d->get("exact"), 0, 1000000, 0), f.rounds21 = json_int(d->get("rounds"), 0, 1000000, 0);
}
inline void read_speedruns(const std::string& text, CardFacts& f) {  // re7mp/speedrun.json: "best" holds only valid runs, by category; the eighth split is the end
    mini::Value v;
    if (!mini::parse(text, v)) return;
    if (const auto* r = v.get("run"); r && r->type == mini::Value::Type::Obj) {  // (13.130)
        const auto *id = r->get("id"), *t = r->get("t");
        if (id && t && t->type == mini::Value::Type::Num && t->num >= 0) f.clock_id = id->type == mini::Value::Type::Num ? std::to_string(static_cast<long long>(id->num)) : id->str.substr(0, 40), f.clock_s = t->num;
    }
    const auto* best = v.get("best");
    if (!best) return;
    for (const auto& kv : best->obj) {
        const auto* s = kv.second.get("splits");
        if (!s || s->type != mini::Value::Type::Arr || s->arr.size() < 8 || s->arr[7].type != mini::Value::Type::Num) continue;
        const double t = s->arr[7].num;
        if (t > 0 && (f.speedrun_s < 0 || t < f.speedrun_s)) f.speedrun_s = t;
    }
}

// ---- (13.142) RESIDENT EVIL 8. croissant's mod (RE8-coop 0.8.4 and later, coop8_badges.lua) writes reframework/data/coop8_badges.json every 10 s and when something is finished; docs/BADGES.md.
struct Re8Facts {
    struct Event { int n = 0, friends = 0, seen = 0; double t = 0, together_s = 0, difficulty = 0; std::string what, stage; bool won = false; };  // n: 1, 2, 3 ... in this start of the game
    bool ok = false, playing = false;
    double run = 0, beat = 0, difficulty = 0;  // run: another number at each start of the game; beat: goes up at each writing
    std::map<std::string, double> together;    // seconds with a friend in the same chapter, since the game was started
    std::vector<Event> events;
};
inline bool re8_story_chapter(const std::string& c) { return c.size() <= 24 && c.compare(0, 7, "Chapter") == 0 && c.compare(0, 9, "Chapter10") != 0; }
inline bool re8_rose_chapter(const std::string& c) { return c.size() <= 24 && c.compare(0, 9, "Chapter10") == 0; }
inline int re8_level(double difficulty) { return difficulty == 3214231311.0 ? 2 : difficulty == 4054003385.0 ? 1 : 0; }  // Village of Shadows, Hardcore, anything else (0 = the game did not say). The numbers: read from the game by croissant
inline bool read_re8_facts(const std::string& text, Re8Facts& out) {  // false: half written, or not such a file
    using T = mini::Value::Type;
    mini::Value v;
    if (!mini::parse(text, v) || v.type != T::Obj || json_int(v.get("format"), 0, 1000, 0) != 1) return false;
    const auto num = [](const mini::Value* x) { return x && x->type == T::Num && x->num >= 0 && x->num < 1e15 ? x->num : 0.0; };
    const auto yes = [](const mini::Value* x) { return x && x->type == T::Bool && x->b; };
    Re8Facts f;
    f.run = num(v.get("run")), f.beat = num(v.get("beat")), f.difficulty = num(v.get("difficulty")), f.playing = yes(v.get("playing"));
    if (f.run <= 0 || f.beat <= 0) return false;
    if (const auto* t = v.get("together"); t && t->type == T::Obj) for (const auto& kv : t->obj) if (f.together.size() < 64 && (re8_story_chapter(kv.first) || re8_rose_chapter(kv.first))) f.together[kv.first] = num(&kv.second);
    if (const auto* e = v.get("events"); e && e->type == T::Arr) for (const auto& x : e->arr) {
        Re8Facts::Event a;
        a.n = json_int(x.get("n"), 1, 1000000, 0), a.friends = json_int(x.get("friends"), 0, 3, 0), a.seen = json_int(x.get("seen"), 0, 3, 0);
        a.t = num(x.get("t")), a.together_s = num(x.get("together_s")), a.difficulty = num(x.get("difficulty"));
        if (const auto* w = x.get("what")) a.what = w->str.substr(0, 20);
        if (const auto* s = x.get("stage")) a.stage = s->type == T::Num ? std::to_string(static_cast<long long>(num(s))) : s->str.substr(0, 40);
        if (const auto* g = x.get("game_over")) a.won = g->type == T::Bool && !g->b;  // (a lost stage has a rank too)
        if (a.n) f.events.push_back(a);
    }
    f.ok = true;
    out = f;
    return true;
}

// ---- the card itself
// (13.187, 1 Jan, the owner's list) WHAT OPENS A LOCKED CHARACTER. A badge that is earned for the same thing does it by itself, also one from before; the others are written down when it happens (RankCard::opened).
struct CharacterUnlock { const char* character; const char* badge; };
inline const std::vector<CharacterUnlock>& character_unlocks() {
    static const std::vector<CharacterUnlock> v = {{"molded", "two"}, {"molded_blade", "nig"}, {"molded_fat", "mad"},  // UNLOCKS.md, 28 Dec
        {"jack_before", "ddau"}, {"marguerite_before", "ddau"}, {"lucas_before", "ddau"}, {"lucas_nah", "dnah"}, {"molded_swamp", "deoz"}, {"hoffman", "t21w"},  // (a game of 21 is won by winning rounds)
        {"swamp_man", nullptr}, {"molded_white", nullptr}, {"molded_white_fat", nullptr}, {"lucas_mutated", nullptr}};
    return v;
}
struct RankCard {
    std::map<std::string, std::string> earned;  // key -> the day
    std::map<std::string, std::string> opened;  // (13.187) characters, by their key -> the day
    double together_s = 0;                      // played with a real second player
    int round = 0;
    double speedrun_s = -1;
    std::vector<std::string> worn;
    Tape tape;                                  // the one the others see
    std::vector<Tape> saved;
    int helped = 0;                             // (13.149) friends helped up while this window was open
    int best_rank = 0;                          // (13.187) the highest that was reached: a new badge raises the ceiling, and nobody falls
    uint64_t steam8 = 0;                        // RE8's on Steam
    uint64_t steam = 0;                         // (13.187) RE7's achievements on Steam, a bit for each (steam_trophies.hpp); not kept in this file
    int creator = 0;                            // (13.133) the pass is good for this account (13.140: pass_kind, 1 = the creator, 2 = the creator of RE8 co-op, 3 = a tester); not kept in this file
    int reach() const { return creator == 1 ? kCreatorOnly : creator ? kCreatorOnly - 1 : points(); }  // what is unlocked

    bool opens(const std::string& character) const {  // (13.187) a locked character that was earned here
        for (const auto& u : character_unlocks()) if (character == u.character) return opened.count(character) != 0 || (u.badge && earned.count(u.badge) != 0);
        return false;
    }
    std::string open_characters(bool all) const {  // "molded hoffman"; all: a creator
        std::string s;
        for (const auto& u : character_unlocks()) if (all || opens(u.character)) s += (s.empty() ? "" : " ") + std::string(u.character);
        return s;
    }
    int points() const {
        int p = 0;
        for (const auto& e : earned) if (const int i = badge_at(e.first); i >= 0) p += badges()[static_cast<size_t>(i)].metal == 3 ? 4 : badges()[static_cast<size_t>(i)].metal;
        return p;
    }
    // (13.148, the owner: "as a par of being a creator I should have everything unlocked on max too, same with croissant") Both creators have every badge to wear and the highest rank. What was really earned keeps its
    // day; the rest has none, and is shown as a creator's, not as earned.
    bool has(const std::string& k) const { if (const int s = steam_badge(k)) return ((s > 100 ? steam8 >> (s - 101) : steam >> (s - 1)) & 1u) != 0; const int i = badge_at(k); return earned.count(k) != 0 || (creator != 0 && i >= 0 && !badges()[static_cast<size_t>(i)].later); }
    int rank() const { return std::max(rank_of(shown_points()), best_rank); }
    int shown_points() const { int p = 0; for (const auto& b : badges()) if (has(b.key)) p += b.metal == 3 ? 4 : b.metal; return p; }
    bool wears(const std::string& k) const { return std::find(worn.begin(), worn.end(), k) != worn.end(); }
    bool toggle(const std::string& k) {  // false: not earned, or there are three already
        if (const auto it = std::find(worn.begin(), worn.end(), k); it != worn.end()) { worn.erase(it); return true; }
        if (!has(k) || !wearable(k) || worn.size() >= kWornMax) return false;
        worn.push_back(k);
        return true;
    }
    // (13.130) WHAT THIS LAUNCHER SAW. Kept with the card: a main game takes days and many starts.
    struct Seen { int parts = 0; double s = 0; };  // of one run: a bit for each part that went by, and the seconds, both with RE7 running and the other player's link up
    std::map<std::string, Seen> runs;
    std::string clock_id;             // the speedrun being watched, and how much of its clock went by here
    double clock_seen = 0;
    bool old_speedruns = false;       // the times from before the card were taken over (once; nobody watched them)
    std::set<std::string> confirmed;  // badges another player's launcher saw end too

    struct Now { double t = 0; bool game = false, together = false; };  // seconds that only go up; RE7 is running; a real second player is linked and in the game
    static constexpr double kEpisodeS = 300, kPartyS = 60;  // (13.149) of a DLC, both in it; a stage of the birthday takes a few minutes
    static constexpr double kRoundS = 20, kRunS = 45 * 60, kGapS = 60, kFreshS = 30 * 60;
    static constexpr size_t kRunsKept = 8;

    // About once a second. Returns what is newly earned; `why` gets a line when something was finished that does not count.
    std::vector<std::string> watch(const CardFacts& f, const Now& n, const std::string& today, std::vector<std::string>* why = nullptr) {
        std::vector<std::string> fresh;
        const auto give = [&](const std::string& k, bool yes) { if (yes && !earned.count(k)) earned[k] = today, fresh.push_back(k); };
        const auto say = [&](const std::string& key, const std::string& text) { if (why && w_.said.insert(key).second) why->push_back(text); };
        const double dt = w_.t < 0 ? 0 : std::clamp(n.t - w_.t, 0.0, 5.0);
        w_.t = n.t;
        if (n.together) w_.together_at = n.t;
        const bool with = w_.together_at >= 0 && n.t - w_.together_at <= kGapS;  // (a short gap of the link is no end of the session)
        for (const int h : {1, 10, 50, 100}) give("h" + std::to_string(h), together_s >= h * 3600.0);
        if (!old_speedruns && f.folder) {
            old_speedruns = true;
            if (f.speedrun_s > 0 && (speedrun_s < 0 || f.speedrun_s < speedrun_s)) speedrun_s = f.speedrun_s;
        }
        if (!n.game) {  // the files only hold what was before
            w_.round = w_.first = 0, w_.id.clear(), w_.k = -1, w_.clock = -1;
            w_.counted = false, w_.ep.clear(), w_.ep_s = 0;
        } else {
            watch_more(f, n, dt, with, today, give, say);
            // endless Nightmare: a boss counts when the two rounds before it, its own and the start of the next went by here
            const int r = f.live.round;
            if (r != 0 && r != w_.round) {  // (0: between two waves, or no run)
                if (r != w_.round + 1 || w_.round == 0 || n.t - w_.round_at < kRoundS) w_.first = r;
                w_.round = r, w_.round_at = n.t;
                for (const int b : {6, 11, 16, 21, 26}) {
                    if (r != b + 1) continue;
                    give("e" + std::to_string(b), w_.first <= b - 2);
                    if (!earned.count("e" + std::to_string(b))) say("e" + std::to_string(b), "Round " + std::to_string(b) + " of endless Nightmare is not counted: the launcher has to be open from two rounds before it.");
                }
                give("e30", r == 30 && w_.first <= 27);
                if (r - w_.first >= 3 || w_.first == 1) round = std::max(round, r);
            }
            // the main game: a part counts when it ended here with the other player there
            if (f.live.id.empty() || f.live.id != w_.id) w_.id = f.live.id, w_.k = f.live.id.empty() ? -1 : f.live.k;
            else {
                Seen& run = runs[w_.id];
                if (n.together) run.s += dt;
                if (f.live.k > w_.k && with) {
                    for (int p = std::max(w_.k + 1, f.live.k - 1); p <= f.live.k; ++p) run.parts |= 1 << (p - 1);  // (two at once at the most: who joins somebody further on is pulled ahead)
                    if (f.live.k == 8) w_.ended[w_.id] = n.t;
                }
                w_.k = f.live.k;
                while (runs.size() > kRunsKept) {  // the oldest goes (an id begins with the time)
                    auto old = runs.begin();
                    if (old->first == w_.id) ++old;
                    runs.erase(old);
                }
            }
            // a speedrun: how much of its clock went by here
            if (!f.clock_id.empty()) {
                if (f.clock_id != clock_id) clock_id = f.clock_id, clock_seen = 0, w_.clock = -1;
                if (w_.clock >= 0 && f.clock_s > w_.clock) clock_seen += std::min(f.clock_s - w_.clock, (n.t - w_.clock_at) * 1.2 + 2);
                if (f.clock_s != w_.clock) w_.clock = f.clock_s, w_.clock_at = n.t;
            }
        }
        for (const auto& r : f.runs) {
            const auto it = runs.find(r.id);
            int parts = 0;
            if (it != runs.end()) for (int p = 0; p < 8; ++p) parts += (it->second.parts >> p) & 1;
            const auto at = w_.ended.find(r.id);
            const bool ended = it != runs.end() && (it->second.parts & 128) != 0;
            const int need = parts_needed(r.id);  // (13.157)
            if (!r.together || r.with < need || !ended || parts < need || it->second.s < kRunS * need / kPartsTogether) {
                if (at != w_.ended.end()) say("run" + r.id, "The main game was finished, but it gives no badge: " + (parts < need ? "the launcher saw " + std::to_string(parts) + " of its 8 parts played together (" + std::to_string(need) + " are needed)." : std::string("too little of it was played together.")));
                continue;
            }
            std::vector<std::string> keys{"fin"};
            if (late_from(r.id) >= 0) {  // (13.157)
                give("fin", true);
                if (at != w_.ended.end() && n.t - at->second <= kFreshS) w_.proof["fin"] = at->second;
                continue;
            }
            if (r.rank >= 1) keys.push_back("two");
            if (r.rank >= 3 && r.diff >= 1) keys.push_back("nig");
            if (r.rank >= 3 && r.diff >= 2) keys.push_back("mad");
            if (r.falls == 0) keys.push_back("nob");  // (13.149)
            if (r.players >= 4) keys.push_back("four");
            if (r.seed) keys.push_back("shuf");
            for (const auto& k : keys) {
                give(k, true);
                if (at != w_.ended.end() && n.t - at->second <= kFreshS) w_.proof[k] = at->second;
            }
        }
        if (n.game && old_speedruns && f.speedrun_s > 0 && f.clock_id.empty() && (speedrun_s < 0 || f.speedrun_s < speedrun_s - 0.05)) {
            const double t = f.speedrun_s;
            if (clock_seen >= 0.7 * t && w_.clock >= t - 60 && w_.clock <= t + 5) {
                speedrun_s = t;
                w_.proof["sr"] = n.t;
                if (t < 4 * 3600) w_.proof["sr4"] = n.t;
            } else say("sr" + std::to_string(t), "A speedrun time is not counted: the launcher has to be open while it is run.");
        }
        give("sr", speedrun_s > 0);
        give("sr4", speedrun_s > 0 && speedrun_s < 4 * 3600);
        best_rank = std::max(best_rank, rank_of(points()));
        return fresh;
    }
    // (13.149) The ends of the DLCs, helping, 21: numbers that only go up. What they are when RE7 or this window is started gives nothing, what they go up by counts.
    template <class Give, class Say>
    void watch_more(const CardFacts& f, const Now& n, double dt, bool with, const std::string& today, const Give& give, const Say& say) {
        int last = 0;
        for (const auto& e : f.eps) last = std::max(last, e.n);
        if (!w_.counted || last < w_.ep_n) w_.counted = true, w_.ep_n = last, w_.helped = f.helped, w_.won21 = f.won21, w_.clean21 = f.clean21, w_.exact21 = f.exact21, w_.rounds21 = f.rounds21;
        if (!f.live.ep.empty() && f.live.ep != w_.ep) w_.ep = f.live.ep, w_.ep_s = 0;  // (empty: a load, the menu)
        if (f.live.both && n.together && f.live.ep == w_.ep) w_.ep_s += dt;
        for (const auto& e : f.eps) {
            if (e.n <= w_.ep_n) continue;
            w_.ep_n = e.n;
            const std::string k = "d" + e.key;
            if (badge_at(k) < 0) continue;
            if (e.both && with && e.key == w_.ep && w_.ep_s >= (e.key == "bir" ? kPartyS : kEpisodeS)) give(k, true), w_.proof[k] = n.t, open_by(e, today, say);
            else say(k + std::to_string(e.n), "A DLC was finished, but it gives no badge: " + std::string(e.both && with ? "too little of it was played together while this window was open." : "the other player was not in it at its end."));
            w_.ep_s = 0;
        }
        give("dall", std::all_of(std::begin(kDlcBadges), std::end(kDlcBadges), [&](const char* k) { return earned.count(k) != 0; }));
        if (f.helped > w_.helped && with) helped = std::min(helped + std::min(f.helped - w_.helped, 5), 100000);
        w_.helped = f.helped;
        give("rev", helped >= 1), give("rev25", helped >= 25);
        if (with && f.rounds21 > w_.rounds21) opened.emplace("hoffman", today);  // (13.187)
        w_.rounds21 = f.rounds21;
        if (with) give("t21w", f.won21 > w_.won21), give("t21c", f.clean21 > w_.clean21), give("t21x", f.exact21 > w_.exact21);
        w_.won21 = f.won21, w_.clean21 = f.clean21, w_.exact21 = f.exact21;
    }
    // (13.187) What an end of Not a Hero or End of Zoe opens by how hard it was. The balancing exists only in co-op. kUnlockS: that long it has to have been played together, or a save just before the end would do.
    static constexpr int kUnlockS = 600;
    template <class Say>
    void open_by(const CardFacts::Episode& e, const std::string& today, const Say& say) {
        if (e.key != "nah" && e.key != "eoz") return;
        static const char* const kRank[] = {"no balancing preset", "Two players", "Hard", "Nightmare"};
        static const char* const kDiff[] = {"Casual", "Normal", "Professional"};
        const bool nah = e.key == "nah", enough = e.s >= kUnlockS;
        const auto open = [&](const char* c, bool yes) { if (yes && enough) opened.emplace(c, today); };
        if (nah) open("molded_white_fat", e.diff >= 2), open("molded_white", e.rank >= 2), open("lucas_mutated", e.diff >= 2 && e.rank >= 3);
        else open("swamp_man", e.rank >= 2);
        say("how" + e.key + std::to_string(e.n), std::string(nah ? "Not a Hero" : "End of Zoe") + " was finished together. For the characters it counts as " + (nah ? std::string(kDiff[e.diff]) + ", " : std::string()) + "balancing: " + kRank[e.rank] +
            (enough ? "." : ", but it was played together for less than 10 minutes, so it opens nothing that asks for that."));
    }
    static constexpr const char* kDlcBadges[] = {"dbed", "ddau", "dbir", "demd", "dnah", "deoz"};
    // (13.142) RESIDENT EVIL 8, about once a second. The rule of the other badges: only what goes by while this window is open. What the file already holds at the first look gives nothing.
    // The story takes days: its seconds are kept by chapter and difficulty (re8). Returns what is newly earned; `news`: something of the card changed that has to be kept.
    static constexpr double kRe8StoryS = 45 * 60, kRe8RoseS = 30 * 60, kRe8LastS = 60, kRe8ChapterS = 60, kRe8SeenS = 900;
    static constexpr int kRe8StoryParts = 5, kRe8RoseParts = 3;
    std::map<std::string, std::array<double, 3>> re8;  // chapter -> seconds with a friend: on any lower difficulty, on Hardcore, on Village of Shadows
    std::vector<std::string> watch_re8(const Re8Facts& f, double t, bool game, const std::string& today, bool& news, std::vector<std::string>* why = nullptr) {
        std::vector<std::string> fresh;
        if (!game) { v_ = Village{}; return fresh; }
        if (!f.ok) return fresh;  // read while it was being written: the next look
        if (f.run != v_.run || f.beat < v_.beat) {
            v_ = Village{};
            v_.run = f.run, v_.beat = f.beat, v_.beat_at = t, v_.together = f.together;
            for (const auto& e : f.events) v_.done = std::max(v_.done, e.n);
            return fresh;
        }
        if (f.beat == v_.beat) return fresh;
        const double most = (t - v_.beat_at) * 1.2 + 12;  // no more seconds than went by here (it writes every 10 s)
        for (const auto& c : f.together) {
            const double d = std::min(c.second - v_.together[c.first], most);
            if (d > 0 && (re8.count(c.first) || re8.size() < 64)) re8[c.first][static_cast<size_t>(re8_level(f.difficulty))] += d, news = true;
        }
        v_.beat = f.beat, v_.beat_at = t, v_.together = f.together;
        const auto enough = [&](bool rose, int level, double seconds, int parts) {
            double s = 0;
            int n = 0;
            for (const auto& c : re8) {
                if (rose ? !re8_rose_chapter(c.first) : !re8_story_chapter(c.first)) continue;
                double x = 0;
                for (int l = level; l < 3; ++l) x += c.second[static_cast<size_t>(l)];
                s += x, n += x >= kRe8ChapterS;
            }
            return s >= seconds && n >= parts;
        };
        for (const auto& e : f.events) {
            if (e.n > v_.done) {
                v_.done = e.n;
                std::vector<std::string>& keys = v_.gave[e.n];
                const bool with = e.friends > 0 && e.together_s >= kRe8LastS;
                if (e.what == "story" && with) {
                    const int level = re8_level(e.difficulty);
                    if (enough(false, 0, kRe8StoryS, kRe8StoryParts)) keys.push_back("vfin");
                    if (level >= 1 && enough(false, 1, kRe8StoryS, kRe8StoryParts)) keys.push_back("vhard");
                    if (level >= 2 && enough(false, 2, kRe8StoryS, kRe8StoryParts)) keys.push_back("vos");
                } else if (e.what == "rose" && with && enough(true, 0, kRe8RoseS, kRe8RoseParts)) keys.push_back("vrose");
                else if (e.what == "mercenaries" && with && e.won) keys.push_back("vmerc");
                for (const auto& k : keys) if (!earned.count(k)) earned[k] = today, fresh.push_back(k), news = true;
                if (keys.empty() && why && (e.what == "story" || e.what == "rose"))
                    why->push_back((e.what == "rose" ? std::string("Shadows of Rose") : std::string("Resident Evil 8's story")) + " was finished, but it gives no badge: " + (with ? "the launcher saw too little of it played together." : "no friend was there at its end."));
            }
            // The witness is the friend's game (it says when it finishes the same thing). RE8-coop 0.8.4 counts one such word for every finish of the same thing within 15 minutes, also for one played alone
            // later (seen in a simulation, 30 Dec): so no tick when the same thing was finished shortly before.
            const auto g = v_.gave.find(e.n);
            if (e.seen <= 0 || g == v_.gave.end()) continue;
            bool again = false;
            for (const auto& o : f.events) again = again || (o.n < e.n && o.what == e.what && o.stage == e.stage && e.t - o.t <= 2 * kRe8SeenS);
            if (!again) for (const auto& k : g->second) if (confirmed.insert(k).second) news = true;
        }
        return fresh;
    }
    // What this launcher saw end in the last half hour: it can confirm that for the others, and asks them for what has no mark yet
    std::vector<std::string> can_confirm() const {
        std::vector<std::string> o;
        for (const auto& p : w_.proof) if (w_.t - p.second <= kFreshS) o.push_back(p.first);
        return o;
    }
    std::vector<std::string> to_confirm() const {
        std::vector<std::string> o;
        for (const auto& k : can_confirm()) if (earned.count(k) && !confirmed.count(k)) o.push_back(k);
        return o;
    }
    bool may_wear(int i) const { return sticker_open(i, reach(), [&](const std::string& b) { return earned.count(b) != 0; }); }  // (13.147)
    ShownProfile profile(const std::string& character) const {  // (13.143) in the order of badges()
        ShownProfile p;
        p.have = true, p.speedrun_s = speedrun_s > 0 ? static_cast<int>(speedrun_s) : 0, p.character = character;
        for (const auto& b : badges()) {
            const auto it = earned.find(b.key);
            if (it != earned.end()) p.got.push_back({b.key, day_number(it->second), confirmed.count(b.key) != 0});
            else if (has(b.key)) p.got.push_back({b.key, 0, false});
        }
        p.have_sticks = true, p.sticks = shown().tape.sticks;
        return p;
    }
    ShownCard shown() const {
        ShownCard c;
        c.have = true, c.rank = std::max(rank_of(points()), best_rank), c.minutes = static_cast<int>(std::min(together_s / 60, 9999999.0)), c.round = std::min(round, 100000), c.tape = tape;
        for (const auto& k : worn) if (has(k)) c.worn.push_back(k);  // (a creator's, while the pass is not here: not worn)
        for (const auto& k : c.worn) if (confirmed.count(k)) c.seen.push_back(k);
        c.tape.line = clean_tape_line(tape.line);
        if (!extra_open(finishes(), tape.finish, reach())) c.tape.finish = 0;  // (13.131)
        c.tape.sticks.clear();  // (13.147)
        for (const auto& k : tape.sticks) if (c.tape.sticks.size() < kSticksMax && may_wear(k.id)) c.tape.sticks.push_back(k);
        if (!tape.sticks.empty()) {  // an older launcher shows one, of the ten it knows
            c.tape.sticker = 0;
            for (const auto& k : c.tape.sticks) if (k.id <= 9 && !c.tape.sticker) c.tape.sticker = k.id;
        } else if (!may_wear(tape.sticker)) c.tape.sticker = 0;
        if (creator) c.rank = kRanks - 1;
        if (!picture_open(tape.pic, reach())) c.tape.pic.clear();
        return c;
    }

private:
    struct Watching {  // since this launcher was opened
        double t = -1, together_at = -1, round_at = 0, clock = -1, clock_at = 0;
        int round = 0, first = 0, k = -1;
        std::string id;
        bool counted = false;  // (13.149)
        std::string ep;
        double ep_s = 0;
        int ep_n = 0, helped = 0, won21 = 0, clean21 = 0, exact21 = 0, rounds21 = 0;
        std::map<std::string, double> ended, proof;
        std::set<std::string> said;
    } w_;
    struct Village {  // (13.142) this start of RE8
        double run = 0, beat = 0, beat_at = 0;
        int done = 0;  // the last event looked at
        std::map<std::string, double> together;
        std::map<int, std::vector<std::string>> gave;  // event -> the badges it is good for
    } v_;
};

// ---- (13.130) THE WITNESS, launcher to launcher: "wit|1|ask|<badge,badge>" from the one who earned something, "wit|1|yes|<badge,badge>" from a launcher that saw the same end itself (can_confirm). Asked every
// 10 s for half an hour: the two games do not end in the same second. Only between launchers with a link of their own (the host and each joiner). An older launcher does not answer: no mark.
constexpr uint16_t kMsgWitness = 65009;
inline std::string witness_text(bool ask, const std::vector<std::string>& keys) {
    std::string s = ask ? "wit|1|ask|" : "wit|1|yes|";
    for (size_t i = 0; i < keys.size(); ++i) s += (i ? "," : "") + keys[i];
    return s;
}
inline bool parse_witness(const std::string& s, bool& ask, std::vector<std::string>& keys) {
    if (s.size() < 11 || s.size() > kMaxPayloadBytes || s.compare(0, 6, "wit|1|") != 0) return false;
    const std::string what = s.substr(6, 4);
    if (what != "ask|" && what != "yes|") return false;
    ask = what == "ask|";
    keys.clear();
    for (size_t i = 10; i < s.size();) {
        const size_t end = std::min(s.find(',', i), s.size());
        const std::string k = s.substr(i, end - i);
        if (badge_at(k) >= 0 && std::find(keys.begin(), keys.end(), k) == keys.end()) keys.push_back(k);
        i = end + 1;
    }
    return !keys.empty();
}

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
    const auto first_old = [](const Tape& t) { for (const auto& k : t.sticks) if (k.id <= 9) return k.id; return t.sticks.empty() ? t.sticker : 0; };
    const auto tape = [&](const Tape& t) { return "[\"" + tape_colours(t) + "\"," + card_quote(clean_tape_line(t.line)) + "," + std::to_string(t.finish) + "," + std::to_string(first_old(t)) + "," + card_quote(t.pic) + "]"; };
    std::string b = "{\"v\":1,\"earned\":{";
    bool first = true;
    for (const auto& e : c.earned) b += (first ? "" : ",") + card_quote(e.first) + ":" + card_quote(e.second), first = false;
    b += "},\"opened\":{";  // (13.187; an older launcher leaves it out when it writes the file again)
    first = true;
    for (const auto& e : c.opened) b += (first ? "" : ",") + card_quote(e.first) + ":" + card_quote(e.second), first = false;
    b += "},\"helped\":" + std::to_string(c.helped) + ",\"together_s\":" + std::to_string(static_cast<long long>(c.together_s)) + ",\"rank\":" + std::to_string(c.best_rank) + ",\"round\":" + std::to_string(c.round) + ",\"speedrun_s\":" + std::to_string(c.speedrun_s) + ",\"worn\":[";
    for (size_t i = 0; i < c.worn.size(); ++i) b += (i ? "," : "") + card_quote(c.worn[i]);
    b += "],\"confirmed\":[";
    first = true;
    for (const auto& k : c.confirmed) b += (first ? "" : ",") + card_quote(k), first = false;
    b += std::string("],\"old_speedruns\":") + (c.old_speedruns ? "true" : "false") + ",\"clock\":[" + card_quote(c.clock_id) + "," + std::to_string(static_cast<long long>(c.clock_seen)) + "],\"runs\":{";
    first = true;
    for (const auto& r : c.runs) b += (first ? "" : ",") + card_quote(r.first) + ":[" + std::to_string(r.second.parts) + "," + std::to_string(static_cast<long long>(r.second.s)) + "]", first = false;
    b += "},\"re8\":{";  // (13.142; an older launcher leaves it out when it writes the file again, and keeps the earned badges)
    first = true;
    for (const auto& r : c.re8) {
        b += (first ? "" : ",") + card_quote(r.first) + ":[", first = false;
        for (size_t i = 0; i < 3; ++i) b += (i ? "," : "") + std::to_string(static_cast<long long>(r.second[i]));
        b += "]";
    }
    b += "},\"tape\":" + tape(c.tape) + ",\"saved\":[";
    for (size_t i = 0; i < c.saved.size(); ++i) b += (i ? "," : "") + tape(c.saved[i]);
    const auto places = [](const Tape& t) { return card_quote(sticks_code(t.sticks.empty() && t.sticker > 0 ? std::vector<Stick>{old_stick(t.sticker)} : t.sticks)); };
    b += "],\"sticks\":[" + places(c.tape);  // (13.147) beside the tapes, not in them: an older launcher would drop a tape with something new in it
    for (const auto& t : c.saved) b += "," + places(t);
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
        if (t.type != T::Arr || (t.arr.size() != 2 && t.arr.size() != 5) || !parse_tape_colours(t.arr[0].str, x)) return false;
        x.line = clean_tape_line(t.arr[1].str);
        if (t.arr.size() == 5) x.finish = json_int(&t.arr[2], 0, static_cast<int>(finishes().size()) - 1, 0), x.sticker = json_int(&t.arr[3], 0, static_cast<int>(stickers().size()) - 1, 0), x.pic = picture_at(t.arr[4].str) >= 0 ? t.arr[4].str : std::string();
        return true;
    };
    RankCard r;
    if (const auto* e = c->get("earned")) for (const auto& kv : e->obj) if (kv.second.type == T::Str) r.earned[kv.first] = kv.second.str;  // (a newer launcher's badge is kept, only not shown)
    if (const auto* e = c->get("opened")) for (const auto& kv : e->obj) if (kv.second.type == T::Str && r.opened.size() < 64) r.opened[kv.first] = kv.second.str;  // (13.187)
    if (const auto* t = c->get("together_s"); t && t->type == T::Num && t->num >= 0) r.together_s = t->num;
    r.best_rank = json_int(c->get("rank"), 0, kRanks - 1, 0);  // (13.187)
    r.round = json_int(c->get("round"), 0, 100000, 0), r.helped = json_int(c->get("helped"), 0, 100000, 0);
    if (const auto* s = c->get("speedrun_s"); s && s->type == T::Num && s->num > 0) r.speedrun_s = s->num;
    if (const auto* w = c->get("worn")) for (const auto& k : w->arr) if (!r.wears(k.str) && wearable(k.str) && r.worn.size() < kWornMax) r.worn.push_back(k.str);  // (13.148: also one that is not earned: who is a creator is known only later, `shown` looks)
    // (13.130; a file of 13.129 has none of these)
    if (const auto* w = c->get("confirmed")) for (const auto& k : w->arr) if (r.earned.count(k.str)) r.confirmed.insert(k.str);
    if (const auto* o = c->get("old_speedruns")) r.old_speedruns = o->type == T::Bool && o->b;
    if (const auto* k = c->get("clock"); k && k->arr.size() == 2) r.clock_id = k->arr[0].str, r.clock_seen = std::max(0.0, k->arr[1].num);
    if (const auto* x = c->get("runs")) for (const auto& kv : x->obj) if (kv.second.arr.size() == 2) r.runs[kv.first] = {json_int(&kv.second.arr[0], 0, 255, 0), std::max(0.0, kv.second.arr[1].num)};
    if (const auto* x = c->get("re8")) for (const auto& kv : x->obj) {
        if (kv.second.arr.size() != 3 || r.re8.size() >= 64) continue;
        for (size_t i = 0; i < 3; ++i) r.re8[kv.first][i] = std::max(0.0, kv.second.arr[i].num);
    }
    if (const auto* t = c->get("tape")) tape(*t, r.tape);
    const auto* put = c->get("sticks");  // (13.147) the first: of the tape in use, then of the saved ones; none: a file from before, with one sticker
    const auto stick_on = [&](Tape& t, size_t at) {
        if (put && put->type == T::Arr && at < put->arr.size()) parse_sticks_code(put->arr[at].str, t.sticks);
        else if (t.sticker > 0) t.sticks = {old_stick(t.sticker)};
        t.sticker = 0;
    };
    stick_on(r.tape, 0);
    size_t nth = 0;
    if (const auto* s = c->get("saved")) for (const auto& t : s->arr) {
        ++nth;
        if (Tape x; r.saved.size() < kTapesMax && tape(t, x)) stick_on(x, nth), r.saved.push_back(x);
    }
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
