#pragma once
// (13.185, 1 Jan, the owner: "I think we should add peoples re7 steam achievements that they have completed for the rank card") RE7'S ACHIEVEMENTS ON STEAM. Each launcher reads its own player's from the file Steam keeps for
// its library page (userdata/<account>/config/librarycache/418370.json) and tells the others how many and which (kMsgTrophies); the names come from the reader's own file. Steam itself is not asked and nothing is written.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>

#include "json_mini.hpp"
#include "lobby.hpp"  // lobby_parse_u64

namespace re7mp {

struct Trophies {
    int got = -1, total = 0;  // got -1: not known
    uint64_t mask = 0;        // bit n - 1: ACHIEVEMENT_n is done; `got` may be more than the bits say (Steam lists only some of them for a player who has few)
    bool operator==(const Trophies& o) const { return got == o.got && total == o.total && mask == o.mask; }
    bool operator!=(const Trophies& o) const { return !(*this == o); }
};
inline int trophy_number(const std::string& id) {  // "ACHIEVEMENT_07" -> 7, 0 = none of these
    static const std::string head = "ACHIEVEMENT_";
    uint64_t n = 0;
    return id.size() > head.size() && id.size() < head.size() + 4 && id.compare(0, head.size(), head) == 0 && lobby_parse_u64(id.substr(head.size()), n) && n >= 1 && n <= 64 ? static_cast<int>(n) : 0;
}
// The library page's file: [["achievements", {"data": {"vecHighlight": [...], "vecUnachieved": [...], "nTotal", "nAchieved"}}], ["achievementmap", {"data": "<JSON text with every name>"}], ...]
inline Trophies read_trophies(const std::string& text, std::map<int, std::string>* names = nullptr) {
    Trophies t;
    mini::Value v;
    if (text.size() > 4u * 1024 * 1024 || !mini::parse(text, v) || v.type != mini::Value::Type::Arr) return t;
    uint64_t done = 0, open = 0;
    int opened = 0;
    for (const auto& pair : v.arr) {
        if (pair.type != mini::Value::Type::Arr || pair.arr.size() < 2) continue;
        const std::string& key = pair.arr[0].str;
        const mini::Value* d = pair.arr[1].get("data");
        if (!d) continue;
        if (key == "achievements") {
            const auto number = [&](const char* k) { const auto* n = d->get(k); return n && n->type == mini::Value::Type::Num && n->num >= 0 && n->num <= 1000 ? static_cast<int>(n->num) : -1; };
            t.got = number("nAchieved"), t.total = std::max(0, number("nTotal"));
            for (const char* list : {"vecHighlight", "vecAchievedHidden", "vecUnachieved"})
                if (const auto* l = d->get(list); l && l->type == mini::Value::Type::Arr)
                    for (const auto& a : l->arr) {
                        const auto *id = a.get("strID"), *yes = a.get("bAchieved"), *name = a.get("strName");
                        const int n = id ? trophy_number(id->str) : 0;
                        if (!n) continue;
                        const uint64_t bit = 1ull << (n - 1);
                        if (names && name) (*names)[n] = name->str;
                        if (yes && yes->type == mini::Value::Type::Bool && yes->b) done |= bit;
                        else if (!(open & bit)) open |= bit, ++opened;
                    }
        } else if (key == "achievementmap") {
            mini::Value m;
            if (!mini::parse(d->str, m) || m.type != mini::Value::Type::Arr) continue;
            for (const auto& app : m.arr)
                if (app.type == mini::Value::Type::Arr && app.arr.size() > 1 && app.arr[1].type == mini::Value::Type::Arr)
                    for (const auto& a : app.arr[1].arr)
                        if (a.type == mini::Value::Type::Arr && a.arr.size() > 1)
                            if (const int n = trophy_number(a.arr[0].str)) if (const auto* name = a.arr[1].get("strName"); names && name) (*names)[n] = name->str;
        }
    }
    if (t.got < 0 || t.got > t.total) return Trophies{};
    if (t.total <= 64 && opened == t.total - t.got) t.mask = (t.total == 64 ? ~0ull : (1ull << t.total) - 1) & ~open;  // the list of the open ones is whole: every other one is done (READ: they are numbered 1 to 58 without a gap)
    else t.mask = done;
    return t;
}
// Every name, from Steam's list of the game (appcache/stats/UserGameStatsSchema_418370.bin: "\1name\0ACHIEVEMENT_58\0 ... \0name\0\1english\0<the name>\0"). Only names that are missing are put in.
// icons: the picture of each, "<40 hexadecimal>.jpg", as Steam names it on its picture server.
inline void read_trophy_names(const std::string& bin, std::map<int, std::string>& names, std::map<int, std::string>* icons = nullptr) {
    static const std::string head("\1name\0ACHIEVEMENT_", 18), lang("\0name\0\1english\0", 15);
    for (size_t at = bin.find(head); at != std::string::npos; at = bin.find(head, at + 1)) {
        const size_t id = at + 6, end = bin.find('\0', id);
        if (end == std::string::npos) return;
        const int n = trophy_number(bin.substr(id, std::min<size_t>(end - id, 32)));
        const size_t next = bin.find(head, end), word = bin.find(lang, end);
        static const std::string pic("\1icon\0", 6);
        if (const size_t i = bin.find(pic, end); icons && n && i != std::string::npos && (next == std::string::npos || i < next) && bin.size() >= i + pic.size() + 44) {
            const std::string f = bin.substr(i + pic.size(), 44);
            if (f.compare(40, 4, ".jpg") == 0 && f.find_first_not_of("0123456789abcdef") == 40) (*icons)[n] = f;
        }
        if (!n || word == std::string::npos || (next != std::string::npos && word > next)) continue;
        const size_t from = word + lang.size(), to = bin.find('\0', from);
        if (to != std::string::npos && to > from && to - from < 120) names.emplace(n, bin.substr(from, to - from));
    }
}
constexpr uint16_t kMsgTrophies = 65015;  // exe to exe: "ach|1|<id of the player>|<how many>|<of how many>|<which, hexadecimal>"
inline std::string trophies_text(uint64_t id, const Trophies& t) {
    char hex[24];
    std::snprintf(hex, sizeof hex, "%llx", static_cast<unsigned long long>(t.mask));
    return "ach|1|" + std::to_string(id) + "|" + std::to_string(t.got) + "|" + std::to_string(t.total) + "|" + hex;
}
inline bool parse_trophies(const std::string& s, uint64_t& id, Trophies& out) {
    if (s.size() > 80 || s.compare(0, 6, "ach|1|") != 0) return false;
    const size_t a = s.find('|', 6), b = a == std::string::npos ? a : s.find('|', a + 1), c = b == std::string::npos ? b : s.find('|', b + 1);
    uint64_t got = 0, total = 0;
    if (c == std::string::npos || !lobby_parse_u64(s.substr(6, a - 6), id) || id == 0 || !lobby_parse_u64(s.substr(a + 1, b - a - 1), got) || !lobby_parse_u64(s.substr(b + 1, c - b - 1), total) || total > 1000 || got > total) return false;
    const std::string hex = s.substr(c + 1);
    if (hex.empty() || hex.size() > 16 || hex.find_first_not_of("0123456789abcdef") != std::string::npos) return false;
    Trophies t;
    t.got = static_cast<int>(got), t.total = static_cast<int>(total), t.mask = std::stoull(hex, nullptr, 16);
    out = t;
    return true;
}

}  // namespace re7mp
