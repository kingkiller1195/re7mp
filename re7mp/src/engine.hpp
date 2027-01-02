#pragma once
// The networking engine: reads the local position the Lua script writes, sends it to the
// peer, and publishes the peer's position back. Runs on its own thread. No GUI code here,
// so it is shared by the GUI exe, the CLI, and the tests.
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "biorand_seed.hpp"  // (13.55)
#include "bug_report.hpp"  // (13.66) BugView
#include "creator_pass.hpp"  // (13.133)
#include "rank_card.hpp"
#include "steam_trophies.hpp"  // (13.185)  // (13.129)
#include "recorder.hpp"  // (13.9998)
#include "seed_share.hpp"  // (13.66)
#include "steam_api.hpp"
#include "transport.hpp"
#include "voice_chat.hpp"  // (13.207)
#include "link_log.hpp"  // (13.138)
#include "watchdog.hpp"  // (13.103)

namespace re7mp {

enum class Mode {
    Network,   // talk to a real peer over TCP
    Loopback,  // (10.5: shown as "Ethan's friend") a built-in helper player (reached over real TCP on 127.0.0.1) that walks with you; no network
};

// TCP (UDP was removed in 9.7: nobody used it; players connect over a VPN (Radmin VPN is the recommended one) or a forwarded port), and since 10.10 the
// Steam relay (no port at all: the two players name each other's Steam ID; the lower Steam ID is the host).
enum class Transport {
    TcpHost,    // wait for the other player to connect (the default)
    TcpJoin,    // connect to the other player (who hosts)
    SteamHost,  // (10.10) over Steam's relay, and this player has the lower Steam ID
    SteamJoin,  // (10.10) over Steam's relay, and the other player has the lower Steam ID
};

// (10.5) Orbit is gone: the friend is a helper, it walks with you. (The script's one-state animation tests, "walk", "run" ..., still circle a spot.)
// (10.26) "Beside you" is gone too, and the window no longer picks the mode at all: the script does, with the F5 key in the game (kind 11
// "mode:follow" / "mode:stay", see bot_mode_command). The exe starts the friend following you.
enum class BotMode {
    Follow,      // (9.37; the default since 10.5) the friend walks after you (a walk when close, a run when far) and stops about 2 m away
    Stationary,  // the friend stays put (10.26: told by the script, where it stands now; the old teleport-to-you start is for Config / set_bot_mode / the CLI)
};

struct Config {
    std::filesystem::path data_dir;  // <RE7 folder>/reframework/data
    Mode mode = Mode::Loopback;
    uint16_t listen_port = 27015;  // loopback mode also uses listen_port + 1
    std::string peer_host;         // network mode only
    uint16_t peer_port = 27015;
    std::string name = "Player";  // shown above you on the other player's screen
    Transport transport = Transport::TcpHost;
    uint64_t peer_steam_id = 0;                                       // (10.10) Steam transports: the other player's SteamID64
    bool ip_lobby = false;  // (13.9996) TcpHost / TcpJoin as a lobby for up to 4 (ip_link.hpp): the launcher's Host and Join. false: the link for two (local co-op, the friend, tests)
    std::vector<std::string> ip_allow;  // (13.9996) ip_lobby's host: only these addresses may join; empty = anyone
    bool lobby4 = false;  // (13.24) "4-player lobby (experimental)": a Steam host with no friend entered opens a lobby (the hub) for up to 3 friends
    std::function<std::unique_ptr<ISteamApi>()> steam_api;            // (10.10) makes the Steam interface (the exe: the game's own steam_api64.dll; the tests: a mock)
    BotMode bot_mode = BotMode::Follow;  // loopback mode only
    std::string bot_character;           // (10.5) the character the friend looks like (a key of bot_character_ok(): "ethan", "mia" ...); "" = it says nothing
    float bot_pose_first_s = 4.0f;      // loopback bot blocks, crouches and heals in a 16 s loop starting this many seconds in; < 0 = never
    // Co-op save sharing: saves made while connected are sent to the other player.
    bool save_sync = false;
    // (12.16) false (the default): a save made while connected is only MARKED as a co-op save with the other player on this PC; no file is sent and a file the other
    // tool sends is ignored. true: the old way (the save file travels to the other PC and is re-signed for their Steam account), kept for the tests and as a switch.
    bool share_save_files = false;
    std::filesystem::path save_dir;  // ...\userdata\<id>\418370\remote\win64_save
    // (12.158) the co-op save folder (win64_save_coop) when co-op saves are kept apart: the script is told to use it (re7mp_saveset.json) and the saves made in it are noted
    // with the other player's name. Empty: one shared folder, as before 12.158. `save_dir` stays the single-player folder: it is copied at the start and never written.
    std::filesystem::path coop_dir;
    int save_stable_ms = 2500;       // a save must sit untouched this long before it is sent
    Beat* beat = nullptr;            // (13.103) the watchdog's heartbeat for the engine's loop; it must outlive the engine. nullptr: not watched
    std::string build;               // (13.9998) the script's build this launcher carries, for the first line of a recording
};

struct Status {
    bool running = false;
    bool game_hooked = false;  // the Lua script wrote a position within the last ~1.5 s
    bool peer_active = false;  // a packet from the peer arrived within the last ~3 s
    bool have_local = false;
    bool have_remote = false;
    std::string remote_name;  // empty until the other player's name arrives
    float lx = 0, ly = 0, lz = 0;
    float rx = 0, ry = 0, rz = 0;
    uint64_t sent = 0;
    uint64_t received = 0;
    uint64_t messages_sent = 0;      // reliable messages queued by the game
    uint64_t messages_received = 0;  // reliable messages delivered to the game
    uint64_t saves_sent = 0;
    uint64_t saves_labelled = 0;  // (12.16) saves marked as co-op saves with the other player (nothing sent)
    uint64_t saves_received = 0;
    uint64_t states_sent = 0;      // enemy snapshots sent (TCP only)
    uint64_t states_received = 0;  // enemy snapshots received
    std::string last_save_event;
    uint32_t my_account = 0;    // (9.42) Steam32 id of the account whose save folder is watched (0 = not known)
    uint32_t peer_account = 0;  // (9.42) the other player's, as their re7mp.exe told us (0 = not told yet)
    int foreign_protocol = 0;  // nonzero: packets are arriving from a re7mp.exe with this (different) protocol version
    // (12.116) the lobby: who is here and who hosts (see lobby.hpp)
    bool i_am_host = false;
    std::string lobby_line;      // e.g. "You (host), Sam"
    std::vector<std::string> lobby_rows;  // (12.117) one row per player for the launcher's list: "<name>   Host" / "<name>   Joined"
    bool can_give_host = false;  // I host and the other player's exe can take the role
    std::string give_to;         // their name, for the button
    // (13.24) the lobby for up to 4, and Kick (for everyone)
    std::vector<uint64_t> lobby_who;  // (13.88) the same order as lobby_rows: each player's Steam ID, for their picture; 0 over TCP
    std::vector<uint64_t> lobby_voice;  // (13.208) the same order: who it is for the voice chat, by IP address too
    std::vector<ShownCard> lobby_cards;  // (13.129) the same order as lobby_rows: each player's rank card; have = false: an older launcher
    std::vector<ShownProfile> lobby_profiles;  // (13.143) the same order: every achievement, for the player's own page; have = false: an older launcher
    std::vector<int> lobby_minutes;            // ... and the minutes on RE7, -1 = not known
    std::vector<Trophies> lobby_trophies;      // (13.185) the same order: RE7's achievements on Steam
    std::vector<std::string> lobby_passes;  // (13.133) the same order: the creator's pass as it came, NOT checked yet (pass_good with lobby_who); "" = none
    std::vector<uint64_t> lobby_ids;  // the same order as lobby_rows; 0 = not kickable (you, the host, or this exe is not the host)
    uint64_t host_steam_id = 0;       // the host's Steam ID (0 over TCP or before anybody answered): the window shows it in the Steam ID box of a joiner
    bool kicked = false;              // the host removed this player (the link stopped)
    bool lobby_open = false;          // this exe hosts a lobby for up to 4
    std::string seed_text;            // (13.55) what to say about the players' BioRand seeds, one line a player ("" = nobody has one)
    bool seed_clash = false;          // (13.55) ... and one of them is clearly not the same as yours
    SeedGetView seed_get;             // (13.66) a joiner: what the host offers, and how far it is
    std::string seed_host;            // ... the host's name; "" = this PC hosts
    bool seed_host_none = false;      // ... the host has no seed and this PC has one
    std::string seed_send_text;       // (13.66) the host: who has it, who is getting it, who has not answered; one line a player
    bool seed_sending = false;        // ... something is on its way
    BugView bug_in, bug_out;          // (13.66) the files of a bug report: theirs coming here, ours going there
    struct SeedRow { std::string text; int percent = -1; bool moving = false; };
    std::vector<SeedRow> seed_rows;   // ... the same lines for the bars: percent only while it is on its way (-1: a line without a bar); moving: at work, end not known
};

class Engine {
public:
    Engine() = default;
    ~Engine();
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    // Opens the sockets and starts the worker thread. On failure returns false and fills err.
    bool start(const Config& cfg, std::string& err);
    void stop();
    bool running() const { return running_.load(); }

