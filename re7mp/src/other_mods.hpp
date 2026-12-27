// (13.999994, 27 Dec) OTHER MODS IN THE RE7 FOLDER. The testers of the 21:26 report turned out to have croissant's RE7 co-op mod AND this one installed: both move the enemies, play the
// story's scenes and make a body for the other player, and nothing said so (the owner: "build a check and also make a check for any other mods that may break it").
// Two kinds:
//   breaks : another co-op mod, or a second copy of our own script (REFramework runs every .lua that is directly in autorun). Start asks first; the game shows a red line.
//   maybe  : something this program does not know: a script, a plugin, or replaced level / enemy / animation files. Only told, never in the way.
// Known and fine: our files, BioRand 7, REFramework's own files, VR Reloaded. Nothing is ever removed or changed. NOT seen from here: mods inside a .pak (a game update looks the same).
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace re7mp {

struct OtherMods {
    std::vector<std::string> breaks, maybe;  // paths under the RE7 folder, with '/'
    bool none() const { return breaks.empty() && maybe.empty(); }
};

namespace other_mods_detail {
inline std::string low(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
inline bool starts(const std::string& s, const std::string& a) { return s.compare(0, a.size(), a) == 0; }
inline bool ends(const std::string& s, const std::string& a) { return s.size() >= a.size() && s.compare(s.size() - a.size(), a.size(), a) == 0; }
// croissant's: coop_dummy.lua, coop_story.lua, coop_world.lua, coop_enemies.lua ... and coop8_*.lua (his RE8 mod, put in the wrong folder)
inline bool coop_script(const std::string& name) {
    if (!starts(name, "coop")) return false;
    size_t i = 4;
    while (i < name.size() && std::isdigit(static_cast<unsigned char>(name[i]))) ++i;
    return i < name.size() && name[i] == '_';
}
inline bool our_script_inside(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    const std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return s.find("re7mp_body") != std::string::npos;
}
inline std::string json_text(const std::string& s) {  // file names: quotes and backslashes cannot be in one on Windows, but a list that breaks the file helps nobody
    std::string o;
    for (const char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += static_cast<unsigned char>(c) < 0x20 ? '?' : c;
    }
    return o;
}
// (13.102, 27 Dec, seen in a real folder) REFramework's own scripts for other games: they come with it and stop in their first lines when the game is not theirs.
inline bool reframework_script(const std::string& name) {
    for (const char* n : {"re2_sharpness_removal.lua", "re2_smooth_movement.lua", "re2_vr_crosshair.lua", "re2_vr_grenade.lua", "re2_vr_melee.lua", "re4_vr_crosshair.lua", "re8_vr.lua"})
        if (name == n) return true;
    return false;
}
// The files directly in a folder. A folder that is not there is an empty one.
inline std::vector<std::filesystem::path> files_in(const std::filesystem::path& dir) {
    std::vector<std::filesystem::path> out;
    std::error_code ec, e2;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(e2)) out.push_back(it->path());
    std::sort(out.begin(), out.end());
    return out;
}
}  // namespace other_mods_detail

inline OtherMods find_other_mods(const std::filesystem::path& game) {
    namespace fs = std::filesystem;
    using namespace other_mods_detail;
    OtherMods r;
    const fs::path rf = game / "reframework", autorun = rf / "autorun", plugins = rf / "plugins";
    std::error_code ec;
    const bool vr_reloaded = fs::exists(autorun / "re7_vr_holster.lua", ec) && fs::exists(autorun / "re7_vr_reload.lua", ec);  // (as vr_reloaded_installed)

    for (const auto& p : files_in(autorun)) {
        const std::string name = low(p.filename().u8string()), rel = "reframework/autorun/" + p.filename().u8string();
        if (!ends(name, ".lua")) continue;  // "x.lua.off" is not run
        if (name == "re7mp.lua" || name == "re7mp_probe.lua" || name == "re7mp_vr.lua" || name == "biorand7.lua" || reframework_script(name)) continue;
        if (vr_reloaded && starts(name, "re7_")) continue;
        (coop_script(name) || our_script_inside(p) ? r.breaks : r.maybe).push_back(rel);
    }
    for (const char* sub : {"", "source", "managed"}) {
        const std::string s = sub;
        for (const auto& p : files_in(s.empty() ? plugins : plugins / s)) {
            const std::string name = low(p.filename().u8string()), rel = "reframework/plugins/" + (s.empty() ? s : s + "/") + p.filename().u8string();
            if (!ends(name, s == "source" ? ".cs" : ".dll")) continue;
            if (starts(name, "coopnet")) r.breaks.push_back(rel);
            else if (s != "managed" && !vr_reloaded && !starts(name, "reframework") && name != "ijwhost.dll") r.maybe.push_back(rel);  // (managed: libraries the plugins bring along)
        }
    }
    // loose files that replace levels, enemies, their logic or animations. Pictures, models and sounds do not matter to co-op; natives/stm/coop is ours.
    const fs::path natives = game / "natives";
    size_t seen = 0, found = 0;
    std::string first;
    for (fs::recursive_directory_iterator it(natives, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end && seen < 50000; it.increment(ec)) {
        std::error_code e2;
        if (it->is_directory(e2)) {
            const fs::path dir = it->path();
            if (low(dir.filename().u8string()) == "coop" && low(dir.parent_path().filename().u8string()) == "stm") it.disable_recursion_pending();
            continue;
        }
        ++seen;
        const std::string name = low(it->path().filename().u8string());
        for (const char* k : {".scn.", ".pfb.", ".user.", ".fsm.", ".fsmv2.", ".motfsm.", ".motfsm2.", ".bhvt.", ".motlist.", ".rcol."}) {
            if (name.find(k) == std::string::npos) continue;
            const std::string rel = "natives/" + it->path().lexically_relative(natives).generic_u8string();
            if (found++ == 0 || rel < first) first = rel;
            break;
        }
    }
    if (found) r.maybe.push_back(first);  // one line for all of them: a mod can bring hundreds
    return r;
}

inline std::string other_mods_list(const std::vector<std::string>& v, const std::string& sep, size_t most = 8) {
    std::string s;
    for (size_t i = 0; i < v.size() && i < most; ++i) s += (i ? sep : "") + v[i];
    if (v.size() > most) s += sep + "and " + std::to_string(v.size() - most) + " more";
    return s;
}

// For the script (reframework/data/re7mp_mods.json): it shows the warning as RE7 starts. Written with nothing in it too, so an old list does not stay.
inline bool write_other_mods(const std::filesystem::path& data_dir, const OtherMods& m, int64_t unix_seconds) {
    const auto arr = [](const std::vector<std::string>& v) {
        std::string s = "[";
        for (size_t i = 0; i < v.size() && i < 40; ++i) s += (i ? ",\"" : "\"") + other_mods_detail::json_text(v[i]) + "\"";
        return s + "]";
    };
    std::error_code ec;
    std::filesystem::create_directories(data_dir, ec);
    const auto tmp = data_dir / "re7mp_mods.tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f << "{\"breaks\":" << arr(m.breaks) << ",\"maybe\":" << arr(m.maybe) << ",\"time\":" << unix_seconds << "}\n";
        f.close();
        if (!f) return false;
    }
    std::filesystem::rename(tmp, data_dir / "re7mp_mods.json", ec);
    return !ec;
}

}  // namespace re7mp
