#pragma once
// "Play as" (9.31): the character a player picks in re7mp.exe. It is written to re7mp_char.json in the game's reframework/data folder:
//   {"character":"clancy","seq":1731310000123}
// The Lua script reads it every couple of seconds and applies it when "seq" is a number it has not seen yet, then tells the other player
// (event "char") so their game shows this player's body as that character. "auto" means "whoever the game has me as".
// The file is NOT deleted when the exe starts (clear_stale leaves it): it is the player's own standing choice.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "json_mini.hpp"

namespace re7mp {

struct CharacterChoice {
    const char* key;    // what is written to the file (and what the script knows)
    const char* label;  // what the window shows
    const char* locked = nullptr;  // (13.116) to be earned: what for
};

inline const std::vector<CharacterChoice>& character_choices() {
    static const std::vector<CharacterChoice> v = {
        {"auto", "Automatic (whoever the game puts me as)"},
        {"ethan", "Ethan Winters"},
        {"mia", "Mia Winters"},
        {"clancy", "Clancy Jarvis"},
        {"pete", "Pete Walken"},        // 9.37: enemy models the script can wear as a body (em9200, em6200)
        {"andre", "Andre Stickland"},
        {"chris", "Chris Redfield (Not a Hero)"},  // 10.5: the full models in the pack (the script wears them as a body; the pack must be installed)
        {"zoe", "Zoe Baker (Daughters)"},
        {"joe", "Joe Baker (End of Zoe)"},
        {"jack", "Jack Baker"},  // 13.997: from the game's own files; these four also change your own hands and body
        {"marguerite", "Marguerite Baker"},
        {"zoe_infected", "Zoe (infected)"},
        {"eveline", "Grandma Eveline"},
        {"lucas", "Lucas Baker"},  // 13.999992: nine more from the game's own files
        {"alan", "Alan Droney"},
        {"deputy", "Deputy Anderson"},
        {"jack_saw", "Jack Baker (chainsaw fight)"},
        {"beret", "Headless Deputy"},  // (13.146) was "Man with a red beret". The owner: "this is deputy without head": the "beret" is the cut of the shovel. The key stays: it is saved and sent
        {"worker", "Worker with a gas mask"},
        {"crew", "Ship's crew (orange)"},
        {"crew_dirty", "Ship's crew (filthy)"},
        {"soldier", "Umbrella soldier (Not a Hero)"},
        {"molded", "Molded", "beat the game on the Two players balancing"},  // 13.116: docs/UNLOCKS.md
        {"molded_blade", "Molded (blade arm)", "beat the game on the Nightmare balancing"},
        {"molded_fat", "Fat Molded", "beat Madhouse on the Nightmare balancing"},
        // (13.187, 1 Jan, the owner, of a sheet of fifteen: "all added") five for everybody, ten to be earned; what opens them: kCharacterUnlocks (rank_card.hpp)
        {"zoe_story", "Zoe Baker (the house)"},
        {"mia_daughters", "Mia Winters (Daughters)"},
        {"mia_jacket", "Mia Winters (denim jacket)"},
        {"soldier_dirty", "Umbrella soldier (bloody)"},
        {"soldier_wet", "Umbrella soldier (End of Zoe)"},
        {"jack_before", "Jack Baker (before)", "finish Daughters with a friend, any ending"},
        {"marguerite_before", "Marguerite Baker (before)", "finish Daughters with a friend, any ending"},
        {"lucas_before", "Lucas Baker (before)", "finish Daughters with a friend, any ending"},
        {"hoffman", "Hoffman (21)", "win a round of 21 against a friend"},
        {"lucas_nah", "Lucas Baker (Not a Hero)", "finish Not a Hero with a friend"},
        {"swamp_man", "Swamp Man (End of Zoe)", "finish End of Zoe with a friend on the Hard balancing"},
        {"molded_white", "White Molded (Not a Hero)", "finish Not a Hero with a friend on the Hard balancing"},
        {"molded_white_fat", "Fat white Molded (Not a Hero)", "finish Not a Hero with a friend on Professional"},
        {"molded_swamp", "Swamp Molded (End of Zoe)", "finish End of Zoe with a friend"},
        {"lucas_mutated", "Lucas Baker (mutated)", "finish Not a Hero with a friend on Professional and the Nightmare balancing"},
    };
    return v;
}

// Index in character_choices(), or -1 for a key that is none of them.
inline int character_index(const std::string& key) {
    const auto& v = character_choices();
    for (size_t i = 0; i < v.size(); ++i) {
        if (key == v[i].key) return static_cast<int>(i);
    }
    return -1;
}

inline bool character_valid(const std::string& key) { return character_index(key) >= 0; }
inline bool character_locked(const std::string& key) { const int i = character_index(key); return i >= 0 && character_choices()[static_cast<size_t>(i)].locked != nullptr; }

// A number that changes every time it is asked for (milliseconds since 1970): the script applies a choice when this changes.
inline uint64_t character_seq_now() {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
}

inline std::filesystem::path character_file(const std::filesystem::path& data_dir) { return data_dir / "re7mp_char.json"; }

// Writes the choice (through a temporary file, so the script never reads half of it). False: bad key, or the folder can't be written.
// mine: (13.187) the locked ones that are open on this PC, "molded hoffman": the script lets its own panel choose those too.
inline bool in_words(const std::string& words, const std::string& w) { return !w.empty() && (" " + words + " ").find(" " + w + " ") != std::string::npos; }
inline bool write_character_choice(const std::filesystem::path& data_dir, const std::string& key, uint64_t seq, bool creator = false, const std::string& mine = "") {  // creator: (13.148) may take a locked one
    if (!character_valid(key) || (character_locked(key) && !creator && !in_words(mine, key))) return false;
    std::error_code ec;
    std::filesystem::create_directories(data_dir, ec);
    const auto tmp = data_dir / "re7mp_char.tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << "{\"character\":\"" << key << "\",\"seq\":" << seq << (creator && character_locked(key) ? ",\"open\":true" : "") << (mine.empty() ? "" : ",\"mine\":\"" + mine + "\"") << "}\n";
        if (!f) return false;
    }
    std::filesystem::rename(tmp, character_file(data_dir), ec);  // fails if the script has the file open; the caller may try again
    return !ec;
}

// Reads the file. False: not there, damaged, or the key is not one of the known characters.
inline bool read_character_choice(const std::filesystem::path& data_dir, std::string& key, uint64_t& seq, std::string* mine = nullptr) {
    std::ifstream f(character_file(data_dir), std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    mini::Value v;
    if (!mini::parse(ss.str(), v) || v.type != mini::Value::Type::Obj) return false;
    const auto* c = v.get("character");
    if (!c || c->type != mini::Value::Type::Str || !character_valid(c->str)) return false;
    key = c->str;
    if (const auto* m = v.get("mine"); mine) *mine = m ? m->str : std::string();
    const auto* s = v.get("seq");
    seq = (s && s->type == mini::Value::Type::Num && s->num >= 0) ? static_cast<uint64_t>(s->num) : 0;
    return true;
}

// Makes the file say this key: nothing is written when it already does (so the script is not told again for nothing). True: the file now
// says it (written now, or it said so already).
inline bool sync_character_choice(const std::filesystem::path& data_dir, const std::string& key, bool* wrote = nullptr, bool creator = false, const std::string& mine = "") {
    if (wrote) *wrote = false;
    if (!character_valid(key)) return false;
    std::string have, had;
    uint64_t seq = 0;
    if (read_character_choice(data_dir, have, seq, &had) && have == key && had == mine) return true;
    if (!write_character_choice(data_dir, key, character_seq_now(), creator, mine)) return false;
    if (wrote) *wrote = true;
    return true;
}

}  // namespace re7mp