    // Changes the name sent to the other player (works while running).
    void set_name(const std::string& name);

    // Loopback bot controls (work while running).
    void set_bot_mode(BotMode mode);
    void set_bot_character(const std::string& key);  // (10.5) what the friend looks like; "", "auto" or "none" = it says nothing again
    void teleport_bot_here();  // stationary bot: move it to where you are now
    void set_seed(const SeedNote& n) {  // (13.55) this PC's BioRand seed, told to the other launchers (works while running and before start)
        std::lock_guard<std::mutex> g(mu_);
        seed_note_ = n;
    }
    void set_hours(int minutes) {  // (13.88) this player's minutes on RE7 (-1 = not known: nothing is told), for the lobby rows of everyone
        std::lock_guard<std::mutex> g(mu_);
        my_minutes_ = minutes;
    }
    void set_trophies(const Trophies& t) { std::lock_guard<std::mutex> g(mu_); my_trophies_ = t; }  // (13.185) this player's achievements of RE7 on Steam
    void set_card(const ShownCard& c) {  // (13.129) this player's rank card and cassette, for the lobby rows of everyone (works while running and before start)
        std::lock_guard<std::mutex> g(mu_);
        my_card_ = c;
    }
    void set_profile(const ShownProfile& p) {  // (13.143)
        std::lock_guard<std::mutex> g(mu_);
        my_profile_ = p;
    }
    void set_pass(const std::string& pass) {  // (13.133) "" = none
        std::lock_guard<std::mutex> g(mu_);
        my_pass_ = pass;
    }
    // (13.130) the witness mark (rank_card.hpp): what I would like to have confirmed, what I saw end myself, and what somebody confirmed since the last call
    void set_witness(const std::vector<std::string>& ask, const std::vector<std::string>& can) {
        std::lock_guard<std::mutex> g(mu_);
        wit_ask_ = ask, wit_can_ = can;
    }
    void set_title_tapes(const std::string& id) { std::lock_guard<std::mutex> g(mu_); title_tapes_ = id; }  // (13.185) which re7mp_tapes.json the game should show
    std::vector<std::string> drain_witnessed() { std::lock_guard<std::mutex> g(mu_); std::vector<std::string> o; o.swap(wit_got_); return o; }
    // (13.66) The host's seed for the others (seed_share.hpp). Null: nothing to give (any more).
    void set_seed_offer(std::shared_ptr<const SeedOffer> o) {
        std::lock_guard<std::mutex> g(mu_);
        seed_offer_ = std::move(o);
        seed_offer_new_ = true;
    }
    void seed_send_stop() { seed_send_stop_ = true; }
    void seed_get(const SeedOffer& shown, const std::filesystem::path& parent, const SeedGetHooks& hooks = {}) {  // the click: for the very list that was shown (its text, not its short id)
        std::lock_guard<std::mutex> g(mu_);
        seed_get_offer_ = seed_offer_text(shown);
        seed_get_dir_ = parent;
        seed_get_hooks_ = hooks;
    }
    void seed_get_doing(SeedDoing d, const std::string& why = "") {  // Cancelled, or what the window does with it after it arrived
        std::lock_guard<std::mutex> g(mu_);
        seed_doing_.emplace_back(d, why);
    }
    void give_host() { give_host_req_ = true; }  // (12.116) hand the host role to the other player (only the host can)
    void kick(uint64_t id) {  // (13.24) the host removes a player (any lobby, two players too)
        std::lock_guard<std::mutex> g(mu_);
        kick_req_.push_back(id);
    }
    // (12.118) bug reports: tell the other player's launcher that a report was filed (it makes its own zip with the same id); and the ones they filed
    void send_bug_note(const std::string& msg) { std::lock_guard<std::mutex> g(mu_); bug_out_.push_back(msg); std::string note; parse_bug_message(msg, bug_asked_, note); }
    std::vector<std::string> drain_bug_notes() { std::lock_guard<std::mutex> g(mu_); std::vector<std::string> o; o.swap(bug_in_); return o; }
    // (12.119) the files of a bug report, sent to the launcher that filed it (they go into its zip); and the ones that came from the other player
    struct BugFile { std::string id, name, data; };
    void send_bug_files(const std::string& id, const std::vector<std::pair<std::string, std::string>>& files) {
        std::lock_guard<std::mutex> g(mu_);
        int n = 0;
        uint64_t bytes = 0;
        for (const auto& f : files) {
            bug_files_out_.push_back({id, f.first, f.second});
            ++n;
            bytes += f.second.size();
        }
        bug_counts_.push_back({id, n, bytes});  // (13.66)
    }
    std::vector<BugFile> drain_bug_files() { std::lock_guard<std::mutex> g(mu_); std::vector<BugFile> o; o.swap(bug_files_in_); return o; }

