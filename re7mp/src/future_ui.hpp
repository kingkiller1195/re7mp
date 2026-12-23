#pragma once
// (10.25) THE TOP OF THE WINDOW AND ITS SIZE, without the window: the two "coming later" boxes (BioRand 7 and VR) and the arithmetic of the bigger
// window. Everything here is plain text or plain numbers, so it is all tested (tests/core_tests.cpp, test_future_ui); gui_win.cpp only draws it.
//
//   * The two boxes started as switches for features that were only being prepared: each one starts off, is saved in re7mp.ini (biorand=0|1, vr=0|1).
//     BioRand's still does nothing but warn ("not implemented yet, we are only preparing"). (13.36) VR's is the VR add-on's switch now: ticked, the launcher
//     puts addons/vr.lua into the game (gui_win.cpp, on_vr_box) and this window says what it does; unticked, it takes it out.
//   * (12.31) The window is resizable: it opens kDefaultClientW wide, can be made as small as kClientW x client_height(kLogMin), and goes full screen.
//   * The window grew from 680 x 750 to kClientW x (870 at most). The old controls are the same controls: they moved down by kTopBand (the strip the
//     two boxes sit in) and the ones that used to reach the right edge got kExtraW wider. The log is the only part that can shrink: on a small or
//     heavily scaled screen it gets shorter (fit_log_height) so that the window does not run off the bottom of the screen.
#include <algorithm>
#include <cctype>
#include <string>

