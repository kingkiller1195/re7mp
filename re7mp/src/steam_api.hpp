// (10.10) STEAM: the small interface the Steam relay transport talks to, and the pure helpers around Steam IDs.
//
// How the other mod (Molded Together, plugins/source/CoopNet.cs) does it: its plugin runs INSIDE the game, so it only asks the game's own, already
// initialised steam_api64.dll for the interfaces and sends with ISteamNetworkingMessages: no connect step, the peer is addressed by its SteamID64, Valve's
// relay (or a direct P2P path) carries it, nobody forwards a port. Reliable messages (flag 8) are retransmitted and kept in order; AutoRestartBrokenSession
// (32) revives a broken session; NoNagle (1) sends at once. The receiving side has to ACCEPT the session (AcceptSessionWithUser): the other mod does that in
// advance for the one friend whose SteamID it was given. The relay is ready when GetRelayNetworkStatus says 100 (InitRelayNetworkAccess starts it).
//
// re7mp.exe is a separate process, so the exe must initialise Steam itself (SteamAPI_Init, with the app id 418370 in the environment) and keep
// SteamAPI_RunCallbacks going. Whether a second process can do that while RE7 runs is not documented by Valve; the exe says what happened in its log
// ("Steam: ..." lines), and falls back to the direct TCP connection, which is still there.
//
// (10.13) What the link did when it said "ready (100)" and nothing came: the log now carries the session's own state (Steam's
// ESteamNetworkingConnectionState and its end reason), a hello from each side so the session starts without the game running, and the
// Steam app id the exe uses (480 by default: a second process that calls itself Resident Evil 7 shares that app's pipe with the game, and Steam
// may hand the other player's session request to the game, which ignores it). See steam_dyn_win.cpp.
//
// ISteamApi is what the transport needs, nothing more. steam_dyn_win.cpp implements it with LoadLibrary on the game's own steam_api64.dll; the tests
// use a mock that behaves like Steam (a session must be accepted before its messages arrive).
#pragma once
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

#include "invite.hpp"

namespace re7mp {

constexpr uint64_t kSteamId64Base = 76561197960265728ULL;  // SteamID64 = this + the 32-bit account id (a normal player's account)

inline uint64_t steam64_from_account(uint32_t account) { return account == 0 ? 0 : kSteamId64Base + account; }
inline uint32_t account_from_steam64(uint64_t id) {
    return (id >= kSteamIdIndividualMin && id <= kSteamIdIndividualMax) ? static_cast<uint32_t>(id - kSteamId64Base) : 0;
}

struct SteamFriendInfo {
    uint64_t id = 0;
    std::string name;
    bool online = false;
    bool in_re7 = false;  // Steam says this friend is playing Resident Evil 7 (app 418370) right now
    int state = 0;        // (12.120) EPersonaState: 0 offline, 1 online, 2 busy, 3 away, 4 snooze, 5 looking to trade, 6 looking to play
    int avatar_w = 0, avatar_h = 0;
    std::vector<uint8_t> avatar_rgba;  // (12.120) the friend's medium (64 x 64) Steam avatar, RGBA; empty when Steam has not loaded it
};

struct SteamMessage {
    uint64_t from = 0;
    std::vector<uint8_t> data;
};

// What Steam says about the session with one user (ISteamNetworkingMessages::GetSessionConnectionInfo).
struct SteamSessionInfo {
    bool known = false;       // false: the call is not available (an old steam_api64.dll) or Steam gave no answer
    int state = 0;            // 0 no session, 1 connecting, 2 finding a route, 3 connected, 4 closed by the other side, 5 problem detected here
    int end_reason = 0;       // ESteamNetConnectionEnd (1000s = local, 2000s = remote, 4000s = misc)
    std::string end_debug;    // Steam's own words for it
    uint32_t pop_remote = 0;  // the other side's relay data centre, 4 letters packed in an int ('fra', 'ams' ...); 0 = unknown
    uint32_t pop_relay = 0;   // the relay carrying the session; 0 = a direct path (or not yet)
};

inline const char* session_state_words(int s) {
    switch (s) {
        case 0: return "no session yet";
        case 1: return "connecting (waiting for the other side to answer)";
        case 2: return "finding a route";
        case 3: return "connected";
        case 4: return "closed by the other side";
        case 5: return "failed here";
        default: return "unknown state";
    }
}

// A relay data centre id is up to four letters packed into an int ("fra" = 0x667261).
inline std::string pop_text(uint32_t pop) {
    std::string t;
    for (int shift = 24; shift >= 0; shift -= 8) {
        const char c = static_cast<char>((pop >> shift) & 0xFF);
        if (c >= 'a' && c <= 'z') t += c;
        else if (c >= 'A' && c <= 'Z') t += c;
        else if (c >= '0' && c <= '9') t += c;
    }
    return t;
}

class ISteamApi {
public:
    virtual ~ISteamApi() = default;

