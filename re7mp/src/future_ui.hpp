#pragma once
// (10.25) THE TOP OF THE WINDOW AND ITS SIZE, without the window: the two "coming later" boxes (BioRand 7 and VR) and the arithmetic of the bigger
// window. Everything here is plain text or plain numbers, so it is all tested (tests/core_tests.cpp, test_future_ui); gui_win.cpp only draws it.
//
//   * The two boxes do NOTHING yet. They are in the program so that it is ready for them: each one starts off, is saved in re7mp.ini (biorand=0|1,
//     vr=0|1) and shows a warning when it is ticked ("not implemented yet, we are only preparing"). Nothing is written for the script, the game never
//     hears of them, and nothing else in the program looks at them. When a feature is built, its box is the switch to hang it on.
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

inline std::string future_band_title() { return "Coming later:"; }

// The short line that is always in the strip, to the right of the two boxes (12.31: it was a two-line warning in capitals; the window that opens when
// a box is ticked still says in full that nothing is built yet).
inline std::string future_band_note() { return "Saved only: no effect yet."; }
// (12.41) the button that appears while the VR support box is ticked: it opens VR Reloaded's Nexus page (its files may not be shipped with this program)
inline std::string future_vr_link_button() { return "Get VR Reloaded (Nexus page)"; }

inline std::string future_tick_title(FutureFeature f) {
    return f == FutureFeature::Vr ? "Molded Together Launcher - VR support (not implemented yet)" : "Molded Together Launcher - BioRand 7 (not implemented yet)";
}

// The window that opens when a box is ticked (not when it is unticked).
inline std::string future_tick_text(FutureFeature f) {
    if (f == FutureFeature::Vr) {
        return "VR SUPPORT: NOT IMPLEMENTED YET\n\n"
               "We are only preparing the program for it. Ticking this box does nothing in the game today: it only saves your choice (re7mp.ini, "
               "vr=1) so that a later version can use it.\n\n"
               "Nothing about playing this mod in VR has been built or tried. If you run RE7 in VR with this mod anyway, do not expect it to work.\n\n"
               "VR Reloaded is the VR mod this is being prepared for. Its author does not allow its files to be reused, so this program cannot install it: a button next to this box opens "
               "its Nexus page, and you install it from there yourself.\n\n"
               "Nothing was changed in your game.";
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
    return std::string(future_label(f)) + (on ? ": ticked. Saved only: it is NOT IMPLEMENTED YET, nothing changes in the game."
                                              : ": unticked.");
}

// The log line at the start when an ini has a box ticked from last time ("" when both are off): a report that says "it did nothing" has the reason.
inline std::string future_startup_line(bool biorand_on, bool vr_on) {
    if (!biorand_on && !vr_on) return "";
    std::string which = biorand_on ? future_label(FutureFeature::BioRand) : "";
    if (vr_on) which += std::string(which.empty() ? "" : " and ") + future_label(FutureFeature::Vr);
    return "Coming later: " + which + (biorand_on && vr_on ? " are" : " is") +
           " ticked (from last time). They are NOT IMPLEMENTED YET: nothing changes in the game.";
}

// ---- (13.17) THE BALANCING PAGE: A PLACEHOLDER ------------------------------------------------------
// The owner: "we should also plan out balancing since this game is easy with 2 people, we will make the balancing optional and in another menu for the exe, the menu will allow customisation of
// the balancing for enemies, items, speed of enemies and boss fights. This is not built yet but should be added anyway for a placeholder". Every control on the page is greyed out, nothing is saved
// and nothing is written for the script. The plan is in docs/BALANCING.md.
inline std::string balance_button() { return "Balancing..."; }
inline std::string balance_heading() { return "Co-op balancing: coming later"; }
inline std::string balance_text() {
    return "The game was made for one player, so it gets easy with two. This page will let the host make it harder again, and choose how. Nothing here works yet: the choices are greyed "
           "out and the game plays as it always has.";
}
inline std::string balance_switch_label() { return "Balance the game for two players (off: the game as it is)"; }
struct BalanceRow { const char* label; const char* choice; const char* note; };
constexpr BalanceRow kBalanceRows[] = {
    {"Enemies:", "Normal", "How much they take and how hard they hit."},
    {"Enemy speed:", "Normal", "How fast they walk and attack."},
    {"Boss fights:", "Normal", "Their health and how hard they hit, apart from the other enemies."},
    {"Items:", "Normal", "How much ammunition and healing there is to find."},
};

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
