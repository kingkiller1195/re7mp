#pragma once
// "When a player dies" (12.31): the choices in re7mp.exe's Death box. They are written to re7mp_death.json in the game's reframework/data folder:
//   {"death_mode":3,"hold":2,"auto_revives":false,"seq":1731310000123}
//   death_mode    (1 was Independent: taken out in 13.17, read as 4) 2 Shared fate (both die), 3 Dead player spectates until the other saves at a tape recorder
//                 (EXPERIMENTAL), 4 Downed and revive (the default). The same numbers as the script's own drop-down.
//   hold          how a dead player (mode 3) is kept alive while they watch: 1 = at 1 health, 2 = at full health but unharmable.
//   auto_revives  true: an autosave (not only a tape-recorder save) brings the dead player back.
// The Lua script reads the file every couple of seconds and applies it when "seq" is a number it has not seen yet. Like the health-bars box, the file
// is the player's own standing choice: it is NOT deleted when the exe starts, Start writes it again from the box, and nothing is written when it
// already says the same (so the script is not told again for nothing). Written the same way as health_bars.hpp (a copy of it with other fields).
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "json_mini.hpp"

namespace re7mp {

struct DeathOptions {
    int death_mode = 4;         // 2..4 (see above)
    int hold = 2;               // (12.53) always 2: a dead player is held at full health, unharmable (the owner, 4 Dec: "get rid of the 1hp option"); 1 is no longer offered
    bool auto_revives = false;
    bool operator==(const DeathOptions& o) const { return death_mode == o.death_mode && hold == o.hold && auto_revives == o.auto_revives; }
    bool operator!=(const DeathOptions& o) const { return !(*this == o); }
};

// Anything out of range goes back to the default of that field (a hand-edited re7mp.ini must not be able to send the script nonsense).
inline DeathOptions death_options_clean(DeathOptions o) {
    // (13.17, the owner: "get rid of the option for independent deaths since the mod has come far enough that we dont need it anymore") a saved 1 becomes the default; the numbers of the
    // others stay, the script reads them
    if (o.death_mode < 2 || o.death_mode > 4) o.death_mode = 4;
    o.hold = 2;  // (12.53) the "at 1 health" choice is gone: an old re7mp.ini with death_hold=1 is read as 2 (the script ignores the field too)
    return o;
}

inline std::filesystem::path death_options_file(const std::filesystem::path& data_dir) { return data_dir / "re7mp_death.json"; }

// A number that changes every time it is asked for (milliseconds since 1970).
inline uint64_t death_options_seq_now() {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
}

// Writes the choices (through a temporary file, so the script never reads half of it). False: the folder can't be written.
inline bool write_death_options(const std::filesystem::path& data_dir, const DeathOptions& raw, uint64_t seq) {
    const DeathOptions o = death_options_clean(raw);
    std::error_code ec;
    std::filesystem::create_directories(data_dir, ec);
    const auto tmp = data_dir / "re7mp_death.tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        char buf[160];
        std::snprintf(buf, sizeof(buf), "{\"death_mode\":%d,\"hold\":%d,\"auto_revives\":%s,\"seq\":%llu}\n", o.death_mode, o.hold,
                      o.auto_revives ? "true" : "false", static_cast<unsigned long long>(seq));
        f << buf;
        if (!f) return false;
    }
    std::filesystem::rename(tmp, death_options_file(data_dir), ec);  // fails if the script has the file open; the caller may try again
    return !ec;
}

// Reads the file. False: not there, damaged, or "death_mode" is not a number. A missing "hold" / "auto_revives" keeps the default.
inline bool read_death_options(const std::filesystem::path& data_dir, DeathOptions& o, uint64_t& seq) {
    std::ifstream f(death_options_file(data_dir), std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    mini::Value v;
    if (!mini::parse(ss.str(), v) || v.type != mini::Value::Type::Obj) return false;
    const auto* m = v.get("death_mode");
    if (!m || m->type != mini::Value::Type::Num) return false;
    DeathOptions r;
    r.death_mode = static_cast<int>(m->num);
    if (const auto* h = v.get("hold"); h && h->type == mini::Value::Type::Num) r.hold = static_cast<int>(h->num);
    if (const auto* a = v.get("auto_revives"); a && a->type == mini::Value::Type::Bool) r.auto_revives = a->b;
    o = death_options_clean(r);
    const auto* s = v.get("seq");
    seq = (s && s->type == mini::Value::Type::Num && s->num >= 0) ? static_cast<uint64_t>(s->num) : 0;
    return true;
}

// Makes the file say this: nothing is written when it already does. The number written is never one the file already had (a clock that went
// back, or two writes in the same millisecond, would otherwise leave the script with nothing new to apply). True: the file now says it.
inline bool sync_death_options(const std::filesystem::path& data_dir, const DeathOptions& raw, bool* wrote = nullptr) {
    if (wrote) *wrote = false;
    const DeathOptions want = death_options_clean(raw);
    DeathOptions have;
    uint64_t old_seq = 0;
    const bool had = read_death_options(data_dir, have, old_seq);
    if (had && have == want) return true;
    uint64_t seq = death_options_seq_now();
    if (had && seq <= old_seq) seq = old_seq + 1;
    if (!write_death_options(data_dir, want, seq)) return false;
    if (wrote) *wrote = true;
    return true;
}

// ---- the words in re7mp.exe's "When a player dies" box (plain English for players; the numbers are the file's) --------------------------------------
// The labels are the same as the script's own drop-down (DEATH_MODES in lua/re7mp.lua), so a player sees one wording in both places.
constexpr int kDeathModeFirst = 2, kDeathModeLast = 4;  // what the drop-down offers, in this order
inline const char* death_mode_label(int mode) {
    switch (mode) {
        case 2: return "Shared fate: both players die";
        case 3: return "Dead player spectates until the other saves at a tape recorder (EXPERIMENTAL)";
        default: return "Downed and revive (needs the other player)";
    }
}

// One short line under the drop-down (it has to fit on one row of the window), for the mode that is picked.
inline const char* death_mode_note(int mode) {
    switch (mode) {
        case 2: return "When one player dies, the other player dies too.";
        case 3: return "Experimental: a dead player flies a free camera until the other saves at a tape recorder.";
        default: return "Downed: the other player revives you (Herb, Chem Fluid, hold F8), or you bleed out and spectate.";
    }
}

// (13.17) A dead player spectates in mode 3, and in mode 4 after bleeding out (13.16): those are the modes an autosave can bring somebody back in.
inline bool death_auto_matters(int mode) { return mode == 3 || mode == 4; }
inline const char* death_auto_label() { return "An autosave brings a dead player back too"; }

}  // namespace re7mp
