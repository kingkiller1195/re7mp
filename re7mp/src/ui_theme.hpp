#pragma once
// (12.31) THE LOOK OF THE WINDOW, without the window: the colour scheme (dark and light), the two game tabs, the credit line and the plain-English
// texts of the header and of the Resident Evil 8 tab. Everything here is plain numbers and text, so it is tested (tests/core_tests.cpp,
// test_ui_theme); gui_win.cpp only paints it. Colours are 0xRRGGBB here (gui_win.cpp turns them into Windows' own order).
//
//   * Two palettes, one per mode. Every pair that is drawn on top of another (text on the window, muted text, text in a box, white or black on a
//     tab's colour) keeps a contrast of at least 4.5 : 1 (the test measures it), so neither mode can be unreadable.
//   * One accent colour per game: orange for RE7 and gold for RE8 (dark text on it, in both modes), and red for the BioRand menu on the right (white text).
//     The selected tab or menu is filled with its accent.
//   * (12.31, 16:33) The on / off switches (every tick box, and the Multiplayer / Ethan's friend pair): a green pill with the knob on the right is ON, a red pill with
//     the knob on the left is OFF, the knob is white (the colours of the two pictures the owner sent). The same in both modes.
//   * The mode starts as the player's Windows setting (the caller says which: system_dark) until re7mp.ini has a choice ("theme=dark|light").
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