    // (13.9998) the black box (recorder.hpp): the last 10 minutes of this session, also after Stop and until the next start. As it is: whoever writes it to a file cleans it first (ReportCleaner)
    std::string recording_text() const { return rec_.box_text(); }

    // (13.207) proximity voice chat (voice_chat.hpp): a packed piece from this player's microphone goes out; the others' come in, with the places of everyone
    struct VoiceIn { uint64_t who = 0; uint16_t seq = 0; std::vector<uint8_t> sound; };
    struct VoiceWho { uint64_t id = 0; std::string name; VoicePlace at; };
    struct VoiceRoom { uint64_t self = 0; VoicePlace me; std::vector<VoiceWho> others; };
    void voice_listen(bool on) { voice_on_ = on; }  // off: what comes is not kept (the host passes it on all the same)
    void send_voice(std::vector<uint8_t> sound) {
        std::lock_guard<std::mutex> g(voice_mu_);
        if (voice_out_.size() < 64) voice_out_.push_back(std::move(sound));
    }
    std::vector<VoiceIn> drain_voice() { std::lock_guard<std::mutex> g(voice_mu_); std::vector<VoiceIn> o; o.swap(voice_in_); return o; }
    VoiceRoom voice_room() const { std::lock_guard<std::mutex> g(voice_mu_); return voice_room_; }

