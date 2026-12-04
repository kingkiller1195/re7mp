#pragma once
// (12.31, 16:33) TWO SMALL CHOICES OF THE WINDOW, without the window, so they are tested (tests/core_tests.cpp, test_start_options):
//
//   * Start also RUNS RESIDENT EVIL 7 THROUGH STEAM ("make the start button run the game on steam"). It asks Steam's own address (steam://rungameid/418370), so the game
//     starts the way a click in Steam starts it (the player's launch options and Steam's overlay are kept). It does nothing when RE7 is already running, and the
//     player can switch it off with launch_game=0 under [re7mp] in re7mp.ini (it is written there so it can be found). Nothing here starts a game by its file.
//   * The window OPENS IN MULTIPLAYER MODE ("Multiplayer should be the default ticked"). The choice is the key play_mode (network | friend). The old key "mode" is not read:
//     every earlier exe wrote mode=loopback for a player who never touched it, so reading it would have kept them on Ethan's friend.
#include <cctype>
#include <string>

namespace re7mp {

constexpr int kRe7SteamAppId = 418370;  // Resident Evil 7 biohazard (the save folder userdata\<id>\418370 is the same number)

inline std::string steam_run_url(int app_id) { return "steam://rungameid/" + std::to_string(app_id); }

namespace detail {
inline std::string trimmed_lower(const std::string& v) {
    std::string s;
    for (const char c : v) {
        if (!std::isspace(static_cast<unsigned char>(c))) s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}
}  // namespace detail

// What the ini says. It is ON unless it says no ("0", "false", "no", "off", any case).
inline bool launch_wanted(const std::string& v) {
    const std::string s = detail::trimmed_lower(v);
    return !(s == "0" || s == "false" || s == "no" || s == "off");
}

enum class LaunchStep { Launch, TurnedOff, AlreadyRunning };

inline LaunchStep decide_launch(bool wanted, bool game_running) {
    if (!wanted) return LaunchStep::TurnedOff;
    return game_running ? LaunchStep::AlreadyRunning : LaunchStep::Launch;
}

// The line for the log: what was decided, in words for players.
inline std::string launch_log_line(LaunchStep s) {
    switch (s) {
        case LaunchStep::Launch: return "Asking Steam to start Resident Evil 7...";
        case LaunchStep::AlreadyRunning: return "Resident Evil 7 is already running: not starting it again.";
        case LaunchStep::TurnedOff: return "Not starting the game (launch_game=0 in re7mp.ini): start Resident Evil 7 yourself.";
    }
    return "";
}
inline std::string launch_failed_line() {
    return "Could not ask Steam to start the game. Start Resident Evil 7 from Steam yourself; the co-op link is already running.";
}

// play_mode in re7mp.ini: "network" (Multiplayer) or "friend" (Ethan's friend). Anything else, or nothing, is Multiplayer.
inline bool play_mode_is_network(const std::string& v) {
    const std::string s = detail::trimmed_lower(v);
    return !(s == "friend" || s == "loopback" || s == "ethan" || s == "bot");
}
inline const char* play_mode_ini_value(bool network) { return network ? "network" : "friend"; }

}  // namespace re7mp