    // Loads Steam's library and gets the interfaces; starts the relay network. false (with the reason in err) when that cannot be done.
    virtual bool init(std::string& err) = 0;
    // Has to be called often (Steam's relay and sessions make no progress without it).
    virtual void run_callbacks() = 0;
    virtual uint64_t self_id() = 0;
    virtual std::string self_name() = 0;
    // ESteamNetworkingAvailability: 100 = ready, 3 = attempting, 0 = not started yet, below 0 = failed.
    virtual int relay_status() = 0;
    // The friends this account has (regular friends), online ones first.
    virtual std::vector<SteamFriendInfo> friends() = 0;
    // Agrees to talk to this user (their messages are delivered only after this).
    virtual bool accept_session(uint64_t peer) = 0;
    // Sends one message to the user (any size up to 512 KB). Returns Steam's EResult: 1 = OK.
    virtual int send(uint64_t peer, const void* data, size_t len, bool reliable) = 0;
    // Takes what arrived since the last call (at most max messages).
    virtual void receive(std::vector<SteamMessage>& out, int max) = 0;
    // (10.13) The state of the session with this user, for the log. (known = false when Steam cannot say.)
    virtual SteamSessionInfo session_info(uint64_t peer) {
        (void)peer;
        return SteamSessionInfo{};
    }
    // (10.13) Ends the session with this user when the link is stopped (so the next Start begins a clean one).
    virtual void close_session(uint64_t peer) { (void)peer; }
    // (10.13) Which Steam app this process is running as, in words for the log ("app id 480 (Spacewar)").
    virtual std::string app_text() { return std::string(); }

    // (12.35) STEAM'S OWN INVITES. Rich presence is what the friends list shows about a player: the "status" text, and a "connect" line that makes Steam's
    // "Join Game" button (and "Invite to Game" in the overlay) appear. An empty value clears that key. false when this steam_api64.dll has no such call.
    virtual bool set_rich_presence(const std::string& key, const std::string& value) {
        (void)key;
        (void)value;
        return false;
    }
    virtual void clear_rich_presence() {}
    // (12.120) Steam's game invite: it appears in the friend's Steam chat; accepting it hands `connect` to their program (take_join_request). false when it cannot be sent.
    virtual bool invite_to_game(uint64_t friend_id, const std::string& connect) {
        (void)friend_id;
        (void)connect;
        return false;
    }
    // (12.35) A friend used "Join Game" (or accepted an invite) and Steam handed this program their connect line (Steam's GameRichPresenceJoinRequested_t, 337).
    // Arrives while run_callbacks() runs. false when nothing is waiting.
    virtual bool take_join_request(uint64_t& friend_id, std::string& connect) {
        (void)friend_id;
        (void)connect;
        return false;
    }