    Status status() const;
    std::vector<std::string> drain_log();  // returns and clears pending log lines

private:
    void run();
    void log(const std::string& msg);

    Config cfg_;
    std::unique_ptr<ITransport> net_;
    std::unique_ptr<ITransport> fake_;  // loopback mode only: the simulated Player 2
    std::thread thread_;
    std::atomic<bool> stop_{false};
    std::atomic<bool> running_{false};
    std::atomic<bool> name_dirty_{true};
    std::atomic<int> bot_mode_{0};
    std::atomic<uint32_t> bot_char_ver_{0};  // (10.5) goes up each time the window picks the friend's look
    std::string bot_char_want_;              // (guarded by mu_)
    std::atomic<bool> bot_teleport_{false};
    std::atomic<bool> give_host_req_{false};  // (12.116)
    uint64_t lobby_self_ = 0, lobby_peer_ = 0; // (12.116) ids in the lobby: Steam IDs, or 1 / 2 over TCP
    class SteamTransport* steam_ = nullptr;  // (13.24) net_ when it is the Steam link (the hub's extra calls)
    class TcpTransport* tcp_ = nullptr;      // (13.24) net_ when it is a TCP link (Kick)
    std::vector<uint64_t> kick_req_;         // (13.24) under mu_
    std::string name_;
    mutable std::mutex voice_mu_;            // (13.207) its own: the loudspeaker asks 50 times a second
    std::atomic<bool> voice_on_{false};
    std::vector<std::vector<uint8_t>> voice_out_;
    std::vector<VoiceIn> voice_in_;
    VoiceRoom voice_room_;
    mutable std::mutex mu_;
    Status status_;
    std::vector<std::string> log_;
    std::vector<std::string> bug_out_, bug_in_;  // (12.118, guarded by mu_)
    struct BugCount { std::string id; int files; uint64_t bytes; };
    std::vector<BugCount> bug_counts_;  // (13.66, guarded by mu_) reports whose files were handed over: said to the other launcher before the first of them
    std::string bug_asked_;  // the id of a report that was filed here just now
    std::vector<BugFile> bug_files_out_, bug_files_in_;  // (12.119, guarded by mu_)
    std::shared_ptr<const SeedOffer> seed_offer_;  // (13.66, guarded by mu_, as the next five)
    bool seed_offer_new_ = false;
    std::string seed_get_offer_;
    std::filesystem::path seed_get_dir_;
    SeedGetHooks seed_get_hooks_;
    std::vector<std::pair<SeedDoing, std::string>> seed_doing_;
    std::atomic<bool> seed_send_stop_{false};
    int my_minutes_ = -1;  // (13.88, guarded by mu_)
    Trophies my_trophies_;  // (13.185, guarded by mu_)
    ShownProfile my_profile_;  // (13.143, guarded by mu_)
    ShownCard my_card_;    // (13.129, guarded by mu_)
    std::string my_pass_;  // (13.133, guarded by mu_)
    std::string title_tapes_;  // (13.185, guarded by mu_)
    std::vector<std::string> wit_ask_, wit_can_, wit_got_;  // (13.130, guarded by mu_)
    Recorder rec_;  // (13.9998) has its own lock
    SeedNote seed_note_;  // (13.55, guarded by mu_) state "" = the window has not looked yet: nothing is sent
};

}  // namespace re7mp
