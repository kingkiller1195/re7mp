#pragma once
// (13.49, 23 Dec, the owner: "careful with the info from bug reports because they will be posted on the discord") BUG REPORTS WITHOUT PERSONAL DATA. Every file of a report (Resident Evil 7 and 8, this
// player's and the ones that come from the other player) goes through here before it is written or sent. What real reports held: both players' names (also in the zip's own name), names of people from
// older co-op saves, SteamID64s, Steam account numbers (userdata\<number>, which is a SteamID in another form), the Windows user name in paths, addresses.
// What stays readable: two different accounts stay two different accounts ("(Steam ID 1)", "(Steam ID 2)"), "this player" and "the other player" stay apart, and a .json stays a .json (a number outside
// quotes becomes a small number). Nothing here needs a window, so the tests run it.
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace re7mp {

class ReportCleaner {
public:
    void me(const std::string& name) { add_name(name, "(this player)"); }
    void other(const std::string& name) { add_name(name, "(the other player)"); }
    void someone(const std::string& name) { add_name(name, std::string()); }  // "(name 1)", "(name 2)", ...
    void account(uint32_t steam_account) { if (steam_account >= 10000) id_no(steam_account); }
    void secret(const std::string& text) { if (text.size() >= 4 && !local_address(text)) secrets_.push_back(text); }  // an address typed into the launcher

    // Names that only the text itself gives away. Called for every file before the first one is cleaned: a name found in one is taken out of all.
    void learn(const std::string& t) {
        between(t, "\"partner\":", "\"", "\"");  // debug.json: the co-op saves, also with people from long ago
        for (size_t at = 0; (at = t.find("\"partner\":", at)) != std::string::npos; ++at) {  // the same save's "from": a name there; elsewhere "from" is a step of a script and stays
            const size_t a = t.rfind('{', at), b = t.find('}', at);
            if (a != std::string::npos && b != std::string::npos && b - a < 4000) between(t.substr(a, b - a), "\"from\":", "\"", "\"");
        }
        between(t, "is called ", "\"", "\"");
        between(t, "Steam: friend ", "", " (");
        between(t, "Steam: invite sent to ", "", ". It is");
        between(t, "Steam: the invite to ", "", " was not sent");
        between(t, "Steam: signed in as ", "", " (Steam ID");
        between(t, "Steam: started as ", "", " (app id");
        between(t, "steam self=", " (", ") peers=");  // village-coop: "steam self=<id> (<name>) peers=..."
        for (size_t at = 0; (at = t.find(") asked you to join", at)) != std::string::npos; ++at) {  // "Steam: <name> (<id>) asked you to join them"
            const size_t line = t.rfind('\n', at) == std::string::npos ? 0 : t.rfind('\n', at) + 1;
            const size_t a = t.find("Steam: ", line), b = t.rfind(" (", at);
            if (a != std::string::npos && b != std::string::npos && a + 7 < b && b < at) someone(t.substr(a + 7, b - a - 7));
        }
    }

    std::string clean(const std::string& text, bool json) {
        std::string t = text;
        for (const auto& s : secrets_) t = swap_all(t, s, "(address)", false);
        t = paths(t);
        t = numbers(t, json);
        std::sort(names_.begin(), names_.end(), [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });  // "Sam Lee" before "Sam"
        for (const auto& n : names_) {
            t = swap_all(t, n.first, n.second, true);
            const std::string e = escaped(n.first);
            if (e != n.first) t = swap_all(t, e, n.second, true);
        }
        return t;
    }

    // All files of one report: (name, content) pairs.
    void clean_files(std::vector<std::pair<std::string, std::string>>& files) {
        for (const auto& f : files) learn(f.second);
        for (auto& f : files) {
            const auto ends = [&](const std::string& e) { return f.first.size() > e.size() && f.first.compare(f.first.size() - e.size(), e.size(), e) == 0; };
            f.second = clean(f.second, ends(".json") || ends(".jsonl"));  // (13.9998: a recording is one JSON value a line)
        }
    }

private:
    static bool digit(char c) { return c >= '0' && c <= '9'; }
    static bool letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
    static bool word(char c) { return digit(c) || letter(c) || (static_cast<unsigned char>(c) & 0x80) != 0; }
    static std::string lower(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }
    static bool local_address(const std::string& s) { const std::string l = lower(s); return l.rfind("127.", 0) == 0 || l.rfind("0.0.0.0", 0) == 0 || l.rfind("localhost", 0) == 0; }
    static std::string escaped(const std::string& s) { std::string o; for (char c : s) { if (c == '"' || c == '\\') o.push_back('\\'); o.push_back(c); } return o; }

    void add_name(std::string n, const std::string& as) {
        while (!n.empty() && (n.back() == ' ' || n.back() == '\r')) n.pop_back();
        while (!n.empty() && n.front() == ' ') n.erase(n.begin());
        if (n.size() < 3 || n.size() > 128) return;  // one or two letters say little about anybody and would blank half the log
        // words the files are full of: the game's own people, the mod's words, JSON's. Somebody called "Jack" is not given away by them, and the log would be of no use.
        static const char* const kPlain[] = {"ethan", "mia", "jack", "zoe", "marguerite", "lucas", "eveline", "chris", "alan", "joe", "pete", "clancy", "andre", "rose", "host", "joiner", "player", "you",
                                             "this", "the", "other", "name", "steam", "address", "true", "false", "null", "nil", "info", "error", "user", "users", "admin", "administrator", "owner", "guest",
                                             "steamuser", "deck", "ethan's friend", "the other player", "your friend", "a friend", "re7mp", "game", "public"};
        const std::string l = lower(n);
        for (const char* p : kPlain) if (l == p) return;
        for (const auto& have : names_) if (have.first == n) return;
        names_.push_back({n, as.empty() ? "(name " + std::to_string(++others_) + ")" : as});
    }

    // For every `start` in the text: what stands between the next `open` and `close`, on the same line, is somebody's name.
    void between(const std::string& t, const char* start, const char* open, const char* close) {
        const std::string s = start, o = open, c = close;
        for (size_t at = 0; (at = t.find(s, at)) != std::string::npos;) {
            at += s.size();
            const size_t line = std::min(t.find('\n', at), t.size());
            size_t a = o.empty() ? at : t.find(o, at);
            if (a == std::string::npos || a >= line || a - at > 24) continue;
            a += o.size();
            size_t b = t.find(c, a);
            while (c == "\"" && b != std::string::npos && b > a && t[b - 1] == '\\') b = t.find(c, b + 1);
            if (b == std::string::npos || b >= line || b - a > 128) continue;
            std::string n;
            for (size_t i = a; i < b; ++i) { if (t[i] == '\\' && i + 1 < b && (t[i + 1] == '"' || t[i + 1] == '\\')) ++i; n.push_back(t[i]); }
            someone(n);
        }
    }

    static std::string swap_all(const std::string& t, const std::string& what, const std::string& with, bool whole) {
        std::string out;
        size_t from = 0;
        for (size_t at = 0; (at = t.find(what, at)) != std::string::npos;) {
            const size_t end = at + what.size();
            // whole words only ("Max" is not "Maximum"); in a .json a line break is written \n, whose n is no letter of the word after it
            const bool before = at > 0 && word(t[at - 1]) && word(what.front()) && !(at > 1 && t[at - 2] == '\\' && (t[at - 1] == 'n' || t[at - 1] == 't' || t[at - 1] == 'r'));
            const bool after = end < t.size() && word(t[end]) && word(what.back());
            if (whole && (before || after)) { ++at; continue; }
            out.append(t, from, at - from);
            out += with;
            from = at = end;
        }
        if (from == 0) return t;
        return out.append(t, from, std::string::npos);
    }

    // \Users\<name>\ and /home/<name>/, with one slash or two (a .json writes every \ twice)
    static std::string paths(const std::string& t) {
        std::string out;
        out.reserve(t.size());
        for (size_t i = 0; i < t.size();) {
            size_t k = 0;
            if (t[i] == '\\' || t[i] == '/') {
                size_t j = i;
                while (j < t.size() && (t[j] == '\\' || t[j] == '/')) ++j;
                for (const char* w : {"users", "home"}) {
                    const std::string ws = w;
                    size_t e = j + ws.size();
                    if (e >= t.size() || lower(t.substr(j, ws.size())) != ws || (t[e] != '\\' && t[e] != '/')) continue;
                    while (e < t.size() && (t[e] == '\\' || t[e] == '/')) ++e;
                    k = e;
                }
            }
            if (k == 0) { out.push_back(t[i++]); continue; }
            out.append(t, i, k - i);
            i = k;
            size_t e = i;
            while (e < t.size() && t[e] != '\\' && t[e] != '/' && t[e] != '\r' && t[e] != '\n' && t[e] != '"') ++e;
            if (e > i) out += "(name)";
            i = e;
        }
        return out;
    }

    int id_no(uint32_t account) {
        for (size_t i = 0; i < ids_.size(); ++i) if (ids_[i] == account) return static_cast<int>(i) + 1;
        ids_.push_back(account);
        return static_cast<int>(ids_.size());
    }

    // SteamID64s, Steam account numbers, Steam lobby numbers, IPv4 addresses, e-mail addresses
    std::string numbers(const std::string& t, bool json) {
        constexpr uint64_t kBase = 76561197960265728ull;
        std::string out;
        out.reserve(t.size());
        bool quoted = false;
        for (size_t i = 0; i < t.size();) {
            const char c = t[i];
            if (json && c == '\\' && quoted && i + 1 < t.size() && !digit(t[i + 1])) { out.append(t, i, 2); i += 2; continue; }
            if (json && c == '"') quoted = !quoted;
            if (c == '@' && i > 0 && i + 1 < t.size()) {
                size_t a = out.size(), e = i + 1, dot = 0;
                const auto part = [](char x) { return digit(x) || letter(x) || x == '.' || x == '_' || x == '-' || x == '+' || x == '%'; };
                while (a > 0 && part(out[a - 1])) --a;
                while (e < t.size() && part(t[e]) && t[e] != '_' && t[e] != '+' && t[e] != '%') { if (t[e] == '.' && e + 2 < t.size() && letter(t[e + 1]) && letter(t[e + 2])) dot = e; ++e; }
                if (a < out.size() && dot > i + 1) { out.resize(a); out += "(e-mail)"; i = e; continue; }  // (the mod's own "sm2163_CoinBox@52.2" has figures there)
            }
            if (!digit(c) || (i > 0 && digit(t[i - 1]))) { out.push_back(c); ++i; continue; }
            size_t e = i;
            while (e < t.size() && digit(t[e])) ++e;
            const size_t len = e - i;
            const auto put = [&](const std::string& in_text, int bare) { out += json && !quoted ? std::to_string(bare) : in_text; };
            if (len == 17 && t.compare(i, 7, "7656119") == 0) {
                const int n = id_no(static_cast<uint32_t>(std::stoull(t.substr(i, len)) - kBase));
                put("(Steam ID " + std::to_string(n) + ")", n);
                i = e;
                continue;
            }
            if (len == 18 && t.compare(i, 4, "1097") == 0) { put("(lobby)", 0); i = e; continue; }
            if (len >= 5 && len <= 10) {
                const uint64_t v = std::stoull(t.substr(i, len));
                if (v <= 0xFFFFFFFFull && v >= 10000 && (known(static_cast<uint32_t>(v)) || account_word(t, i))) {
                    const int n = id_no(static_cast<uint32_t>(v));
                    put("(Steam ID " + std::to_string(n) + ")", n);
                    i = e;
                    continue;
                }
            }
            const size_t ip = address_end(t, i);
            if (ip != 0) { out += "(address)"; i = ip; continue; }
            out.append(t, i, len);
            i = e;
        }
        return out;
    }

    bool known(uint32_t v) const { return std::find(ids_.begin(), ids_.end(), v) != ids_.end(); }

    // "account 123", "userdata\\123", "\"partner_account\": 123", "[U:1:123]": the letters just before the number say what it is
    static bool account_word(const std::string& t, size_t at) {
        std::string w;
        size_t i = at;
        while (i > 0 && at - i < 8 && !letter(t[i - 1]) && t[i - 1] != '\n' && !digit(t[i - 1])) --i;
        while (i > 0 && w.size() < 10 && (letter(t[i - 1]) || t[i - 1] == '_' || t[i - 1] == ' ')) { if (letter(t[i - 1])) w.insert(w.begin(), t[i - 1]); --i; }
        w = lower(w);
        const auto ends = [&](const char* s) { const std::string x = s; return w.size() >= x.size() && w.compare(w.size() - x.size(), x.size(), x) == 0; };
        if (ends("account") || ends("accountid") || ends("userdata") || ends("steamid")) return true;
        return at >= 4 && (t.compare(at - 4, 4, "U:1:") == 0 || (at >= 4 && t[at - 1] == ':' && t[at - 3] == ':' && at >= 10 && t.compare(at - 10, 6, "STEAM_") == 0));
    }

    // The end of an IPv4 address (with its port) that begins here, 0 if none does. A version ("v1.5.9.1") is none; this PC's own (127.) says nothing.
    static size_t address_end(const std::string& t, size_t i) {
        if (i > 0 && (word(t[i - 1]) || t[i - 1] == '.')) return 0;
        size_t p = i;
        int part[4] = {};
        for (int k = 0; k < 4; ++k) {
            const size_t s = p;
            while (p < t.size() && digit(t[p]) && p - s < 4) { part[k] = part[k] * 10 + (t[p] - '0'); ++p; }
            if (p == s || part[k] > 255 || p - s > 3) return 0;
            if (k < 3) { if (p >= t.size() || t[p] != '.') return 0; ++p; }
        }
        if (p < t.size() && (word(t[p]) || (t[p] == '.' && p + 1 < t.size() && digit(t[p + 1])))) return 0;
        if (part[0] == 127 || part[0] == 255 || (part[0] == 0 && part[1] == 0)) return 0;
        if (p + 1 < t.size() && t[p] == ':' && digit(t[p + 1])) { ++p; while (p < t.size() && digit(t[p])) ++p; }
        return p;
    }

    std::vector<std::pair<std::string, std::string>> names_;
    std::vector<std::string> secrets_;
    std::vector<uint32_t> ids_;
    int others_ = 0;
};

}  // namespace re7mp