namespace re7mp {

// ---- the two "coming later" boxes ------------------------------------------------------------------

enum class FutureFeature { BioRand, Vr };

// The key in re7mp.ini ("biorand=1").
inline const char* future_ini_key(FutureFeature f) { return f == FutureFeature::Vr ? "vr" : "biorand"; }
inline const char* future_label(FutureFeature f) { return f == FutureFeature::Vr ? "VR support" : "BioRand 7 randomizer"; }

// What the ini says. The boxes START OFF: only an explicit yes ("1", "true", "yes", "on", any case) turns one on.
inline bool future_flag_on(const std::string& v) {
    std::string s;
    for (const char c : v) {
        if (!std::isspace(static_cast<unsigned char>(c))) s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s == "1" || s == "true" || s == "yes" || s == "on";
}

inline std::string future_band_title() { return "Extras:"; }  // (13.36: was "Coming later:"; BioRand has its own menu, the VR box works now)

// The short line that is always in the strip, to the right of the two boxes (12.31: it was a two-line warning in capitals; the window that opens when
// a box is ticked still says in full that nothing is built yet).
inline std::string future_band_note() { return "Adds the VR add-on (untested)"; }  // (13.36: was "Saved only: no effect yet.")
// (12.41) the button that appears while the VR support box is ticked: it opens VR Reloaded's Nexus page (its files may not be shipped with this program)
inline std::string future_vr_link_button() { return "Get VR Reloaded (Nexus page)"; }

inline std::string future_tick_title(FutureFeature f) {
    return f == FutureFeature::Vr ? "VR support - the VR add-on is installed" : "Molded Together Launcher - BioRand 7 (not implemented yet)";
}

// The window that opens when a box is ticked (not when it is unticked).
inline std::string future_tick_text(FutureFeature f) {
    if (f == FutureFeature::Vr) {  // (13.36) shown after the add-on was put in
        return "THE VR ADD-ON IS INSTALLED\n\n"
               "It is a small extra script (reframework\\autorun\\re7mp\\vr.lua) for playing this mod in REFramework's own VR. It only does something while a headset and its "
               "controllers are on. Untick the box to take it out again; while the box is ticked, \"Install / update mod\" and the launcher's updates keep it current.\n\n"
               "What it adds:\n"
               " - melee swings in VR count in co-op: the other player hears and sees them, and a joiner's VR swings damage the host's enemies;\n"
               " - reviving in VR: hold the grip button with your hand on the player who is down for 3 seconds, or, when they are in VR too, hold hands (both grips) for 1 second.\n\n"
               "It has NOT been tried with a headset yet. If something does not work, send a bug report.\n\n"
               "VR Reloaded (the button next to this box opens its Nexus page) is another VR mod; it has not been tried with this add-on.\n\n"
               "If the game is running, restart it.";
    }
    return "BIORAND 7 RANDOMIZER: NOT IMPLEMENTED YET\n\n"
           "We are only preparing the program for it. Ticking this box does nothing in the game today: it only saves your choice (re7mp.ini, "
           "biorand=1) so that a later version can use it.\n\n"
           "What we are preparing for, none of it working yet:\n"
           " - a place in this window for the BioRand 7 seed, and a way to get the randomized game from BioRand (re7.biorand.net) without leaving "
           "the program;\n"
           " - a check that you and the person you play with installed the SAME seed.\n\n"
           "BioRand 7 is the BioRand team's own project, not part of this mod. Playing a BioRand 7 seed together with this mod has not been tried, "
           "so do not expect it to work.\n\n"
           "Nothing was changed in your game.";
}

// The log line when a box is clicked.
inline std::string future_log_line(FutureFeature f, bool on) {
    if (f == FutureFeature::Vr) return std::string(future_label(f)) + (on ? ": ticked (the VR add-on goes into your RE7 folder)." : ": unticked (the VR add-on comes out).");  // (13.36)
    return std::string(future_label(f)) + (on ? ": ticked. Saved only: it is NOT IMPLEMENTED YET, nothing changes in the game."
                                              : ": unticked.");
}

// The log line at the start when an ini has a box ticked from last time ("" when both are off): a report that says "it did nothing" has the reason.
inline std::string future_startup_line(bool biorand_on, bool vr_on) {
    std::string s;
    if (biorand_on) s = std::string("Coming later: ") + future_label(FutureFeature::BioRand) + " is ticked (from last time). It is NOT IMPLEMENTED YET: nothing changes in the game.";
    // (13.36) the VR box works: the add-on is kept in the game folder while it is ticked
    if (vr_on) s += std::string(s.empty() ? "" : " ") + future_label(FutureFeature::Vr) + " is ticked (from last time): the VR add-on is kept in your RE7 folder and up to date.";
    return s;
}

// ---- (13.17) THE BALANCING PAGES ---------------------------------------------------------------------
// The owner: "the menu will allow customisation of the balancing for enemies, items, speed of enemies and boss fights"; (13.23) "unlock the balancing settings on the exe but put an experimental
// warning on the co op balancing menu"; (13.55) "make defaults for balancing and an advanced tab or it to modify exact values". Presets and Advanced are two tabs of the same page; the numbers, their
// limits and the presets are in balance_options.hpp, what they do in the game is CFG.bal in the script. Why these numbers: docs/BALANCING.md.
inline std::string balance_button() { return "Balancing..."; }
inline std::string balance_heading() { return "Co-op balancing (EXPERIMENTAL)"; }
inline std::string balance_text() {
    return "WARNING: experimental and not played through yet. It may feel unfair or cause bugs: switch it off if something breaks. The host's choices count for all players, only while "
           "you are connected, and can be changed while you play.";
}
inline std::string balance_switch_label() { return "Balance the game for co-op (off: the game as it is)"; }
inline std::string balance_tab_presets() { return "Presets"; }
inline std::string balance_tab_advanced() { return "Advanced"; }
inline std::string balance_team_label() { return "Harder with three and four players (enemies take even more shots, more of them attack, more ammunition)"; }
inline std::string balance_reset_button() { return "Back to the preset's numbers"; }
inline std::string balance_custom_note() { return "Your own numbers, from the Advanced tab. Pick a preset to go back to one."; }
// Beside each box on the Advanced page: "preset 75% (40 to 150)"
inline std::string balance_hint(int preset, int lo, int hi, const std::string& unit) {
    return "preset " + std::to_string(preset) + unit + " (" + std::to_string(lo) + " to " + std::to_string(hi) + ")";
}

// ---- the size of the window ------------------------------------------------------------------------
// All in "logical" pixels (96 per inch): gui_win.cpp scales them with the screen's DPI, like every other number in the window.

namespace ui_layout {
constexpr int kOldClientW = 680;               // the width of the window before 10.25 (it was 680 x 750)
constexpr int kClientW = 760;                  // the width the controls are laid out for, and the narrowest the window can be made (12.31: it is resizable now)
constexpr int kDefaultClientW = 900;           // (12.31) how wide it opens
constexpr int kExtraW = kClientW - kOldClientW;  // how much wider the controls that used to reach the right edge are now
constexpr int kHeaderH = 42;                   // (12.31) the tabs and the Dark mode / Full screen buttons, with a divider under them
constexpr int kStripH = 30;                    // (12.31) the "Coming later" boxes (one row now: the note sits to the right of them)
constexpr int kBannerH = 58;                   // (13.17: 8 taller, for the picture; the death rows gave the 8 back) (12.118) the banner above the tabs (the game's name in its colour), painted by the window
constexpr int kTopBand = kBannerH + kHeaderH + kStripH;   // everything above the old layout; the old layout starts under it
constexpr int kDeathH = 72;                    // (12.31) the "When a player dies" rows, added after the "Play as" row
constexpr int kCreditH = 20;                   // (12.31) the credit line, just above the log
constexpr int kLogTop = 588 + kDeathH + kCreditH;  // where the log starts inside the old layout (the log is the last thing in it)
constexpr int kLogWant = 160;                  // the log's height when the window opens
constexpr int kLogMin = 70;                    // the shortest it is made to fit a small screen (and the shortest the window can be dragged to)
constexpr int kBottom = 12;                    // the gap under the log

static_assert(kExtraW == 80, "the controls that reach the right edge are widened by exactly this much in gui_win.cpp");

constexpr int client_height(int log_h) { return kTopBand + kLogTop + log_h + kBottom; }

// The log's height for a screen whose usable height (what is left of the screen above the task bar, minus the window's title bar and borders) is
// `avail_client_h` logical pixels. <= 0 means "unknown": the wanted height. Never taller than wanted, never shorter than kLogMin.
inline int fit_log_height(int avail_client_h) {
    if (avail_client_h <= 0) return kLogWant;
    const int room = avail_client_h - (kTopBand + kLogTop + kBottom);
    return std::min(kLogWant, std::max(kLogMin, room));
}

// (12.31) How much bigger than the laid-out size the client area is, in logical pixels (never negative for the width: the window is not made narrower
// than kClientW). Controls that reach the right edge move or stretch by dx; the log also stretches by dy (which may be negative down to kLogMin - log_h).
struct Extra { int dx; int dy; };
inline Extra extra_for(int client_w, int client_h, int log_h) {
    return Extra{std::max(0, client_w - kClientW), client_h - client_height(log_h)};
}
}  // namespace ui_layout

}  // namespace re7mp
