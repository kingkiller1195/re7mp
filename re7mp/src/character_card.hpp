#pragma once
// (13.113) THE CASE FILE beside the character list (gui_look.inl, draw_char_photo): which group a character of character.hpp belongs to (each has a plain symbol), and what choosing them changes.
// What it says is what the script does (re7mp.lua, CFG.myself: everybody but Ethan is put on your own body too; Ethan is back in a cutscene, with a headset, with a hurt leg, and as somebody else).
#include <string>

namespace re7mp {

enum class CharGroup { Anyone, Survivors, FilmCrew, Family, Ship, Soldiers, Police, Molded, Players21, Unknown };

inline CharGroup char_group(const std::string& key) {
    const auto in = [&](const char* list) { return (std::string(" ") + list + " ").find(" " + key + " ") != std::string::npos; };
    if (key == "auto") return CharGroup::Anyone;
    if (in("ethan mia mia_daughters mia_jacket")) return CharGroup::Survivors;
    if (in("clancy pete andre")) return CharGroup::FilmCrew;
    if (in("jack marguerite lucas zoe joe zoe_infected eveline jack_saw zoe_story jack_before marguerite_before lucas_before lucas_nah lucas_mutated swamp_man")) return CharGroup::Family;
    if (in("alan crew crew_dirty")) return CharGroup::Ship;
    if (in("chris soldier soldier_dirty soldier_wet")) return CharGroup::Soldiers;
    if (in("deputy") || in("beret")) return CharGroup::Police;  // (13.146: beret = the deputy after the garage)
    if (in("molded molded_blade molded_fat molded_white molded_white_fat molded_swamp")) return CharGroup::Molded;
    if (key == "hoffman") return CharGroup::Players21;  // (13.187)
    return CharGroup::Unknown;
}
inline const char* char_group_name(CharGroup g) {
    switch (g) {
        case CharGroup::Anyone: return "Whoever the story needs";
        case CharGroup::Survivors: return "The couple";
        case CharGroup::FilmCrew: return "The film crew";
        case CharGroup::Family: return "The family";
        case CharGroup::Ship: return "The ship";
        case CharGroup::Soldiers: return "Soldiers";
        case CharGroup::Police: return "Police";
        case CharGroup::Molded: return "Molded";  // (13.187: was "Locked", when nobody could earn them)
        case CharGroup::Players21: return "Lucas's guests";
        default: return "Unidentified";
    }
}
// (13.139) Our photo of the infected Zoe (512 x 512) was taken much closer than the other 23: the cut that suits them took her mouth and the crystals on her neck away (the owner: "why does zoe look like
// this?"). Where the card's strip of a photo begins, 0 = at the top, 1 = as far down as it goes; `ours`: not a player's own picture.
inline bool photo_is_close(const std::string& key, bool ours) { return ours && key == "zoe_infected"; }
inline double photo_cut(const std::string& key, bool ours) { return photo_is_close(key, ours) ? 1.0 : 0.2; }
struct CharCard { std::string others, you, note; };
// `friend_mode`: the choice is what Ethan's friend looks like, and you stay as you are.
inline CharCard char_card(const std::string& key, bool friend_mode) {
    if (friend_mode) return {key == "auto" ? "The mod's own body for the friend." : "Ethan's friend looks like this.", "Nothing changes.", ""};
    if (key == "auto") return {"They see the character you are playing at that moment.", "Nothing changes.", ""};
    if (key == "ethan") return {"They always see you as Ethan.", "Nothing changes.", ""};
    return {"They see you as this character.", "Your own hands and body change too, while you play as Ethan.",
            key == "zoe_infected" || key == "swamp_man" || key == "soldier_wet" || key == "molded_swamp" ? "Needs the End of Zoe DLC. Without it you stay Ethan." :
            key == "lucas_nah" || key == "soldier_dirty" || key == "molded_white" || key == "molded_white_fat" || key == "lucas_mutated" ? "Needs the Not a Hero DLC (free). Without it you stay Ethan." : "Ethan is back in cutscenes, in VR and with a hurt leg."};
}

}  // namespace re7mp
