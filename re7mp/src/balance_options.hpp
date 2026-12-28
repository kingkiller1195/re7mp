#pragma once
// "Co-op balancing" (13.23; 13.55: presets and exact numbers; EXPERIMENTAL): the choices on re7mp.exe's balancing pages, written to re7mp_balance.json in the game's reframework/data folder:
//   {"on":true,"v":2,"preset":"two","name":"Two players (recommended)","hits":75,"takes":125,...,"ammo":125,"team":true,"enemies":1,"bosses":1,"seq":1731310000123}
//   on                 false: the game's own numbers, whatever the others say
//   hits ... ammo      percent of the game's own number ("more" = how many more enemies may attack at once); see kBalanceFields. The script has the same limits (CFG.bal.KEYS)
//   name               what the players are told in the game: the preset's name, or "Custom"
//   enemies, bosses    the nearest of the three steps of 13.23 (0 Normal, 1 Hard, 2 Very hard): what a script from 13.23 to 13.54 reads
// The script (CFG.bal) reads it every 2 s and applies it when "seq" is new. Only the host's file counts. Same way of writing as death_options.hpp. Why these numbers: docs/BALANCING.md.
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "death_options.hpp"  // death_options_seq_now
#include "json_mini.hpp"

namespace re7mp {

constexpr int kBalanceOldCount = 11;  // 13.55 to 13.62: without the numbers of each boss
constexpr int kBalanceBosses = 6;
constexpr int kBalanceBossCount = kBalanceOldCount + 2 * kBalanceBosses;  // 13.63 to 13.997: without the last twelve
constexpr int kBalancePlayersCount = kBalanceBossCount + 12;  // 13.998 to 13.106: without the DLCs
constexpr int kBalanceDlcs = 6;
constexpr int kBalanceCount = kBalancePlayersCount + 2 * kBalanceDlcs;
using BalanceValues = std::array<int, kBalanceCount>;

// One row per number. The first four (enemies) and b_... (bosses) are the two columns of the Advanced page; the others have a row of their own.
struct BalanceField { const char* key; const char* label; const char* unit; int lo, hi, neutral; };
enum BalanceIndex { kBalHits, kBalTakes, kBalStun, kBalSpeed, kBalMore, kBalPause, kBalBossHits, kBalBossTakes, kBalBossStun, kBalBossSpeed, kBalAmmo, kBalEachBoss,
    kBalHeal = kBalEachBoss + 2 * kBalanceBosses, kBalCraft, kBalHandgun, kBalShotgun, kBalMagnum, kBalMachineGun, kBalGrenades, kBalGrab, kBalFriendly, kBalBleed, kBalReviveTime, kBalReviveHealth, kBalEachDlc };  // kBalEachBoss: how tough, how hard he hits; then the next boss (13.63)
constexpr std::array<BalanceField, kBalanceCount> kBalanceFields = {{
    {"hits", "Damage you do to them", "%", 40, 150, 100},
    {"takes", "Damage they do to you", "%", 50, 250, 100},
    {"stun", "How easily they stagger", "%", 40, 150, 100},
    {"speed", "How fast they move and attack", "%", 80, 120, 100},
    {"more", "More enemies attacking at once", "", 0, 4, 0},
    {"pause", "Pause between their attacks", "%", 0, 200, 100},
    {"b_hits", "Damage you do to them", "%", 40, 150, 100},
    {"b_takes", "Damage they do to you", "%", 50, 250, 100},
    {"b_stun", "How easily they stagger", "%", 40, 150, 100},
    {"b_speed", "How fast they move and attack", "%", 80, 120, 100},
    {"ammo", "Ammunition found", "%", 50, 200, 100},  // (13.998: healing and crafting have their own now, further down)
    // (13.63) each boss, on top of the b_ numbers: 160 = he takes 1.6 times the shots; he staggers less by the root of it. CFG.bal.WHO in the script says who is who.
    {"tough_mia", "Mia", "%", 50, 250, 100},
    {"hard_mia", "Mia", "%", 50, 200, 100},
    {"tough_jack", "Jack (house and garage)", "%", 50, 250, 100},
    {"hard_jack", "Jack (house and garage)", "%", 50, 200, 100},
    {"tough_marg", "Marguerite (old house)", "%", 50, 250, 100},
    {"hard_marg", "Marguerite (old house)", "%", 50, 200, 100},
    {"tough_greenhouse", "Marguerite (greenhouse)", "%", 50, 250, 100},
    {"hard_greenhouse", "Marguerite (greenhouse)", "%", 50, 200, 100},
    {"tough_chainsaw", "Jack with the chainsaw", "%", 50, 250, 100},
    {"hard_chainsaw", "Jack with the chainsaw", "%", 50, 200, 100},
    {"tough_mutated", "Jack in the boathouse", "%", 50, 250, 100},
    {"hard_mutated", "Jack in the boathouse", "%", 50, 200, 100},
    // (13.998) the tab "Supplies, players". The order is the saved order: new ones only at the end
    {"heal", "Healing items found", "%", 50, 200, 100},
    {"craft", "Crafting items found", "%", 50, 200, 100},
    {"t_hand", "    of it, for the handgun", "%", 50, 200, 100},
    {"t_shot", "    for the shotgun", "%", 50, 200, 100},
    {"t_magnum", "    for the magnum", "%", 50, 200, 100},
    {"t_mg", "    for the machine gun", "%", 50, 200, 100},
    {"t_gren", "    grenade rounds", "%", 50, 200, 100},
    {"grab", "Pause between Molded grabs", "%", 25, 400, 100},
    {"ff", "Friendly fire (0 = off)", "%", 0, 200, 0},
    {"bleed_s", "Bleed-out time", " s", 10, 120, 40},
    {"rev_s", "Time to revive", " s", 1, 10, 3},
    {"rev_hp", "Health after a revive", "%", 5, 100, 30},
    // (13.107) the tab "DLCs": how tough, how hard. The enemies' on top of the numbers for enemies, the bosses' on top of those for boss fights. CFG.bal.DLC and CFG.bal.WHO in the script say who is who.
    {"tough_nah", "Not a Hero: enemies", "%", 50, 250, 100},
    {"hard_nah", "Not a Hero: enemies", "%", 50, 200, 100},
    {"tough_lucas", "Not a Hero: Lucas", "%", 50, 250, 100},
    {"hard_lucas", "Not a Hero: Lucas", "%", 50, 200, 100},
    {"tough_zoe", "End of Zoe: enemies", "%", 50, 250, 100},
    {"hard_zoe", "End of Zoe: enemies", "%", 50, 200, 100},
    {"tough_swamp", "End of Zoe: the swamp man", "%", 50, 250, 100},
    {"hard_swamp", "End of Zoe: the swamp man", "%", 50, 200, 100},
    {"tough_night", "Nightmare: Molded", "%", 50, 250, 100},
    {"hard_night", "Nightmare: Molded", "%", 50, 200, 100},
    {"tough_njacks", "Nightmare: both Jacks", "%", 50, 250, 100},
    {"hard_njacks", "Nightmare: both Jacks", "%", 50, 200, 100},
}};

struct BalancePreset { const char* key; const char* name; const char* note; BalanceValues v; };
constexpr int kBalanceRecommended = 1;
constexpr std::array<BalancePreset, 4> kBalancePresets = {{
    //                                                                                                                        hits takes stun speed more pause | bosses            | ammo
    {"relaxed", "Relaxed", "Close to the game as it is. Enemies last a little longer, so a fight is not over before both of you have joined in.",
     {90, 100, 90, 103, 0, 100, 85, 100, 95, 100, 130, 100, 100, 100, 100, 120, 100, 100, 100, 130, 110, 100, 100, 130, 130, 100, 100, 100, 100, 100, 100, 0, 40, 3, 30,
      100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}},
    {"two", "Two players (recommended)", "Made for two: enemies take more shots, hit harder, are a little faster, harder to stagger, and one more of them may attack at once. "
     "You find more ammunition, healing and crafting items, because you share them.",
     {75, 125, 75, 108, 1, 50, 80, 115, 90, 105, 160, 125, 125, 100, 100, 150, 100, 100, 100, 160, 120, 100, 100, 160, 160, 100, 100, 100, 100, 100, 100, 0, 40, 3, 30,
      100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}},  // (13.60) bosses: were 70, 125, 85 (docs/BALANCING.md, "What two games showed"); (13.9996, the owner) Mia 125/125, was 100/100
    {"hard", "Hard", "One step up: enemies are a little faster too and do not wait between attacks. Save your ammunition.",
     {60, 150, 65, 115, 1, 0, 55, 150, 75, 110, 140, 100, 100, 100, 100, 150, 100, 100, 100, 160, 120, 100, 100, 140, 140, 100, 100, 100, 100, 100, 100, 0, 40, 3, 30,
      100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}},
    {"nightmare", "Nightmare", "Close to what Madhouse does, for two. Up to three enemies attack at the same time. Expect to die.",
     {50, 175, 50, 120, 2, 0, 45, 175, 65, 115, 115, 100, 100, 100, 100, 140, 100, 100, 100, 150, 115, 100, 100, 115, 115, 100, 100, 100, 100, 100, 100, 0, 40, 3, 30,
      100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}},
}};

struct BalanceOptions {
    bool on = false;
    int preset = kBalanceRecommended;  // the preset picked last: the Advanced page shows its numbers and goes back to them
    BalanceValues v = kBalancePresets[kBalanceRecommended].v;
    bool team = true;                  // harder with three and four players
    bool both = false;                 // (13.998) both players get every item: like team, not part of a preset
    bool operator==(const BalanceOptions& o) const { return on == o.on && preset == o.preset && v == o.v && team == o.team && both == o.both; }
};

inline int balance_clamp(int i, int x) { return std::min(kBalanceFields[i].hi, std::max(kBalanceFields[i].lo, x)); }

inline BalanceOptions balance_clean(BalanceOptions o) {
    if (o.preset < 0 || o.preset >= static_cast<int>(kBalancePresets.size())) o.preset = kBalanceRecommended;
    for (int i = 0; i < kBalanceCount; ++i) o.v[i] = balance_clamp(i, o.v[i]);
    return o;
}
// A preset picked: all its numbers. The switch and the box for three and four players stay as they are.
inline BalanceOptions balance_with_preset(BalanceOptions o, int preset) {
    o.preset = preset;
    o = balance_clean(o);
    o.v = kBalancePresets[o.preset].v;
    return o;
}
inline bool balance_is_custom(const BalanceOptions& o) { return balance_clean(o).v != kBalancePresets[balance_clean(o).preset].v; }

// ---- (13.65, the owner: "make it so that they can make custom presets and save them") YOUR OWN PRESETS: a name and all the numbers. Kept in re7mp.ini ([balance_presets], p0, p1 ...: "name|base|numbers"),
// listed under the built-in ones. "base" is the built-in preset whose numbers stand beside the boxes and that "Back to the preset's numbers" goes to.
struct BalanceSaved { std::string name; int base; BalanceValues v; };
constexpr size_t kBalanceSavedMax = 20, kBalanceSavedNameMax = 30;
inline std::vector<BalanceSaved>& balance_saved() { static std::vector<BalanceSaved> list; return list; }
inline std::string balance_saved_name(const std::string& typed) {  // letters, digits and what the script lets through (CFG.bal.read); "" = no usable name
    std::string s;
    for (const char c : typed) if ((static_cast<unsigned char>(c) < 128 && std::isalnum(static_cast<unsigned char>(c))) || std::string(" (),.-").find(c) != std::string::npos) if (c != ' ' || (!s.empty() && s.back() != ' ')) s += c;
    if (s.size() > kBalanceSavedNameMax) s.resize(kBalanceSavedNameMax);
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}
inline bool balance_same_word(const std::string& a, const std::string& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}
inline int balance_saved_find(const BalanceValues& v) {
    for (size_t i = 0; i < balance_saved().size(); ++i) if (balance_saved()[i].v == v) return static_cast<int>(i);
    return -1;
}
inline int balance_saved_named(const std::string& name) {
    for (size_t i = 0; i < balance_saved().size(); ++i) if (balance_same_word(balance_saved()[i].name, name)) return static_cast<int>(i);
    return -1;
}
// "" = saved (a name that is there already is written over); else why not, in words for the player.
inline std::string balance_save_as(const std::string& typed, const BalanceOptions& raw) {
    const std::string name = balance_saved_name(typed);
    const BalanceOptions o = balance_clean(raw);
    if (name.empty()) return "type a name for it first (letters and numbers)";
    if (balance_same_word(name, "Custom")) return "\"Custom\" is taken: pick another name";
    for (const auto& p : kBalancePresets) if (balance_same_word(name, p.name) || balance_same_word(name, p.key)) return "that is the name of a built-in preset: pick another one";
    if (!balance_is_custom(o)) return std::string("these are the numbers of \"") + kBalancePresets[o.preset].name + "\": change some on the Advanced or Each boss tab first";
    const int at = balance_saved_named(name);
    if (at < 0 && balance_saved().size() >= kBalanceSavedMax) return "there is room for " + std::to_string(kBalanceSavedMax) + " presets of your own: delete one first";
    if (at >= 0) balance_saved()[at] = {name, o.preset, o.v};
    else balance_saved().push_back({name, o.preset, o.v});
    return "";
}
inline std::string balance_name(const BalanceOptions& o) {
    if (!balance_is_custom(o)) return kBalancePresets[balance_clean(o).preset].name;
    const int i = balance_saved_find(balance_clean(o).v);
    return i < 0 ? "Custom" : balance_saved()[i].name;
}

// What was typed into a box: a whole number, a "%" or spaces around it are fine. False: nothing usable (the box goes back to what it was). Too high or too low = the nearest allowed one.
inline bool balance_parse(int i, const std::string& text, int& out) {
    std::string s;
    for (const char c : text) if (!std::isspace(static_cast<unsigned char>(c)) && c != '%') s += c;
    if (s.empty()) return false;
    const bool minus = s[0] == '-';
    if (minus || s[0] == '+') s.erase(0, 1);
    if (s.empty() || !std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) return false;
    const int n = s.size() > 6 ? 999999 : std::stoi(s);
    out = balance_clamp(i, minus ? -n : n);
    return true;
}

// ---- the choices of 13.23 (three steps for enemies and for bosses), which must go on meaning what they meant
constexpr int kBalanceOldSteps[3][2] = {{100, 100}, {75, 125}, {55, 150}};  // hits, takes
inline BalanceOptions balance_from_old(bool on, int enemies, int bosses) {
    BalanceOptions o;
    o.on = on;
    if (!on) return o;  // never used: the recommended preset waits for the switch
    if (enemies < 0 || enemies > 2) enemies = 0;
    if (bosses < 0 || bosses > 2) bosses = 0;
    for (int i = 0; i < kBalanceCount; ++i) o.v[i] = kBalanceFields[i].neutral;
    o.v[kBalHits] = kBalanceOldSteps[enemies][0];
    o.v[kBalTakes] = kBalanceOldSteps[enemies][1];
    o.v[kBalBossHits] = kBalanceOldSteps[bosses][0];
    o.v[kBalBossTakes] = kBalanceOldSteps[bosses][1];
    o.team = false;
    return o;
}
inline int balance_old_step(int hits) { return hits < 65 ? 2 : hits < 88 ? 1 : 0; }

// (13.65) Numbers saved by an older launcher that were just the preset's of that time (only the supplies differ: 110, 125, 115, 100 before) become the preset's of today, not "Custom".
// (13.9996) before_mia: saved by a launcher that had Mia at 100/100 for two players (re7mp.ini: no balance_rev=2 yet). Asked once only, so a Mia set back to 100 by hand stays.
constexpr int kBalanceRev = 2;
inline BalanceValues balance_refresh(int preset, BalanceValues v, bool before_mia = false) {
    if (before_mia && preset == kBalanceRecommended && v[kBalEachBoss] == 100 && v[kBalEachBoss + 1] == 100) {
        const BalanceValues& two = kBalancePresets[preset].v;
        BalanceValues w = v;
        w[kBalEachBoss] = two[kBalEachBoss];
        w[kBalEachBoss + 1] = two[kBalEachBoss + 1];
        return balance_refresh(preset, w) == two ? two : v;  // (other numbers of your own: all of them stay)
    }
    constexpr int kOldAmmo[] = {110, 125, 115, 100};
    // (13.86) and the speeds (enemies, bosses) and Marguerite's toughness, 100 for all, from before that build
    constexpr int kOldSpeed[] = {100, 100, 110, 115}, kOldBossSpeed[] = {100, 100, 105, 110};
    constexpr int kMarg = kBalEachBoss + 4;
    if (preset < 0 || preset >= static_cast<int>(kBalancePresets.size())) return v;
    const BalanceValues& today = kBalancePresets[preset].v;
    BalanceValues then = today;
    then[kBalSpeed] = kOldSpeed[preset];
    then[kBalBossSpeed] = kOldBossSpeed[preset];
    for (const int marg : {100, today[kMarg]}) {  // (an 11-number line has no numbers for each boss: they are today's)
        then[kMarg] = marg;
        for (const int ammo : {kOldAmmo[preset], today[kBalAmmo]}) {
            then[kBalAmmo] = then[kBalHeal] = then[kBalCraft] = ammo;  // (13.998: one number for all three before)
            if (v == then) return today;
        }
    }
    return v;
}

// ---- re7mp.ini: "balance_values=75,125,75,100,1,50,80,115,90,100,125"
inline std::string balance_values_text(const BalanceValues& v) {
    std::string s;
    for (const int x : v) s += (s.empty() ? "" : ",") + std::to_string(x);
    return s;
}
// All of them, or none. (13.63) The first 11 alone are from an older launcher: the bosses keep what "out" says already (the preset's).
inline bool balance_values_from(const std::string& text, BalanceValues& out) {
    std::stringstream ss(text);
    std::string part;
    BalanceValues v = out;
    int i = 0;
    for (; std::getline(ss, part, ','); ++i) if (i >= kBalanceCount || !balance_parse(i, part, v[i])) return false;
    if (i != kBalanceCount && i != kBalancePlayersCount && i != kBalanceBossCount && i != kBalanceOldCount) return false;
    if (i < kBalancePlayersCount) v[kBalHeal] = v[kBalCraft] = v[kBalAmmo];  // (13.998) an older launcher: "ammo" was all three; the rest stays the preset's
    out = v;
    return true;
}
inline std::string balance_saved_text(const BalanceSaved& s);
inline int balance_preset_from(const std::string& key) {
    for (int i = 0; i < static_cast<int>(kBalancePresets.size()); ++i) if (key == kBalancePresets[i].key) return i;
    return -1;
}

inline std::string balance_saved_text(const BalanceSaved& s) { return s.name + "|" + kBalancePresets[s.base].key + "|" + balance_values_text(s.v); }
inline bool balance_saved_from(const std::string& text, BalanceSaved& out) {
    const auto a = text.find('|'), b = a == std::string::npos ? a : text.find('|', a + 1);
    if (b == std::string::npos) return false;
    BalanceSaved s{balance_saved_name(text.substr(0, a)), balance_preset_from(text.substr(a + 1, b - a - 1)), {}};
    if (s.base < 0) s.base = kBalanceRecommended;
    s.v = kBalancePresets[s.base].v;
    if (s.name.empty() || !balance_values_from(text.substr(b + 1), s.v)) return false;
    out = s;
    return true;
}

inline std::filesystem::path balance_file(const std::filesystem::path& data_dir) { return data_dir / "re7mp_balance.json"; }

inline bool read_balance(const std::filesystem::path& data_dir, BalanceOptions& o, uint64_t& seq) {
    std::ifstream f(balance_file(data_dir), std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    mini::Value v;
    if (!mini::parse(ss.str(), v) || v.type != mini::Value::Type::Obj) return false;
    const auto* on = v.get("on");
    if (!on || on->type != mini::Value::Type::Bool) return false;
    auto num = [&](const char* key, double def) { const auto* n = v.get(key); return n && n->type == mini::Value::Type::Num && std::isfinite(n->num) ? n->num : def; };
    auto whole = [](double x) { return static_cast<int>(std::lround(std::max(-1e6, std::min(1e6, x)))); };
    seq = num("seq", 0) > 0 ? static_cast<uint64_t>(num("seq", 0)) : 0;
    if (!v.get("hits")) {  // the file of an older launcher
        o = balance_from_old(on->b, whole(num("enemies", 0)), whole(num("bosses", 0)));
        return true;
    }
    BalanceOptions r;
    r.on = on->b;
    if (const auto* p = v.get("preset"); p && p->type == mini::Value::Type::Str) r.preset = balance_preset_from(p->str);
    if (const auto* t = v.get("team"); t && t->type == mini::Value::Type::Bool) r.team = t->b;
    if (const auto* t = v.get("both"); t && t->type == mini::Value::Type::Bool) r.both = t->b;
    const int known = r.preset >= 0 && r.preset < static_cast<int>(kBalancePresets.size()) ? r.preset : kBalanceRecommended;
    for (int i = 0; i < kBalanceCount; ++i) r.v[i] = whole(num(kBalanceFields[i].key, i < kBalEachBoss ? kBalanceFields[i].neutral : kBalancePresets[known].v[i]));
    if (!v.get("heal")) r.v[kBalHeal] = r.v[kBalCraft] = r.v[kBalAmmo];  // (13.998)
    o = balance_clean(r);
    return true;
}

// ---- (13.115, docs/UNLOCKS.md) HOW HARD A CHOICE IS, for the run's record: the highest preset it is at least as hard as IN EVERY NUMBER. 0 = none of them, 1 two players, 2 hard, 3 nightmare. A preset made
// harder by hand keeps its place; one number made easier loses it. "Both get every item" is easier than any preset. Harder with three and four (team) is told apart by the script, which knows how many play.
inline int balance_harder(int i) {  // +1: a higher number is harder, -1: a lower one
    const std::string k = kBalanceFields[i].key;
    for (const char* up : {"takes", "speed", "more", "b_takes", "b_speed", "ff", "rev_s"}) if (k == up) return 1;
    return k.rfind("tough_", 0) == 0 || k.rfind("hard_", 0) == 0 ? 1 : -1;
}
// An update may change a preset's numbers. Who picked it before keeps its place with the old ones: `kept` is what these very numbers counted as when they were chosen (re7mp.ini, balance_rank).
struct BalanceKept { int rank = 0; BalanceValues v{}; };
inline BalanceKept& balance_kept() { static BalanceKept k; return k; }
inline int balance_rank(const BalanceOptions& raw) {
    const BalanceOptions o = balance_clean(raw);
    if (!o.on || o.both) return 0;
    int best = balance_kept().rank > 0 && balance_kept().v == o.v ? balance_kept().rank : 0;
    for (int p = 1; p < static_cast<int>(kBalancePresets.size()); ++p) {
        bool all = true;
        for (int i = 0; i < kBalanceCount; ++i) all = all && (o.v[i] - kBalancePresets[p].v[i]) * balance_harder(i) >= 0;
        if (all) best = std::max(best, p);
    }
    return std::min(best, 3);
}
inline const char* balance_rank_name(int r) { return r == 1 ? "Two players" : r == 2 ? "Hard" : r >= 3 ? "Nightmare" : "no preset"; }
// What the script says about the run that is being played (re7mp_run.json). Told again every minute; an old one is not about now.
struct RunNow { bool active = false; int rank = 0; };
inline RunNow read_run_now(const std::filesystem::path& data_dir, int64_t now_s) {
    RunNow r;
    std::ifstream f(data_dir / "re7mp_run.json", std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    mini::Value v;
    if (!mini::parse(ss.str(), v) || v.type != mini::Value::Type::Obj) return r;
    const auto *a = v.get("active"), *k = v.get("rank"), *at = v.get("at");
    if (!a || a->type != mini::Value::Type::Bool || !k || !at || std::fabs(static_cast<double>(now_s) - at->num) > 180) return r;
    r.rank = static_cast<int>(std::max(0.0, std::min(3.0, k->num)));
    r.active = a->b;
    return r;
}
// "" = nothing to ask: no run, or it is not lowered.
inline std::string balance_lower_question(const RunNow& run, const BalanceOptions& want) {
    const int r = balance_rank(want);
    if (!run.active || r >= run.rank) return "";
    return std::string("The run you are playing counts as \"") + balance_rank_name(run.rank) + "\" so far.\n\nWith this change it is easier. After 30 seconds of play the run counts as " +
           (r == 0 ? std::string("played without a preset") : std::string("\"") + balance_rank_name(r) + "\"") + " from then on, also when you change it back later. Loading an older save brings back what it had.\n\nChange it anyway?";
}

// Makes the file say this; nothing is written when it already does. False: the folder can't be written.
inline bool sync_balance(const std::filesystem::path& data_dir, const BalanceOptions& raw, bool* wrote = nullptr) {
    if (wrote) *wrote = false;
    const BalanceOptions want = balance_clean(raw);
    BalanceOptions have;
    uint64_t old_seq = 0;
    const bool had = read_balance(data_dir, have, old_seq);
    if (had && have == want) {  // (13.65) the same numbers under another name (just saved as a preset of your own) are written too: the name is told in the game
        std::ifstream f(balance_file(data_dir), std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        if (ss.str().find("\"rank\":" + std::to_string(balance_rank(want)) + ",") != std::string::npos && (ss.str().find("\"name\":\"" + balance_name(want) + "\"") != std::string::npos || !want.on)) return true;
    }
    uint64_t seq = death_options_seq_now();
    if (had && seq <= old_seq) seq = old_seq + 1;
    std::string s = std::string("{\"on\":") + (want.on ? "true" : "false") + ",\"v\":2,\"preset\":\"" + kBalancePresets[want.preset].key + "\",\"name\":\"" + balance_name(want) + "\",\"rank\":" + std::to_string(balance_rank(want));
    for (int i = 0; i < kBalanceCount; ++i) s += std::string(",\"") + kBalanceFields[i].key + "\":" + std::to_string(want.v[i]);
    s += std::string(",\"team\":") + (want.team ? "true" : "false") + ",\"both\":" + (want.both ? "true" : "false") + ",\"enemies\":" + std::to_string(balance_old_step(want.v[kBalHits])) + ",\"bosses\":" +
         std::to_string(balance_old_step(want.v[kBalBossHits])) + ",\"seq\":" + std::to_string(seq) + "}\n";
    std::error_code ec;
    std::filesystem::create_directories(data_dir, ec);
    const auto tmp = data_dir / "re7mp_balance.tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << s;
        if (!f) return false;
    }
    std::filesystem::rename(tmp, balance_file(data_dir), ec);
    if (ec) return false;
    if (wrote) *wrote = true;
    return true;
}

// The bosses (and, 13.107, what the DLCs have) with numbers of their own, in one line; nothing when there is none.
inline std::string balance_bosses_text(const BalanceValues& v) {
    std::string s;
    for (int b = 0; b < kBalanceBosses + kBalanceDlcs; ++b) {
        const int i = b < kBalanceBosses ? kBalEachBoss + 2 * b : kBalEachDlc + 2 * (b - kBalanceBosses);
        if (v[i] == 100 && v[i + 1] == 100) continue;
        s += std::string(s.empty() ? "On top of that: " : "; ") + kBalanceFields[i].label + " " + std::to_string(v[i]) + "% as tough, hits " + std::to_string(v[i + 1]) + "%";
    }
    return s.empty() ? s : s + ".\n";
}

// (13.998) The tab "Supplies, players" in one line: only what is not the game's own (or, for the supplies, not the same as the ammunition).
inline std::string balance_more_text(const BalanceValues& v) {
    std::string s;
    const auto add = [&s](const std::string& t) { s += (s.empty() ? "" : ", ") + t; };
    for (const int i : {kBalHandgun, kBalShotgun, kBalMagnum, kBalMachineGun, kBalGrenades}) {
        if (v[i] == 100) continue;
        const char* const what[] = {"handgun", "shotgun", "magnum", "machine gun", "grenade"};
        add(std::string(what[i - kBalHandgun]) + " rounds " + std::to_string(v[i]) + "% of that");
    }
    if (v[kBalGrab] != 100) add("pause between Molded grabs " + std::to_string(v[kBalGrab]) + "%");
    if (v[kBalFriendly] > 0) add("friendly fire " + std::to_string(v[kBalFriendly]) + "%");
    if (v[kBalBleed] != 40) add("bleed-out " + std::to_string(v[kBalBleed]) + " s");
    if (v[kBalReviveTime] != 3) add("revive in " + std::to_string(v[kBalReviveTime]) + " s");
    if (v[kBalReviveHealth] != 30) add("revived with " + std::to_string(v[kBalReviveHealth]) + "% health");
    return s.empty() ? s : " Also: " + s + ".";
}

// What a preset sets, for the page and the log, in plain words.
inline std::string balance_summary(const BalanceValues& v) {
    auto p = [&](int i) { return std::to_string(v[i]) + "%"; };
    return "Enemies: you do " + p(kBalHits) + " damage, they do " + p(kBalTakes) + ", stagger " + p(kBalStun) + ", speed " + p(kBalSpeed) + ", " + std::to_string(v[kBalMore]) + " more attacking at once, pause " +
           p(kBalPause) + ".\nBosses: you do " + p(kBalBossHits) + " damage, they do " + p(kBalBossTakes) + ", stagger " + p(kBalBossStun) + ", speed " + p(kBalBossSpeed) + ".\n" + balance_bosses_text(v) + "You find: ammunition " + p(kBalAmmo) + ", healing " + p(kBalHeal) + ", crafting items " + p(kBalCraft) + "." +
           balance_more_text(v) + " (100% is the game as it is.)";
}

}  // namespace re7mp