namespace re7mp {
namespace ui_theme {

enum class Game { Re7 = 1, Re8 = 2, BioRand = 3 };

struct Palette {
    uint32_t window;      // the background of the window and of every label
    uint32_t panel;       // an unselected tab and the header buttons
    uint32_t text;
    uint32_t muted;       // notes and the credit line
    uint32_t edit_bg;     // text boxes, drop-downs and the log
    uint32_t edit_text;
    uint32_t border;      // thin lines
    uint32_t accent_re7;
    uint32_t accent_re8;
    uint32_t on_accent;   // text on an accent colour (a dark ink in both modes: orange and gold are both light enough for it)
    uint32_t accent_biorand;  // (12.31) the BioRand menu and its page: red
    uint32_t on_biorand;      // text on that red: white
    uint32_t switch_on;       // (12.31) the track of a switch that is ON (green)
    uint32_t switch_off;      // ... and OFF (red)
    uint32_t knob;            // the round knob of a switch: white
};

inline Palette palette(bool dark) {
    if (dark) return Palette{0x1B1F1D, 0x2A312E, 0xE8ECE9, 0xA9B2AC, 0x111412, 0xE8ECE9, 0x3A433E, 0xF28C28, 0xF2C230, 0x101311, 0xD61F26, 0xFFFFFF, 0x1F6F36, 0xD61F26, 0xFFFFFF};
    return Palette{0xF4F5F2, 0xE3E6E0, 0x1E2321, 0x4F5853, 0xFFFFFF, 0x1E2321, 0xC5CAC3, 0xE8710A, 0xE6B422, 0x1E2321, 0xD61F26, 0xFFFFFF, 0x1F6F36, 0xD61F26, 0xFFFFFF};
}

// (13.108) THE LOOKS of the launcher: the same window, drawn in three ways (gui_look.inl). Each has a dark and a light set of colours.
enum Look { kLookClean = 0, kLookTape = 1, kLookHouse = 2, kLooks = 3 };
inline const char* look_name(int l) { return l == kLookTape ? "Evidence tape" : l == kLookHouse ? "Old house" : "Clean"; }
inline const char* look_key(int l) { return l == kLookTape ? "tape" : l == kLookHouse ? "house" : "clean"; }
inline int look_from_key(const std::string& k) { return k == "clean" ? kLookClean : k == "house" ? kLookHouse : kLookTape; }
inline Palette palette_of(int look, bool dark) {
    if (look == kLookTape) {
        if (dark) return Palette{0x16171A, 0x26282D, 0xEDEAE0, 0xA8A79E, 0x0D0E10, 0xEDEAE0, 0x3D4046, 0xF0A23A, 0xF2C230, 0x17120A, 0xD61F26, 0xFFFFFF, 0x2C7A45, 0x8E2A2A, 0xFFFFFF};
        return Palette{0xEAE6DA, 0xDAD5C6, 0x1F1E1B, 0x565247, 0xFBF9F2, 0x1F1E1B, 0xB5AF9D, 0xE8860F, 0xE6B422, 0x17120A, 0xC91C23, 0xFFFFFF, 0x1F6F36, 0xB3262B, 0xFFFFFF};
    }
    if (look == kLookHouse) {
        if (dark) return Palette{0x1D1612, 0x33271F, 0xF1E6D3, 0xBCAA92, 0x120D0A, 0xF1E6D3, 0x57432F, 0xD9A04A, 0xF2C230, 0x1B1209, 0xB3262B, 0xFFFFFF, 0x4F6B34, 0x7D2B22, 0xF6EBD8};
        return Palette{0xEFE5D2, 0xE0D2B8, 0x2A1D13, 0x64503C, 0xFBF5E8, 0x2A1D13, 0xB79F7D, 0xC98624, 0xE0AC20, 0x1B1209, 0xB3262B, 0xFFFFFF, 0x46662C, 0x9C3527, 0xFFFFFF};
    }
    if (dark) return Palette{0x121513, 0x1F2521, 0xE9E9E2, 0xA9AFA8, 0x0A0C0B, 0xE9E9E2, 0x39413B, 0xF0A23A, 0xF2C230, 0x17120A, 0xD61F26, 0xFFFFFF, 0x2C7A45, 0x7A3030, 0xFFFFFF};
    return Palette{0xF6F7F4, 0xE5E8E2, 0x1E2321, 0x4F5853, 0xFFFFFF, 0x1E2321, 0xC5CAC3, 0xEE8E1C, 0xE6B422, 0x1E1406, 0xD61F26, 0xFFFFFF, 0x1F6F36, 0xB3262B, 0xFFFFFF};
}

inline uint32_t accent_of(const Palette& p, Game g) { return g == Game::Re8 ? p.accent_re8 : g == Game::BioRand ? p.accent_biorand : p.accent_re7; }
// Which page of the window is shown: 1 = Resident Evil 7, 2 = Resident Evil 8, 3 = BioRand 7. What the line under the tabs, the rings and the shown tab take their colour from.
inline Game game_of_page(int page) { return page == 2 ? Game::Re8 : page == 3 ? Game::BioRand : Game::Re7; }

// WCAG relative luminance and contrast ratio (1 to 21) of two 0xRRGGBB colours.
inline double luminance(uint32_t rgb) {
    const auto lin = [](uint32_t v) {
        const double c = static_cast<double>(v) / 255.0;
        return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin((rgb >> 16) & 255u) + 0.7152 * lin((rgb >> 8) & 255u) + 0.0722 * lin(rgb & 255u);
}
inline double contrast(uint32_t a, uint32_t b) {
    double la = luminance(a), lb = luminance(b);
    if (la < lb) std::swap(la, lb);
    return (la + 0.05) / (lb + 0.05);
}

// ---- re7mp.ini: theme=dark | light. Anything else (or nothing) means "the Windows setting".
inline const char* theme_ini_value(bool dark) { return dark ? "dark" : "light"; }
inline bool theme_from_ini(const std::string& v, bool system_dark) {
    std::string s;
    for (const char c : v) {
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') s += static_cast<char>((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
    }
    if (s == "dark") return true;
    if (s == "light") return false;
    return system_dark;
}

// ---- the words ------------------------------------------------------------------------------------------------------------------------------
// (12.31, 29 Nov) The program is "Molded Together Launcher" now: RE7 co-op is ours, RE8 co-op is croissant's (his own mod, started from his tab), BioRand comes later.
inline std::string app_title() { return "Molded Together Launcher"; }
// (12.31) The top right is a sun and a moon, not words: the button is drawn as a small pill with both, the one for the mode you are in lit. Its text is not drawn;
// it is what a screen reader says, and it names what a click does (so in dark mode it offers the light one). Full screen is the window's own maximize button (and F11).
inline std::string theme_button_text(bool dark_now) { return dark_now ? "Light mode" : "Dark mode"; }
inline std::string tab_title(Game g) { return g == Game::Re8 ? "Resident Evil 8" : g == Game::BioRand ? "BioRand 7" : "Resident Evil 7"; }
// The line on the right, just above the log.
inline std::string credit_line() { return "Made by kingkiller1195 and croissant"; }

// (12.31, 29 Nov) The Resident Evil 8 tab. RE8 co-op is croissant's own mod ("village-coop", github.com/xXCroissantXx/RE8-coop): this tab downloads its newest release
// for THIS computer's system, runs that release's own installer and starts the game through Steam (re8_coop.hpp). `linux_host` = SteamOS / Linux (through Proton).
inline std::string re8_heading() { return "Resident Evil 8: co-op by croissant"; }
inline std::string re8_text(bool linux_host) {
    return std::string("Resident Evil 8 co-op (village-coop) is croissant's own mod. It is not part of this program: Install downloads its newest release from GitHub "
                       "(github.com/xXCroissantXx/RE8-coop) and runs that release's own installer.\r\n\r\n") +
           (linux_host ? "This computer: Linux / SteamOS. You get the Linux package (install-linux.sh). It runs in the background, with no window of its own, so your "
                         "SteamID64 has to be filled in below (it is filled with yours when Steam's files name it). It keeps everything inside the game's own Proton folder; no sudo."
                       : "This computer: Windows. You get the Windows package (Install.cmd). Its own window opens and asks for anything it needs.") +
           "\r\n\r\nStart runs Resident Evil Village through Steam, the way a click in Steam does.";
}
inline std::string re8_friend_label() { return "Your SteamID64:"; }  // (12.41) the box is filled with your own id (a typed one is kept)
inline std::string re8_friend_hint(bool linux_host) {  // (12.32) shorter: the two buttons next to the box took the room
    return linux_host ? "17 digits (needed here)" : "empty: installer asks";
}
inline std::string re8_myid_button() { return "Copy my ID"; }  // (12.32) your own SteamID64, to send to your friend. (12.42: "Pick a friend..." was removed, this one stays)
inline std::string re8_install_button() { return "Install / update co-op"; }
inline std::string re8_start_button() { return "Start Resident Evil 8"; }
inline std::string re8_releases_button() { return "Releases page"; }
inline std::string re8_copy_button() { return "Copy Steam launch option"; }
// (12.31, 30 Nov) The folder row (the same three controls as the Resident Evil 7 page: a box, Browse, Detect), the "Installed:" row, and the "Updates:" row (Check now, and a
// box that makes it look when the window opens).
inline std::string re8_folder_label() { return "RE8 folder:"; }
inline std::string re8_installed_label() { return "Installed:"; }
inline std::string re8_updates_label() { return "Updates:"; }
inline std::string re8_check_button() { return "Check now"; }
inline std::string re8_auto_label() { return "Check for updates when this opens"; }
// Linux / SteamOS only: Proton ignores REFramework unless Steam is told to load it. The program cannot change Steam's launch options for you.
inline std::string re8_launch_note() {
    return "Linux / SteamOS, once: in Steam, right-click Resident Evil Village > Properties > Launch Options, and paste what the button copies. Without it, Proton "
           "ignores REFramework and the game starts without the mod. Start the game once from Steam first if you never have (that makes its Proton folder).";
}
inline std::string re8_status_text(const std::string& installed_tag) {
    return installed_tag.empty() ? "Not installed from here yet. Install / update co-op looks for the newest release."
                                 : "Installed from here: " + installed_tag + ". Install / update co-op looks for a newer one.";
}
// The question before anything is downloaded: what, from where, and what it will do.
inline std::string re8_confirm_text(const std::string& tag, const std::string& file, bool linux_host) {
    return "Install Resident Evil 8 co-op " + tag + "?\n\nThis downloads " + file + " from github.com/xXCroissantXx/RE8-coop (croissant's mod) and runs its " +
           (linux_host ? "install-linux.sh in the background. It downloads REFramework and the Windows .NET runtime into the game's Proton folder, and if another mod's "
                         "dinput8.dll is already in the game folder, it is replaced and the old one is kept as dinput8.dll.backup."
                       : "Install.cmd. A window opens: it finds the game, installs REFramework and the mod, and asks for anything else it needs.") +
           "\n\nSaves are never touched.";
}

// (13.55) The BioRand 7 page works now: its words are in biorand_seed.cpp (seed_page_heading ...).

}  // namespace ui_theme
}  // namespace re7mp