    // (13.9996) The lobby over an IP address (ip_link.hpp) stands here too. It writes its own log lines (take_note); the transport's talk of Steam and Steam IDs is left out.
    virtual bool ip_link() const { return false; }
    virtual uint32_t links(uint64_t) const { return 0; }  // (13.110) how often this player's connection has been made, where the link itself knows (IpLink)
    virtual bool take_note(std::string& line) {
        (void)line;
        return false;
    }
    virtual void block(uint64_t peer) { (void)peer; }  // Kick: this player's connection is closed and refused from now on
    virtual size_t queued() const { return 0; }        // bytes taken by send() that still wait here (ITransport::queued)
};

// A Steam ID as people write it: the 17-digit SteamID64, a profile address (steamcommunity.com/profiles/<id>), an invite line (re7mp1;s=...), or the
// short account number a Steam log shows (up to 10 digits). `why` says what was wrong. 0 in `out` is never returned on success.
inline bool parse_steam_id_text(const std::string& text, uint64_t& out, std::string* why = nullptr) {
    auto fail = [&](const char* w) {
        if (why) *why = w;
        return false;
    };
    size_t b = 0, e = text.size();
    while (b < e && (text[b] == ' ' || text[b] == '\t' || text[b] == '\r' || text[b] == '\n')) ++b;
    while (e > b && (text[e - 1] == ' ' || text[e - 1] == '\t' || text[e - 1] == '\r' || text[e - 1] == '\n')) --e;
    const std::string t = text.substr(b, e - b);
    if (t.empty()) return fail("empty");
    if (t.compare(0, 6, "re7mp1") == 0) {
        Invite inv;
        std::string w;
        if (!parse_invite(t, inv, &w)) return fail("that is not a good invite line");
        if (!inv.has_steam()) return fail("that invite line has no Steam ID (it is a direct-connection invite)");
        out = inv.steam_id;
        return true;
    }
    std::string digits;
    const size_t p = t.find("/profiles/");
    if (p != std::string::npos) {
        for (size_t i = p + 10; i < t.size() && t[i] >= '0' && t[i] <= '9'; ++i) digits += t[i];
    } else {
        for (char c : t) {
            if (c < '0' || c > '9') return fail("a Steam ID is only digits (17 of them), or paste the invite line");
            digits += c;
        }
    }
    if (digits.empty() || digits.size() > 20) return fail("that is not a Steam ID");
    uint64_t v = 0;
    for (char c : digits) v = v * 10 + static_cast<uint64_t>(c - '0');
    if (v >= 1 && v <= 0xFFFFFFFFULL && digits.size() <= 10) v = steam64_from_account(static_cast<uint32_t>(v));  // a short account number
    if (v < kSteamIdIndividualMin || v > kSteamIdIndividualMax) return fail("that is not a player's Steam ID (it starts with 7656119...)");
    out = v;
    return true;
}

// Both players know each other's Steam ID, so both can work out who hosts without asking: the lower Steam ID hosts (the other mod's rule).
inline bool steam_i_host(uint64_t mine, uint64_t theirs) { return mine < theirs; }

// The player name Steam shows for an account, read from Steam's config\loginusers.vdf ("AccountName" and "PersonaName" under the SteamID64). "" when
// the file has no such account. Pure text work: the file is read by the caller.
// (12.35) allow_login_name = false: only the PersonaName (what friends see). The login name (AccountName) is what you type to sign in to Steam: it is a fallback for
// a log line, never something to put in a name box another player reads.
inline std::string parse_loginusers_persona(const std::string& vdf, uint64_t steam64, bool allow_login_name = true) {
    const std::string key = "\"" + std::to_string(steam64) + "\"";
    size_t p = vdf.find(key);
    if (p == std::string::npos) return std::string();
    const size_t open = vdf.find('{', p);
    if (open == std::string::npos) return std::string();
    const size_t close = vdf.find('}', open);
    const std::string block = vdf.substr(open, close == std::string::npos ? std::string::npos : close - open);
    for (const char* field : {"\"PersonaName\"", "\"AccountName\""}) {
        if (!allow_login_name && std::string(field) == "\"AccountName\"") continue;
        const size_t f = block.find(field);
        if (f == std::string::npos) continue;
        const size_t q1 = block.find('"', f + std::string(field).size());
        if (q1 == std::string::npos) continue;
        const size_t q2 = block.find('"', q1 + 1);
        if (q2 == std::string::npos || q2 == q1 + 1) continue;
        std::string v = block.substr(q1 + 1, q2 - q1 - 1);
        if (v.size() > 32) v.resize(32);
        return v;
    }
    return std::string();
}

// (12.35) The account Steam signed in last (the entry marked "MostRecent" "1"), for when Steam is not running and the registry names nobody. 0 when none.
// (12.53, 4 Dec: on Linux the launcher said "Steam is running but not signed in") The account Steam is signed in as RIGHT NOW, from Linux Steam's own ~/.steam/registry.vdf
// ("Registry" > "HKCU" > "Software" > "Valve" > "Steam" > "ActiveProcess" > "ActiveUser" "<32-bit account id>"). On Windows the same value is a registry key; under Proton / Wine that
// key is empty (Linux Steam does not write into the prefix's registry), which is why the launcher thought nobody was signed in. 0 = not found, or nobody is signed in.
// (12.68) one number from registry.vdf's ActiveProcess block ("activeuser", "pid"); key in lower case. 0 = not there or not a 32-bit number.
inline uint32_t registry_vdf_active_number(const std::string& vdf, const std::string& key_lower) {
    auto lower = [](std::string t) { for (auto& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return t; };
    const std::string low = lower(vdf);
    const size_t ap = low.find("\"activeprocess\"");
    if (ap == std::string::npos) return 0;
    const size_t open = low.find('{', ap);
    if (open == std::string::npos) return 0;
    const size_t close = low.find('}', open);
    const std::string quoted = "\"" + key_lower + "\"";
    const size_t k = low.find(quoted, open);
    if (k == std::string::npos || (close != std::string::npos && k > close)) return 0;
    const size_t q1 = low.find('"', k + quoted.size());
    if (q1 == std::string::npos) return 0;
    const size_t q2 = low.find('"', q1 + 1);
    if (q2 == std::string::npos) return 0;
    const std::string v = vdf.substr(q1 + 1, q2 - q1 - 1);
    if (v.empty() || v.size() > 10 || v.find_first_not_of("0123456789") != std::string::npos) return 0;
    const unsigned long long n = std::stoull(v);
    return n > 0xFFFFFFFFULL ? 0 : static_cast<uint32_t>(n);
}
inline uint32_t parse_registry_vdf_active_user(const std::string& vdf) { return registry_vdf_active_number(vdf, "activeuser"); }
inline uint32_t parse_registry_vdf_active_pid(const std::string& vdf) { return registry_vdf_active_number(vdf, "pid"); }

// (13.88) The minutes this account has played `app`, from Steam's own userdata\\<account>\\config\\localconfig.vdf ("<app>" { ... "Playtime" "<minutes>" ... }); -1 = not in the file.
// The app's number is in that file several times (tickets, settings): only a block that has "Playtime" itself counts. Nothing else of the file is kept.
inline int parse_app_playtime(const std::string& vdf, int app) {
    const std::string head = "\"" + std::to_string(app) + "\"";
    for (size_t at = vdf.find(head); at != std::string::npos; at = vdf.find(head, at + 1)) {
        size_t i = at + head.size();
        while (i < vdf.size() && (vdf[i] == ' ' || vdf[i] == '\t' || vdf[i] == '\r' || vdf[i] == '\n')) ++i;
        if (i >= vdf.size() || vdf[i] != '{') continue;
        int depth = 0;
        bool is_key = true;
        std::string key;
        for (; i < vdf.size(); ++i) {
            const char c = vdf[i];
            if (c == '{') { ++depth; is_key = true; }
            else if (c == '}') { is_key = true; if (--depth == 0) break; }
            else if (c == '"') {
                std::string word;
                for (++i; i < vdf.size() && vdf[i] != '"'; ++i) {
                    if (vdf[i] == '\\' && i + 1 < vdf.size()) ++i;
                    word += vdf[i];
                }
                if (is_key) {
                    key = word;
                    for (auto& ch : key) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                } else if (depth == 1 && key == "playtime") {
                    if (word.empty() || word.size() > 8 || word.find_first_not_of("0123456789") != std::string::npos) return -1;
                    return std::stoi(word);
                }
                is_key = !is_key;
            }
        }
    }
    return -1;
}

inline uint64_t parse_loginusers_most_recent(const std::string& vdf) {
    // (12.72, 7 Dec SteamOS log: "registry.vdf has no ActiveUser, no SteamUser; Steam started this program") newer Steam writes "mostrecent" in lower case: case is ignored now,
    // and when no entry is marked, the first account is taken (Steam is known to be running when this is asked).
    uint64_t first = 0;
    size_t pos = 0;
    while (pos < vdf.size()) {
        const size_t q1 = vdf.find('"', pos);
        if (q1 == std::string::npos) break;
        const size_t q2 = vdf.find('"', q1 + 1);
        if (q2 == std::string::npos) break;
        pos = q2 + 1;
        const std::string key = vdf.substr(q1 + 1, q2 - q1 - 1);
        if (key.size() != 17 || key.find_first_not_of("0123456789") != std::string::npos) continue;  // an account entry is a 17-digit SteamID64
        size_t i = pos;
        while (i < vdf.size() && (vdf[i] == ' ' || vdf[i] == '\t' || vdf[i] == '\r' || vdf[i] == '\n')) ++i;
        if (i >= vdf.size() || vdf[i] != '{') continue;
        const size_t close = vdf.find('}', i);
        std::string block = vdf.substr(i, close == std::string::npos ? std::string::npos : close - i);
        for (auto& ch : block) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        pos = close == std::string::npos ? vdf.size() : close + 1;
        if (first == 0) {
            uint64_t v0 = 0;
            for (char c : key) v0 = v0 * 10 + static_cast<uint64_t>(c - '0');
            if (v0 >= kSteamIdIndividualMin && v0 <= kSteamIdIndividualMax) first = v0;
        }
        const size_t f = block.find("\"mostrecent\"");
        if (f == std::string::npos) continue;
        const size_t a = block.find('"', f + 12);
        const size_t b = a == std::string::npos ? a : block.find('"', a + 1);
        if (a == std::string::npos || b == std::string::npos) continue;
        if (block.substr(a + 1, b - a - 1) != "1") continue;
        uint64_t v = 0;
        for (char c : key) v = v * 10 + static_cast<uint64_t>(c - '0');
        if (v >= kSteamIdIndividualMin && v <= kSteamIdIndividualMax) return v;
    }
    return first;
}

// (12.68, 6 Dec: "Steam does not seem to be running" on SteamOS, the game running in Proton) the SteamID64 of the loginusers.vdf entry whose "AccountName" is
// `login` (the login name Steam hands every program it starts, as SteamUser). Case does not matter. 0 = no such entry.
inline uint64_t parse_loginusers_by_login(const std::string& vdf, const std::string& login) {
    auto lower = [](std::string t) { for (auto& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return t; };
    const std::string want = lower(login);
    if (want.empty()) return 0;
    size_t pos = 0;
    while (pos < vdf.size()) {
        const size_t q1 = vdf.find('"', pos);
        if (q1 == std::string::npos) break;
        const size_t q2 = vdf.find('"', q1 + 1);
        if (q2 == std::string::npos) break;
        pos = q2 + 1;
        const std::string key = vdf.substr(q1 + 1, q2 - q1 - 1);
        if (key.size() != 17 || key.find_first_not_of("0123456789") != std::string::npos) continue;
        size_t i = pos;
        while (i < vdf.size() && (vdf[i] == ' ' || vdf[i] == '\t' || vdf[i] == '\r' || vdf[i] == '\n')) ++i;
        if (i >= vdf.size() || vdf[i] != '{') continue;
        const size_t close = vdf.find('}', i);
        const std::string block = vdf.substr(i, close == std::string::npos ? std::string::npos : close - i);
        pos = close == std::string::npos ? vdf.size() : close + 1;
        const std::string low = lower(block);
        const size_t f = low.find("\"accountname\"");
        if (f == std::string::npos) continue;
        const size_t a = block.find('"', f + 13);
        const size_t b = a == std::string::npos ? a : block.find('"', a + 1);
        if (a == std::string::npos || b == std::string::npos) continue;
        if (lower(block.substr(a + 1, b - a - 1)) != want) continue;
        uint64_t v = 0;
        for (char c : key) v = v * 10 + static_cast<uint64_t>(c - '0');
        if (v >= kSteamIdIndividualMin && v <= kSteamIdIndividualMax) return v;
    }
    return 0;
}

// (12.68) Who is signed in to Steam, from every source there is, best first. Windows Steam writes the registry; Linux Steam writes ~/.steam/registry.vdf, but
// on SteamOS with the game in Proton neither had the account (the owner's 6 Dec screenshot), although Steam was plainly running. Steam hands every program it
// starts its login name (SteamUser), and loginusers.vdf says which account that is; failing that, while Steam is running, the account it marks "MostRecent"
// is the one signed in. Steam not running and no registry value: 0, as before. `how` says which source answered (for the log).
struct SignedInAccount {
    uint32_t account = 0;
    std::string how;
};
inline SignedInAccount pick_signed_in_account(uint32_t from_registry, const std::string& steam_user, bool steam_running, const std::string& loginusers_vdf) {
    SignedInAccount r;
    if (from_registry != 0) { r.account = from_registry; r.how = "Steam's registry"; return r; }
    if (const uint64_t id = parse_loginusers_by_login(loginusers_vdf, steam_user); id != 0) {
        r.account = static_cast<uint32_t>(id & 0xFFFFFFFFULL);
        r.how = "the login name Steam gave this program (SteamUser) and loginusers.vdf";
        return r;
    }
    if (steam_running) {
        if (const uint64_t id = parse_loginusers_most_recent(loginusers_vdf); id != 0) {
            r.account = static_cast<uint32_t>(id & 0xFFFFFFFFULL);
            r.how = "Steam is running and loginusers.vdf marks this account as the most recent";
            return r;
        }
    }
    return r;
}

}  // namespace re7mp
