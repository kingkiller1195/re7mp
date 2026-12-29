// (13.136, 29 Dec 2026, the owner: "every time the hook stops or someone closes down the game, it checks the github for an update so you are always up to date, a warning while making a bug report
// to say you are not on the most recent version would be good too") WHEN TO LOOK FOR AN UPDATE AND WHAT TO SAY ABOUT IT. Only the deciding is here (no window, no network), so it can be tested.
#pragma once
#include <cstdint>
#include <string>

namespace re7mp {

class UpdateAsk {
public:
    static constexpr int64_t kSoonMs = 3000;   // after the end: the log and the saves of the session come first
    static constexpr int64_t kGapMs = 60000;   // a session that stops and a game that closes are one look, not two (GitHub allows 60 an hour)

    // Called all the time. session: the launcher's session is on; game: RE7 is running. True = look for an update now.
    bool look(bool session, bool game, int64_t now) {
        if ((session_ && !session) || (game_ && !game)) due_ = now + kSoonMs;
        session_ = session;
        game_ = game;
        if (due_ < 0 || now < due_) return false;
        if (last_ >= 0 && now - last_ < kGapMs) { due_ = last_ + kGapMs; return false; }
        due_ = -1;
        last_ = now;
        return true;
    }

    // An update called `name` is there ("" = none). True = ask the player now: once for each version, and never while a session or the game is running.
    bool ask(const std::string& name, bool session, bool game) {
        if (name.empty() || session || game || name == asked_) return false;
        asked_ = name;
        return true;
    }

private:
    bool session_ = false, game_ = false;
    int64_t due_ = -1, last_ = -1;
    std::string asked_;
};

// What a bug report says about the version, in its window and in its first lines.
struct VersionWord {
    std::string text;
    bool old = false;  // there is a newer one: in red
};
inline VersionWord version_word(bool known, bool looking, const std::string& newest, const std::string& mine) {
    if (!newest.empty())
        return {"You are NOT on the newest version: you have " + mine + ", the newest is " + newest + ". Your problem may be fixed already. You can still make the report.", true};
    if (looking) return {"Looking whether there is a newer version than yours (" + mine + ")...", false};
    if (known) return {"You are on the newest version (" + mine + ").", false};
    return {"Not known whether there is a newer version than yours (" + mine + ").", false};
}

}  // namespace re7mp
