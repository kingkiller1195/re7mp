// (12.35) THE NAME IN THE "Your name" BOX. The owner (2 Dec): "make the name auto fill in the re7 block as your steam name".
//
// The box starts out holding the player's Steam name (what their friends see, from Steam's config\loginusers.vdf). It stays that way, following a later
// change of the Steam name, until the player types a name of their own; after that their name is theirs and nothing here overwrites it. re7mp.ini keeps
//     name=<what the box held>   name_auto=1|0 (absent in an ini from before 12.35)   name_steam=<the Steam name last put in the box>
// Pure text work (nothing here reads a file or talks to Steam): the window passes the three texts in.
#pragma once
#include <cstddef>
#include <string>

namespace re7mp {

constexpr size_t kPlayerNameMaxBytes = 24;  // the invite line carries at most 24 bytes of a name (invite.hpp)

// Trimmed, without control characters, and cut to kPlayerNameMaxBytes on a character boundary (a UTF-8 character is never split).
inline std::string clean_player_name(const std::string& raw) {
    std::string t;
    for (unsigned char c : raw)
        if (c >= 0x20 && c != 0x7F) t += static_cast<char>(c);
    size_t b = 0, e = t.size();
    while (b < e && t[b] == ' ') ++b;
    while (e > b && t[e - 1] == ' ') --e;
    t = t.substr(b, e - b);
    if (t.size() > kPlayerNameMaxBytes) {
        size_t cut = kPlayerNameMaxBytes;
        while (cut > 0 && (static_cast<unsigned char>(t[cut]) & 0xC0) == 0x80) --cut;  // do not stop in the middle of a multi-byte character
        t.resize(cut);
        while (!t.empty() && t.back() == ' ') t.pop_back();
    }
    return t;
}

// Is the name in the box still "the automatic one"? yes when it is empty, the old default "Player", the Steam name now, or the Steam name last put there
// (so a changed Steam name is followed). A name the player typed is none of those.
inline bool name_still_auto(const std::string& box, const std::string& steam_now, const std::string& steam_last) {
    const std::string b = clean_player_name(box);
    if (b.empty() || b == "Player") return true;
    if (!steam_now.empty() && b == clean_player_name(steam_now)) return true;
    if (!steam_last.empty() && b == clean_player_name(steam_last)) return true;
    return false;
}

// The ini's name_auto: "1" / "0" are the player's own word; an ini from before 12.35 has none, and then the saved name decides (a name the player typed
// before is kept, the default "Player" or the Steam name is automatic).
inline bool name_auto_from_ini(const std::string& flag, const std::string& saved, const std::string& steam_now, const std::string& steam_last) {
    if (flag == "1") return true;
    if (flag == "0") return false;
    return name_still_auto(saved, steam_now, steam_last);
}

// What the box shows at start-up.
inline std::string name_for_box(bool auto_on, const std::string& saved, const std::string& steam_now) {
    const std::string steam = clean_player_name(steam_now);
    const std::string mine = clean_player_name(saved);
    if (auto_on && !steam.empty()) return steam;
    if (!mine.empty()) return mine;
    return steam.empty() ? std::string("Player") : steam;
}

}  // namespace re7mp
