#include "engine.hpp"
#include "title_cards.hpp"  // (13.182)
#include "lobby.hpp"
#include "bug_report.hpp"
#include "player_name.hpp"
#include "ip_link.hpp"  // (13.9996)
#include "steam_transport.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <deque>
#include <map>
#include <tuple>
#include <random>
#include <set>

#include <fstream>
#include <memory>

#include "bot_logic.hpp"
#include "bridge.hpp"
#include "packet.hpp"
#include "save_resign.hpp"
#include "save_sync.hpp"
#include "coop_folder.hpp"

namespace re7mp {

namespace {
constexpr float kOrbitRadius = 3.0f;  // metres: the friend circles a spot at this distance when the script asks for a one-state animation test ("walk", "run" ...)
constexpr const char* kLoopbackName = "Ethan's friend";  // (10.5; "Loopback Bot" before: the script knows both names)
constexpr int kBotReadyDelayMs = 1500;  // how long the friend takes to "press ready" after you
constexpr size_t kMaxPendingMessages = 256;  // (12.106: 64 filled in a few seconds while the other game loaded a tape, and every drop was logged)
using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;
using std::chrono::seconds;

const char* difficulty_name(uint8_t d) {
    switch (d) {
        case 0: return "Easy";
        case 1: return "Normal";
        case 2: return "Madhouse";
        default: return "unknown difficulty";
    }
}

struct PendingEvent {
    bool active = false;
    uint32_t id = 0;
    uint8_t type = 0, arg = 0;
    Clock::time_point first, last;
};

struct PendingMessage {
    uint32_t id = 0;
    uint16_t kind = 0;
    std::string payload;
    Clock::time_point first, last;  // first = when the retry clock started (it only runs while the other player is reachable)
    Clock::time_point born;         // when the Lua script handed it over (hard limit, in case the other player never shows up)
    int tries = 0;                  // (12.106) resends so far, for the growing wait
};

std::string timestamp_now() {
    std::time_t tt = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &tt);
#else
    localtime_r(&tt, &tmv);
#endif
    char b[32];
    std::strftime(b, sizeof(b), "%Y-%m-%d %H:%M", &tmv);
    return b;
}

// (12.156) "2026-12-17 21-04-33": a folder name for a copy of the saves
std::string backup_stamp() {
    std::time_t tt = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &tt);
#else
    localtime_r(&tt, &tmv);
#endif
    char b[32];
    std::strftime(b, sizeof(b), "%Y-%m-%d %H-%M-%S", &tmv);
    return b;
}

struct OutFile {
    uint32_t id = 0;
    std::vector<uint8_t> data;
    uint32_t crc = 0;
    int slot = 0;
    std::string label;
    size_t offset = 0;
    bool begun = false;
    Clock::time_point started;
    Clock::time_point next_piece{};  // (12.136) the bug report is paced: see the send loop
};

struct InFile {
    bool active = false;
    uint32_t id = 0, total = 0, crc = 0;
    int slot = 0;
    std::string label;
    std::vector<uint8_t> data;
};

bool read_whole_file(const std::filesystem::path& p, std::vector<uint8_t>& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

bool send_message_packet(ITransport& t, uint32_t session, uint32_t id, uint16_t kind, const std::string& payload) {
    uint8_t buf[sizeof(MessageFixed) + kMaxPayloadBytes];
    const size_t n = encode_message(buf, session, id, kind, payload);
    return n > 0 && t.send(buf, n);
}

// (13.24) one player of the lobby as a transport, so send_message_packet can write to a joiner who is not the primary
class ToOnePlayer : public ITransport {
public:
    ToOnePlayer(SteamTransport& t, uint64_t id) : t_(t), id_(id) {}
    bool send(const void* data, size_t len) override { return t_.send_to(id_, data, len); }
    int recv(void*, size_t, int) override { return 0; }

private:
    SteamTransport& t_;
    uint64_t id_;
};
}  // namespace

Engine::~Engine() { stop(); }

void Engine::set_name(const std::string& name) {
    const std::string clean = sanitize_name(name);
    std::lock_guard<std::mutex> g(mu_);
    name_ = clean;
    name_dirty_ = true;
}

void Engine::set_bot_mode(BotMode mode) {
    bot_mode_ = static_cast<int>(mode);
    if (mode == BotMode::Stationary) bot_teleport_ = true;
}

// (10.5) The window's "Appear as" choice for the friend (works while running). "" / "auto" / "none" = the friend says nothing about its character again.
void Engine::set_bot_character(const std::string& key) {
    const bool clear = key.empty() || key == "auto" || key == "none";
    if (!clear && !bot_character_ok(key)) return;  // a key that is none of the known ones changes nothing
    std::lock_guard<std::mutex> g(mu_);
    bot_char_want_ = clear ? std::string() : key;
    ++bot_char_ver_;
}

void Engine::teleport_bot_here() { bot_teleport_ = true; }

bool Engine::start(const Config& cfg, std::string& err) {
    stop();
    cfg_ = cfg;
    steam_ = nullptr;  // (13.24)
    tcp_ = nullptr;
    {
        std::lock_guard<std::mutex> g(mu_);
        kick_req_.clear();
    }

    std::error_code ec;
    std::filesystem::create_directories(cfg_.data_dir, ec);
    if (ec) {
        err = "could not create " + cfg_.data_dir.u8string() + ": " + ec.message();
        return false;
    }

    if (cfg_.mode == Mode::Loopback) {
        if (cfg_.listen_port == 0 || cfg_.listen_port >= 65535) {
            err = "port must be between 1 and 65534";
            return false;
        }
        const auto fake_port = static_cast<uint16_t>(cfg_.listen_port + 1);
        {  // the bot hosts, we join, both over 127.0.0.1
            auto b = TcpTransport::create(TcpTransport::Role::Host, fake_port, "127.0.0.1", 0, err);
            if (!b) return false;
            auto a = TcpTransport::create(TcpTransport::Role::Join, 0, "127.0.0.1", fake_port, err);
            if (!a) return false;
            net_ = std::move(a);
            fake_ = std::move(b);
        }
    } else {
        if (cfg_.transport == Transport::SteamHost || cfg_.transport == Transport::SteamJoin) {
            if (!cfg_.steam_api) {
                err = "Steam is not available in this build";
                return false;
            }
            // (13.24) "4-player lobby (experimental)" and no friend entered: this PC opens a lobby (the hub) and hosts it; friends knock or are invited
            const bool open_lobby = cfg_.lobby4 && cfg_.peer_steam_id == 0;
            auto a = open_lobby ? SteamTransport::create_hub(cfg_.steam_api(), kMaxPlayers - 1, err)
                                : SteamTransport::create(cfg_.steam_api(), cfg_.peer_steam_id, err);
            if (!a) return false;
            if (open_lobby) cfg_.transport = Transport::SteamHost;
            else {   // the role follows the two Steam IDs (the lower one hosts); the window only guesses it from the registry, Steam itself is the truth
                const Transport right = steam_i_host(a->self_id(), a->peer_id()) ? Transport::SteamHost : Transport::SteamJoin;
                cfg_.transport = right;
            }
            {   // (12.35) the line behind Steam's "Join Game": who I am, this version's protocol and my name (no direct address: this is the Steam route)
                Invite inv;
                inv.steam_id = a->self_id();
                inv.protocol = static_cast<int>(kProtocolVersion);
                inv.name = clean_player_name(cfg_.name);
                a->set_presence(make_invite(inv));
            }
            lobby_self_ = a->self_id();
            lobby_peer_ = a->peer_id();
            steam_ = a.get();  // (13.24)
            net_ = std::move(a);
        } else if (cfg_.ip_lobby) {  // (13.9996) Radmin VPN and the like: the host takes in whoever has its address, up to 3 joiners
            const bool host = cfg_.transport == Transport::TcpHost;
            if (!host && cfg_.peer_host.empty()) {
                err = "enter the host's address (ip:port)";
                return false;
            }
            IpLink::Options o;
            o.host = host;
            o.address = cfg_.peer_host;
            o.port = host ? cfg_.listen_port : cfg_.peer_port;
            o.id = host ? kIpLinkHost : ip_link_player_id(cfg_.data_dir);
            o.name = clean_player_name(cfg_.name);
            o.max_joiners = kMaxPlayers - 1;
            o.allow = cfg_.ip_allow;
            auto a = host ? SteamTransport::create_hub(std::make_unique<IpLink>(o), kMaxPlayers - 1, err)
                          : SteamTransport::create(std::make_unique<IpLink>(o), kIpLinkHost, err);
            if (!a) return false;
            lobby_self_ = a->self_id();
            lobby_peer_ = a->peer_id();
            steam_ = a.get();
            net_ = std::move(a);
        } else if (cfg_.transport == Transport::TcpHost) {
            auto a = TcpTransport::create(TcpTransport::Role::Host, cfg_.listen_port, cfg_.peer_host, cfg_.peer_port, err);
            if (!a) return false;
            tcp_ = a.get();  // (13.24)
            net_ = std::move(a);
        } else {
            if (cfg_.peer_host.empty()) {
                err = "enter the host's address (ip:port)";
                return false;
            }
            auto a = TcpTransport::create(TcpTransport::Role::Join, 0, cfg_.peer_host, cfg_.peer_port, err);
            if (!a) return false;
            tcp_ = a.get();  // (13.24)
            net_ = std::move(a);
        }
    }

    if (steam_) {}  // (their own ids, set above)
    else if (cfg_.mode == Mode::Loopback || cfg_.transport == Transport::TcpHost) { lobby_self_ = 1; lobby_peer_ = 2; }  // (12.116) over TCP: 1 listens, 2 connects
    else if (cfg_.transport == Transport::TcpJoin) { lobby_self_ = 2; lobby_peer_ = 1; }
    FileBridge(cfg_.data_dir).clear_stale();
    {
        std::lock_guard<std::mutex> g(mu_);
        status_ = Status{};
        status_.running = true;
        log_.clear();
        name_ = sanitize_name(cfg_.name);
        name_dirty_ = true;
    }
    bot_mode_ = static_cast<int>(cfg_.bot_mode);
    bot_teleport_ = cfg_.bot_mode == BotMode::Stationary;
    bot_char_ver_ = 0;
    {
        std::lock_guard<std::mutex> g(mu_);
        bot_char_want_.clear();
    }
    // (12.158) before this returns: the launcher starts RE7 next, and the script reads this as it loads
    write_saveset_flag(cfg_.data_dir, !cfg_.coop_dir.empty(), static_cast<int64_t>(std::time(nullptr)));
    stop_ = false;
    running_ = true;
    thread_ = std::thread(&Engine::run, this);
    return true;
}

void Engine::stop() {
    stop_ = true;
    if (thread_.joinable()) {
        thread_.join();
        write_saveset_flag(cfg_.data_dir, false, static_cast<int64_t>(std::time(nullptr)));  // (12.158) RE7 started from now on is single-player
    }
    running_ = false;
    steam_ = nullptr;  // (13.24) they point into net_
    tcp_ = nullptr;
    net_.reset();
    fake_.reset();
    std::lock_guard<std::mutex> g(mu_);
    status_.running = false;
}

Status Engine::status() const {
    std::lock_guard<std::mutex> g(mu_);
    return status_;
}

std::vector<std::string> Engine::drain_log() {
    std::lock_guard<std::mutex> g(mu_);
    std::vector<std::string> out;
    out.swap(log_);
    return out;
}

void Engine::log(const std::string& msg) {
    std::time_t tt = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &tt);
#else
    localtime_r(&tt, &tmv);
#endif
    char ts[16];
    std::strftime(ts, sizeof(ts), "%H:%M:%S", &tmv);
    std::lock_guard<std::mutex> g(mu_);
    if (log_.size() > 500) log_.erase(log_.begin(), log_.begin() + 250);
    log_.push_back(std::string(ts) + "  " + msg);
}

void Engine::run() {
    FileBridge bridge(cfg_.data_dir);
    std::random_device rd;
    const uint32_t session = rd();
    const uint32_t fake_session = rd();
    uint32_t send_seq = 0, fake_seq = 0, event_seq = 0, msg_seq = 0, fake_msg_id = 0;
    uint32_t my_account = 0, peer_account = 0;  // (9.42) Steam32 ids: of the watched save folder, and of the other player (told by their re7mp.exe)
    bool account_told = false;                  // our account was sent since the other player became reachable
    Clock::time_point account_told_at{};
    uint32_t state_seq = 0, fake_state_seq = 0, remote_state_seq = 0, remote_state_session = 0;
    bool have_state_pkt = false;
    Clock::time_point fake_last_state{};
    bool bot_enemy_anchored = false;  // loopback: where the standing pretend enemy was put (8 m from where you first were)
    float bot_enx = 0, bot_eny = 0, bot_enz = 0;

    Status st;
    st.running = true;

    bool have_remote_pkt = false;
    uint32_t remote_session = 0, remote_seq = 0;
    bool have_event = false;
    uint32_t event_session = 0, event_id = 0;
    PendingEvent pending;
    std::deque<PendingMessage> pending_msgs;
    // (13.30) 4-player lobby step 4a: the host's reliable messages to players 3 and 4 (one queue each, resent until they confirm), and the ids of theirs already taken
    std::map<uint64_t, std::deque<PendingMessage>> extra_pending;
    std::map<uint64_t, std::pair<std::set<uint32_t>, std::deque<uint32_t>>> extra_seen;
    struct EarlyMessage { uint64_t from; uint32_t id; uint16_t kind; std::string payload; };  // (13.138)
    std::deque<EarlyMessage> extra_early;
    // (13.31, review of 13.30) when each player 3/4 was last heard (their queue waits while the link is down, as the first joiner's does); what each was sent
    // lately (the same message twice within 2 s is sent once: the host's script may echo a change it was just told); and the last shared-world changes, played
    // again to a player 3/4 who arrives late (as the scripts' own lists are played again when the first joiner arrives)
    std::map<uint64_t, Clock::time_point> extra_heard;
    std::map<uint64_t, std::deque<std::tuple<Clock::time_point, uint16_t, std::string>>> extra_recent;
    std::deque<std::pair<uint16_t, std::string>> world_log;
    size_t dropped_msgs = 0;                 // (12.106)
    Clock::time_point dropped_logged{};
    std::set<uint32_t> seen_msg_ids;
    std::deque<uint32_t> seen_msg_order;
    uint32_t seen_msg_session = 0;
    bool have_msg_session = false;
    Inbox inbox;  // (13.135) inbox.hpp
    uint64_t inbox_lost = 0;  // said in the log so far
    Clock::time_point inbox_lost_at{};
    bool inbox_dirty = false;
    const auto inbox_add = [&](InMessage m) {
        inbox.push(std::move(m), std::chrono::duration_cast<milliseconds>(Clock::now().time_since_epoch()).count(), bridge.routes().late);
        inbox_dirty = true;
    };
    bool hooked = false, peer_active = false;
    int folder_said = -1;  // (13.119) what was logged about the co-op save folder: 1 in use, 0 not, -1 nothing yet
    Clock::time_point folder_looked{};
    uint16_t local_flags = 0, remote_flags = 0;
    // loopback bot state
    bool bot_seen_ready = false, bot_ready = false, bot_go = false;
    bool bot_anchor_valid = false;
    bool bot_stay_here = false;                 // (10.26) the script said "stay": the next position packet parks the friend where it stands
    float bot_ax = 0, bot_ay = 0, bot_az = 0;
    std::deque<uint64_t> bot_seen;              // (13.121) the last messages it was sent (session, id)
    BotFollow bot_follow;                       // (9.37) where the following bot walks
    bool bot_follow_spawn = false;              // "Move bot to me" in follow mode: put it next to the player, not where it was
    float bot_lx = 0, bot_lz = 0;               // where the bot was last sent (so switching to "follows you" starts from there)
    bool bot_l_valid = false;
    Clock::time_point bot_follow_at{};
    Clock::time_point bot_ready_since{};
    // (9.13) the bot can be told to go down: it stays where it fell, says so every second, and a heal within reach gets it up
    bool bot_down = false, bot_fall_valid = false;
    int bot_say = 0;  // 1 = tell the player it went down, 2 = tell it it got up
    int bot_hp = kBotHealthMax;       // (9.33) the bot's own health: friendly fire takes it down (never below 1), getting up restores it
    bool bot_hp_report = false;       // a hit changed it: tell the script at once
    float bot_fx = 0, bot_fy = 0, bot_fz = 0;
    Clock::time_point bot_health_at{};
    std::string bot_char = bot_character_ok(cfg_.bot_character) ? cfg_.bot_character : std::string();  // (9.33; 10.5: the window's choice at the start) the character the friend says it is ("" = it says nothing); the script is told every 10 s
    Clock::time_point bot_char_at{};
    uint32_t bot_char_seen = 0;         // (10.5) the last pick of the window this loop has applied
    // (9.38) what the bot does with its body (the script's drop-down): Timer = as before, Copy = what you do, the rest one state each
    BotAct bot_act = BotAct::Timer;
    bool bot_act_spot = false, bot_act_centre = false;  // a spot to stand on / a centre to circle, set when the state changes
    float bot_act_x = 0, bot_act_z = 0, bot_act_cx = 0, bot_act_cz = 0, bot_act_phase = 0;
    Clock::time_point bot_act_at{};
    Clock::time_point last_local{}, last_remote{}, last_name_sent{}, fake_last_name{};
    const auto t0 = Clock::now();
    std::vector<uint8_t> bufv(20480);  // big enough for a file chunk

    // --- co-op save sharing state ---
    // (12.116) the role is the lobby's now (lobby.hpp): it starts as before (the lower Steam ID, or the PC that listens over TCP) and changes when the host hands it on
    Lobby lobby;
    lobby.reset(lobby_self_, lobby_peer_);
    const std::filesystem::path lobby_file = cfg_.data_dir / "re7mp_lobby.txt";  // "<partner id> <epoch> <host id>": the last choice with this partner
    const bool ip_lobby = steam_ && cfg_.ip_lobby;  // (13.9996)
    if (!ip_lobby) {  // (over an IP address every host has the same id: "the last choice with this partner" would be somebody else's)
        std::ifstream lf(lobby_file);
        unsigned long long pid = 0, hid = 0;
        unsigned long ep = 0;
        if (lf >> pid >> ep >> hid && pid == lobby_peer_ && ep > 0) lobby.remember(static_cast<uint32_t>(ep), hid);
    }
    if (steam_ && steam_->hub()) lobby.start_as_hub();  // (13.24) the one who opens a lobby hosts it
    auto save_lobby = [&]() {
        if (lobby_peer_ == 0 || ip_lobby) return;  // (13.24) a lobby nobody has reached yet has no partner to remember
        std::ofstream lf(lobby_file, std::ios::trunc);
        if (lf) lf << lobby_peer_ << " " << lobby.epoch() << " " << lobby.host() << "\n";
    };
    struct TitleCards {  // (13.182) gone when Stop is pressed
        std::filesystem::path file;
        std::string list;
        Clock::time_point at{};
        ~TitleCards() { std::error_code ec; std::filesystem::remove(file, ec); std::filesystem::remove(file.parent_path() / "re7mp_tapes.json", ec); }
    } title_cards{cfg_.data_dir / "re7mp_cards.json", {}, {}};
    const bool loop_mode = cfg_.mode == Mode::Loopback;
    auto role_now = [&]() -> const char* { return (loop_mode || lobby.i_host()) ? "host" : "join"; };
    const char* role_name = role_now();
    bool lobby_send_now = false;
    std::unique_ptr<OutFile> bug_send;  // (12.119) the bug-report file being sent
    InFile bug_in;                      // (12.119) ... and the one being received
    Clock::time_point lobby_sent_at{};
    // (13.24) the lobby for up to 4, Kick, the host leaving (peers.hpp)
    std::set<uint64_t> v2_peers;                 // exes that answered "roster-hello": they take rosters and kicks
    std::mt19937_64 next_rng(static_cast<uint64_t>(session) * 0x9E3779B97F4A7C15ull + static_cast<uint64_t>(std::time(nullptr)));
    bool roster_send_now = false, kicked_now = false;
    Clock::time_point roster_sent_at{}, host_switch_at{};
    std::vector<std::pair<uint64_t, Clock::time_point>> kicks_due;  // sent the kick, the link closes 1 s later (so the message gets out first)
    auto send_one = [&](uint64_t id, uint16_t kind, const std::string& payload) {
        if (!steam_ || id == lobby_peer_) { send_message_packet(*net_, session, ++msg_seq, kind, payload); return; }
        ToOnePlayer one(*steam_, id);
        send_message_packet(one, session, ++msg_seq, kind, payload);
    };
    // (13.26) 4-player lobby step 2: players 3 and 4 seen in the game. The hub sends its own pose, name and enemy snapshot to the
    // extras too (so the host is their "other player", as for the first joiner), and passes every joiner's pose on to the other
    // joiners (PeerPose). Each exe writes the players beyond its re7mp_in.json one into re7mp_peers_in.json. Nothing of this
    // runs unless this exe is a hub with players 3 or 4 in it, or hears PeerPose from such a hub.
    struct PeerSeen {
        int slot = 0;
        std::string name;
        RemotePose pose;
        Clock::time_point at{};
    };
    // (13.27) keyed by the player (Steam ID), not the slot: the private lobby simulator showed a player listed twice for 3 s after a kick
    // (slots are renumbered when someone leaves; the old slot's entry stayed beside the new one), i.e. a doubled figure in the game
    std::map<uint64_t, PeerSeen> peers_seen;
    std::set<uint64_t> named_extras;  // (13.27) extras that got our name at once when they arrived (not up to 2 s later)
    bool peers_dirty = false, peers_live = false;
    uint32_t peers_seq = 0;
    Clock::time_point peers_written{};
    // (13.55) BioRand seeds, launcher to launcher (biorand_seed.hpp): everybody tells the host its own, the host tells everybody all of them. Sent when something changed
    // and every 20 s (a message to player 3 or 4 is not sent again when it is lost). An older launcher has no use for it and drops it.
    std::map<uint64_t, SeedNote> seeds;
    std::map<uint64_t, int> minutes;  // (13.88) each player's time on RE7, as their own exe says it
    Clock::time_point hours_sent_at{};
    bool hours_send_now = true;
    bool seed_send_now = false;
    Clock::time_point seed_sent_at{};
    std::string seed_told;  // what was last said in the log
    auto seed_heard = [&](uint64_t from, const std::string& payload) {
        uint64_t whose = 0;
        SeedNote n;
        if (!parse_seed_msg(payload, whose, n) || whose == lobby.self() || !lobby.has(whose)) return;
        if (whose != from && from != lobby.host()) return;  // only the host speaks for others
        SeedNote& old = seeds[whose];
        if (old.state != n.state || old.seed != n.seed || old.fingerprint != n.fingerprint) seed_send_now = true;  // the host passes it on; a joiner answers with its own
        old = n;
    };
    auto hours_heard = [&](uint64_t from, const std::string& payload) {  // (13.88) the seeds' rules: only the host speaks for others
        uint64_t whose = 0;
        int m = 0;
        if (!parse_hours(payload, whose, m) || whose == lobby.self() || !lobby.has(whose) || (whose != from && from != lobby.host())) return;
        const auto old = minutes.find(whose);
        if (old == minutes.end()) hours_send_now = true;  // somebody new: they get ours (and the host passes theirs on)
        minutes[whose] = m;
    };
    std::map<uint64_t, Trophies> trophies;  // (13.185) by the rules of the hours, and sent with them
    auto trophies_heard = [&](uint64_t from, const std::string& payload) {
        uint64_t whose = 0;
        Trophies t;
        if (!parse_trophies(payload, whose, t) || whose == lobby.self() || !lobby.has(whose) || (whose != from && from != lobby.host())) return;
        if (!trophies.count(whose)) hours_send_now = true;
        trophies[whose] = t;
    };
    // (13.129) the rank cards (rank_card.hpp), by the rules of the hours: everybody tells the host, the host tells everybody all of them, only the host speaks for others. At most once a second,
    // else every 30 s (what goes to player 3 or 4 is not sent again when it is lost). An older launcher sends none and hands ours to its script, which knows no such kind and drops it.
    std::map<uint64_t, ShownCard> cards;
    std::map<uint64_t, ShownProfile> profiles;  // (13.143)
    std::map<uint64_t, std::string> passes;  // (13.133) sent with the cards, by the same rules
    Clock::time_point cards_sent_at{};
    bool cards_send_now = true;
    // (13.134) The creator's name, or one made to look like it, is shown only with a pass that is good for the Steam ID the link reports; everybody else with it is "Player" here, in the window and in the game.
    // Names come again every few seconds, so the creator's own is there as soon as the pass is. Over an IP address nobody can be checked.
    std::map<std::pair<uint64_t, std::string>, bool> pass_known;
    auto is_creator = [&](uint64_t id) {
        const auto p = passes.find(id);
        if (!steam_ || ip_lobby || p == passes.end() || p->second.empty()) return false;
        if (pass_known.size() > 64) pass_known.clear();
        const auto key = std::make_pair(id, p->second);
        const auto it = pass_known.find(key);
        return it != pass_known.end() ? it->second : pass_known[key] = pass_good(id, p->second);
    };
    std::set<uint64_t> name_told;
    std::map<uint64_t, std::string> name_kept;  // what they really call themselves: it is put back when a good pass comes
    auto fair_name = [&](uint64_t id, const std::string& name) {
        if (id == lobby.self() || !creators_name(name) || is_creator(id)) return name;
        name_kept[id] = name;
        if (name_told.insert(id).second) log("A player uses the mod creator's name without the creator's pass: shown as \"Player\" here.");
        return std::string("Player");
    };
    auto fair_chat = [&](uint16_t kind, std::string& payload) {  // a lobby of 3 or 4: "c|<name>|<words>" (the script's kind 64); who said it is only in the words
        if (kind != 64 || payload.compare(0, 2, "c|") != 0) return;
        const size_t bar = payload.find('|', 2);
        if (bar == std::string::npos || !creators_name(payload.substr(2, bar - 2))) return;
        for (const auto& m : lobby.members()) if (m.id != lobby.self() && is_creator(m.id)) return;
        payload = "c|Player" + payload.substr(bar);
    };
    auto pass_heard = [&](uint64_t from, const std::string& payload) {
        uint64_t whose = 0;
        std::string p;
        if (!parse_pass(payload, whose, p) || whose == lobby.self() || !lobby.has(whose) || (whose != from && from != lobby.host()) || passes[whose] == p) return;
        passes[whose] = p;
        cards_send_now = lobby_send_now = true;  // the host passes it on at once
        const auto kept = name_kept.find(whose);
        if (kept == name_kept.end() || !is_creator(whose)) return;
        lobby.set_name(whose, kept->second);
        roster_send_now = true;
    };
    auto card_heard = [&](uint64_t from, const std::string& payload) {
        uint64_t whose = 0;
        ShownCard c;
        if (!parse_card(payload, whose, c) || whose == lobby.self() || !lobby.has(whose) || (whose != from && from != lobby.host())) return;
        ShownCard& old = cards[whose];
        if (old != c) cards_send_now = lobby_send_now = true;  // (13.137) at once, as with the passes: it waited for the next round of 5 s, 10 s in all, exactly as long as the test waits (alpha 93 was not published for it)
        old = c;
    };
    auto profile_heard = [&](uint64_t from, const std::string& payload) {  // (13.143) by the rules of card_heard: the player's own, or the host's word for the others
        uint64_t whose = 0;
        ShownProfile p;
        if (!parse_profile(payload, whose, p) || whose == lobby.self() || !lobby.has(whose) || (whose != from && from != lobby.host())) return;
        p.have_sticks = profiles[whose].have_sticks, p.sticks = profiles[whose].sticks;  // (13.147) those come by themselves
        take_half(p.got, profiles[whose].got, true);  // (13.149) and so does the second half of the badges
        if (profiles[whose] != p) cards_send_now = lobby_send_now = true;
        profiles[whose] = p;
    };
    auto profile_more_heard = [&](uint64_t from, const std::string& payload) {  // (13.149) by the same rules
        uint64_t whose = 0;
        std::vector<ShownProfile::Got> v;
        if (!parse_profile_more(payload, whose, v) || whose == lobby.self() || !lobby.has(whose) || (whose != from && from != lobby.host())) return;
        ShownProfile& p = profiles[whose];
        const std::vector<ShownProfile::Got> was = p.got;
        take_half(p.got, v, true);
        if (p.got != was) cards_send_now = lobby_send_now = true;
    };
    auto sticks_heard = [&](uint64_t from, const std::string& payload) {  // (13.147) by the same rules
        uint64_t whose = 0;
        std::vector<Stick> v;
        if (!parse_sticks(payload, whose, v) || whose == lobby.self() || !lobby.has(whose) || (whose != from && from != lobby.host())) return;
        ShownProfile& p = profiles[whose];
        if (!p.have_sticks || p.sticks != v) cards_send_now = lobby_send_now = true;
        p.have_sticks = true, p.sticks = v;
    };
    Clock::time_point witness_asked_at{};
    auto witness_heard = [&](uint64_t from, const std::string& payload) {  // (13.130)
        bool ask = false;
        std::vector<std::string> keys, yes;
        if (!parse_witness(payload, ask, keys) || !lobby.has(from)) return;
        {
            std::lock_guard<std::mutex> g(mu_);
            const auto& mine = ask ? wit_can_ : wit_ask_;  // (an answer to what was not asked is nothing)
            for (const auto& k : keys) if (std::find(mine.begin(), mine.end(), k) != mine.end()) yes.push_back(k);
            if (!ask) for (const auto& k : yes) if (std::find(wit_got_.begin(), wit_got_.end(), k) == wit_got_.end()) wit_got_.push_back(k);
        }
        if (ask && !yes.empty()) send_one(from, kMsgWitness, witness_text(false, yes));
    };
    bool bug_in_ours = false;
    BugProgress bug_get, bug_put;  // (13.66) the files of a bug report: theirs to us, ours to them
    // (13.66) the host's seed goes to the others (seed_share.hpp): last in every pass, after the game's own packets
    SeedSender seed_out;
    SeedGetter seed_in;
    Clock::time_point seed_hello_at{}, extra_pose_at{};
    uint64_t seed_in_host = 0;
    std::map<uint64_t, Clock::time_point> seed_clash_since;
    SeedDoing seed_in_told = SeedDoing::Nothing;
    const SeedSend seed_send = [&](uint64_t to, const std::vector<uint8_t>& p) {
        if (!steam_ || to == lobby_peer_) return net_->send(p.data(), p.size());
        return steam_->send_to(to, p.data(), p.size());
    };
    auto seed_packet = [&](uint64_t from, const void* data, size_t len) {
        seed_wire::Packet p;
        if (!lobby.has(from) || !seed_wire::decode(data, len, p)) return;
        if (lobby.i_host()) {
            if (p.op == seed_wire::Hello) seed_out.hello(from, session, Clock::now(), seed_send);
            else seed_out.on_packet(from, p, Clock::now());
        } else if (from == lobby.host()) {  // only the host's
            seed_in.on_packet(p, session, Clock::now(), seed_send, from);
        }
    };
    auto hub_with_extras = [&]() { return steam_ && steam_->hub() && !steam_->extra_ids().empty() && lobby.i_host(); };
    // (13.30) a message for one player 3 or 4, kept until they confirm it (as pending_msgs is for the first joiner)
    // (13.110) AFTER A RECONNECT, OLD MESSAGES FIRST. What was on its way when the link broke waited up to 2 s for its next try, while newer messages went straight out and
    // overtook it: "door closed" could land after "door open" (found with the bad-connection test: 30 of 213 out of order after two drops). Both links keep the order while
    // they last, so it is enough to send everything unconfirmed again, in order, before anything new. The other side drops what it had already.
    auto resend_in_order = [&](ITransport& to, std::deque<PendingMessage>& q) {
        const auto at = Clock::now();
        for (auto& pm : q) {
            pm.first = pm.last = at;
            pm.tries = 0;
            send_message_packet(to, session, pm.id, pm.kind, pm.payload);
        }
    };
    uint32_t links_seen = net_->links();
    std::map<uint64_t, uint32_t> extra_links_seen;
    auto after_reconnect = [&] {
        if (const uint32_t n = net_->links(); n != links_seen) {
            links_seen = n;
            resend_in_order(*net_, pending_msgs);
        }
        if (steam_)
            for (auto& [x, q] : extra_pending)
                if (const uint32_t n = steam_->links_to(x); n != extra_links_seen[x]) {
                    extra_links_seen[x] = n;
                    ToOnePlayer one(*steam_, x);
                    resend_in_order(one, q);
                }
    };
    auto queue_extra = [&](uint64_t x, uint16_t kind, const std::string& payload) {
        after_reconnect();
        const auto tnow = Clock::now();
        auto& rec = extra_recent[x];
        while (!rec.empty() && tnow - std::get<0>(rec.front()) > seconds(2)) rec.pop_front();
        for (auto r = rec.rbegin(); r != rec.rend(); ++r)  // (13.31) the latest of this kind is the same: an echo (open, close, open still goes out)
            if (std::get<1>(*r) == kind) {
                if (std::get<2>(*r) == payload) return;
                break;
            }
        rec.emplace_back(tnow, kind, payload);
        auto& q = extra_pending[x];
        if (q.size() >= kMaxPendingMessages) q.pop_front();
        PendingMessage pm;
        pm.id = ++msg_seq;
        pm.kind = kind;
        pm.payload = payload;
        pm.first = pm.last = pm.born = Clock::now();
        ToOnePlayer one(*steam_, x);
        send_message_packet(one, session, pm.id, pm.kind, pm.payload);
        q.push_back(std::move(pm));
    };
    // (13.30) the host passes a message on to every joiner but `except` (0: all of them); the first joiner through its usual queue
    auto relay_to_joiners = [&](uint64_t except, uint16_t kind, const std::string& payload) {
        if (!hub_with_extras()) return;
        after_reconnect();
        if (except != lobby_peer_ && lobby_peer_ != 0) {
            if (pending_msgs.size() >= kMaxPendingMessages) pending_msgs.pop_front();  // (13.31) the same limit as the script's own messages
            PendingMessage pm;
            pm.id = ++msg_seq;
            pm.kind = kind;
            pm.payload = payload;
            pm.first = pm.last = pm.born = Clock::now();
            send_message_packet(*net_, session, pm.id, pm.kind, pm.payload);
            pending_msgs.push_back(std::move(pm));
        }
        for (uint64_t x : steam_->extra_ids())
            if (x != except && lobby.has(x)) queue_extra(x, kind, payload);
    };
    auto log_world = [&](uint16_t kind, const std::string& payload) {  // (13.31) a shared-world change, for a player 3/4 who arrives later
        world_log.emplace_back(kind, payload);
        if (world_log.size() > 200) world_log.pop_front();
    };
    auto slot_of = [&](uint64_t id) -> int {  // the host is slot 1; the joiners 2 to 4 in the roster's order
        if (id == lobby.host()) return 1;
        int s = 1;
        for (const auto& m : lobby.members()) {
            if (m.id == lobby.host()) continue;
            ++s;
            if (m.id == id) return s;
        }
        return 0;
    };
    // (13.9998) the black box (recorder.hpp). Players are numbers: the host 1, the joiners 2 to 4.
    int joined_as = 2;  // a joiner's own list begins with itself, so its place is read from the host's roster (the order slot_of counts in)
    auto my_slot = [&]() -> int { return (loop_mode || lobby.i_host()) ? 1 : joined_as; };
    auto their_slot = [&]() -> int { return (loop_mode || lobby.i_host()) ? std::max(2, slot_of(lobby_peer_)) : std::max(1, slot_of(lobby_peer_)); };  // the one in re7mp_in.json
    Clock::time_point rec_team_at{}, rec_look{};
    int rec_slot = my_slot();
    bool rec_link = false;
    rec_.start(cfg_.build, rec_slot, 2, Clock::now());
    auto rec_message = [&](RecDir d, int slot, uint16_t kind, const std::string& payload) {
        const auto at = Clock::now();
        if (kind == kMsgMark) {
            rec_.mark(payload.size() == 1 && payload[0] >= '1' && payload[0] <= '4' ? payload[0] - '0' : slot, at);
            return;
        }
        float hp = 0, mx = 0;
        int state = 0;
        // kind 7 "h|health|max|0 up, 1 down, 2 dead"; with 3 or 4 players the team file says it for everybody
        if (kind == 7 && at - rec_team_at > seconds(5) && std::sscanf(payload.c_str(), "h|%f|%f|%d", &hp, &mx, &state) == 3) rec_.team(slot, hp, mx, state == 1, state == 2, at);
        rec_.message(d, kind, payload, bridge.routes().once.count(kind) > 0, at);
    };
    auto to_extras = [&](const void* data, size_t len) {  // the hub's own packets to players 3 and 4
        if (!hub_with_extras()) return;
        for (uint64_t x : steam_->extra_ids())
            if (steam_->extra_connected(x)) steam_->send_to(x, data, len);
    };
    auto member_pose = [&](uint64_t from, const PositionPacket& pos, bool keep) {  // the hub heard a joiner's pose
        if (!hub_with_extras()) return;
        const int slot = slot_of(from);
        if (slot < 2) return;
        const std::string nm = lobby.name_of(from);
        if (keep) {  // players 3 and 4 go into the host's own peers file (the first joiner is in re7mp_in.json)
            auto& p = peers_seen[from];
            p.slot = slot;
            p.name = nm;
            p.pose.seq = pos.seq;
            p.pose.x = pos.x; p.pose.y = pos.y; p.pose.z = pos.z;
            p.pose.qx = pos.qx; p.pose.qy = pos.qy; p.pose.qz = pos.qz; p.pose.qw = pos.qw;
            p.pose.flags = pos.flags;
            p.at = Clock::now();
            peers_dirty = true;
            rec_.pose(slot, pos, p.at);  // (13.9998)
        }
        const auto pp = make_peer_pose(session, from, static_cast<uint8_t>(slot), nm, pos);
        for (const auto& m : lobby.members()) {
            if (m.id == lobby.self() || m.id == from) continue;
            if (m.id == lobby_peer_) net_->send(&pp, sizeof(pp));
            else if (steam_->extra_connected(m.id)) steam_->send_to(m.id, &pp, sizeof(pp));
        }
    };
    // (13.28) step 3: the team's health and state. In a lobby of 3 or 4 each script writes its own (re7mp_team_out.json); a joiner's exe sends it to
    // the host, the host passes everyone's on to everyone (PeerState), and each exe writes every other player's into re7mp_team_in.json.
    struct TeamSeen {
        int slot = 0;
        std::string name;
        float hp = 0, max = 0;
        bool down = false, dead = false;
        Clock::time_point at{};
    };
    std::map<uint64_t, TeamSeen> team_seen;
    bool team_dirty = false, team_live = false;
    uint32_t team_seq = 0;
    Clock::time_point team_written{};
    auto team_keep = [&](uint64_t id, int slot, const std::string& name, const PeerStatePacket& t) {
        auto& m = team_seen[id];
        m.slot = slot;
        m.name = name;
        m.hp = t.hp;
        m.max = t.max;
        m.down = t.down != 0;
        m.dead = t.dead != 0;
        m.at = Clock::now();
        team_dirty = true;
        rec_team_at = m.at;  // (13.9998)
        rec_.team(slot, m.hp, m.max, m.down, m.dead, m.at);
    };
    auto team_heard = [&](uint64_t from, const PeerStatePacket& t) {  // a PeerState arrived from `from`
        if (lobby.i_host()) {
            const int slot = slot_of(from);
            if (slot < 2) return;
            const std::string nm = lobby.name_of(from);
            team_keep(from, slot, nm, t);
            const auto pp = make_peer_state(session, from, static_cast<uint8_t>(slot), nm, t.hp, t.max, t.down != 0, t.dead != 0);
            for (const auto& m : lobby.members()) {
                if (m.id == lobby.self() || m.id == from) continue;
                if (m.id == lobby_peer_) net_->send(&pp, sizeof(pp));
                else if (steam_ && steam_->extra_connected(m.id)) steam_->send_to(m.id, &pp, sizeof(pp));
            }
        } else if (from == lobby_peer_ && t.id != lobby.self() && t.id != 0) {  // a joiner: only what the host passes on
            team_keep(t.id, t.slot, fair_name(t.id, std::string(t.name, t.len)), t);
        }
    };
    // (13.207) proximity voice chat. Nothing here is repeated or confirmed
    uint16_t voice_seq = 0;
    LocalPose voice_me{};
    Clock::time_point voice_room_at{};
    auto voice_to = [&](uint64_t to, const std::vector<uint8_t>& p) {
        if (to == lobby_peer_) net_->send_fast(p.data(), p.size());
        else if (steam_) steam_->send_fast_to(to, p.data(), p.size());
    };
    auto voice_heard = [&](uint64_t from, const void* data, size_t len) {
        uint64_t who = 0;
        uint16_t seq = 0;
        std::vector<uint8_t> sound;
        if (!decode_voice(data, len, who, seq, sound)) return;
        if (lobby.i_host()) who = from;  // whatever it says: nobody speaks as somebody else
        else if (who == 0) who = from;
        else if (who == lobby.self() || !(lobby.has(who) || peers_seen.count(who))) return;
        if (lobby.i_host()) {
            const auto p = encode_voice(session, from, seq, sound.data(), sound.size());
            for (const auto& m : lobby.members()) if (m.id != lobby.self() && m.id != from) voice_to(m.id, p);
        }
        if (!voice_on_) return;
        std::lock_guard<std::mutex> g(voice_mu_);
        if (voice_in_.size() < 256) voice_in_.push_back({who, seq, std::move(sound)});
    };
    auto lobby_changed = [&](const std::string& why) {
        role_name = role_now();
        save_lobby();
        log("Lobby: " + lobby.name_of(lobby.host()) + (lobby.i_host() ? " (you) now host" : " now hosts") + " (" + why +
            "). The host's game runs the enemies; this is best changed before loading a save.");
    };
    CoopManifest manifest(cfg_.data_dir / "re7mp_coop_saves.json");
    std::unique_ptr<SaveWatcher> watcher;
    bool save_sync_on = false;
    bool warned_file_ignored = false;
    std::string last_save_event = "Co-op save notes and save copies are off.";
    std::unique_ptr<OutFile> out_file;
    std::deque<std::filesystem::path> save_queue;
    InFile in_file;
    uint32_t file_seq = 0;
    Clock::time_point last_save_poll{}, last_any{};
    Clock::time_point saved_mark_look{}, save_watch_until = Clock::now() + seconds(20);  // (12.129) the save folder is watched after a save only
    std::filesystem::file_time_type saved_mark_time{};
    bool saved_mark_have = false;
    std::deque<std::vector<uint8_t>> bot_frames;  // loopback bot: a received save being echoed back
    InFile bot_in;
    if (cfg_.save_sync) {
        std::error_code sec;
        if (cfg_.save_dir.empty() || !std::filesystem::is_directory(cfg_.save_dir, sec)) {
            last_save_event = "Co-op save notes and save copies are off: the save folder was not found.";
        } else {
            save_sync_on = true;
            manifest.load();
            {   // (12.156) before anything else: a copy of the save folder as it is now (the folder itself is only read)
                const BackupResult b = backup_save_folder(cfg_.save_dir, cfg_.data_dir / "re7mp_save_backups", backup_stamp(), 10);
                if (b.ok) {
                    manifest.set_backup(b.dir.u8string());
                    log(std::string(b.made ? "Copied your save folder (" : "Your saves have not changed since the last copy (") + std::to_string(b.files) + " files): " +
                        b.dir.u8string() + ". To go back: close the game and copy those files over the ones in your save folder.");
                } else {
                    log("Your saves were NOT copied: " + b.why + ".");
                }
            }
            watcher = std::make_unique<SaveWatcher>(cfg_.save_dir, cfg_.save_stable_ms);
            watcher->baseline();
            last_save_event = cfg_.share_save_files ? "Save sharing is on. Saves you make while connected are sent to the other player."
                                                       : "Saves you make while connected are noted as co-op saves with the other player. Nothing is sent and no save is changed.";
            my_account = account_of_save_dir(cfg_.save_dir);
            st.my_account = my_account;
            {   // which folder, and what is in it: with two Steam accounts the wrong one is easy to pick
                const auto slots = list_occupied(cfg_.save_dir);
                log("Watching " + cfg_.save_dir.u8string() + ": " + std::to_string(slots.size()) +
                    " manual save(s) (the Load screen's rows 1, 2, 3 ...). The Autosave is never shared.");
                if (my_account != 0) {
                    log("That folder belongs to Steam account " + std::to_string(my_account) +
                        "; the other player's re7mp.exe will be told, and tells this one theirs.");
                } else {
                    log("That folder is not a standard userdata\\<id>\\418370\\remote\\win64_save path, so the Steam account is not known and is not sent.");
                }
            }
        }
        log(last_save_event);
    }
    auto publish_saves = [&]() {
        manifest.set_accounts(my_account, peer_account);
        manifest.save(last_save_event, save_sync_on,
                      save_sync_on ? list_occupied(cfg_.save_dir) : std::vector<int>{},
                      save_sync_on ? cfg_.save_dir.u8string() : std::string());
    };
    // (12.158) THE CO-OP FOLDER. Every save in it is a co-op save, whoever is connected at that moment; what is noted is with whom and when. The files are only listed.
    const bool coop_on = !cfg_.coop_dir.empty();
    CoopManifest coop_notes(coop_on ? coop_notes_file(cfg_.data_dir, cfg_.coop_dir) : std::filesystem::path());
    struct CoopSeen { std::filesystem::file_time_type when{}; Clock::time_point since{}; bool noted = true; };
    std::map<int, CoopSeen> coop_seen;
    Clock::time_point coop_look{}, flag_at = Clock::now();
    SavedInfo saved_info;  // (13.114) what the script said at the last save
    auto look_at_coop = [&](bool last_look) {
        const auto at = Clock::now();
        bool changed = coop_notes.prune(cfg_.coop_dir, false) > 0;  // deleted in the game's own menu
        for (const auto& r : save_rows(cfg_.coop_dir)) {
            auto [it, fresh] = coop_seen.try_emplace(r.slot);
            CoopSeen& s = it->second;
            if (fresh || s.when != r.when) {
                s.when = r.when;
                s.since = at;
                s.noted = false;
            }
            if (s.noted || (!last_look && at - s.since < milliseconds(cfg_.save_stable_ms))) continue;
            s.noted = true;
            CoopEntry e;
            e.slot = r.slot;
            e.role = "with";
            e.partner = cfg_.mode == Mode::Loopback ? std::string("Ethan's friend") : st.remote_name;
            if (e.partner.empty()) {  // nobody was here yet: whoever this slot was with before stays
                for (const auto& o : coop_notes.entries()) if (o.slot == r.slot) e.partner = o.partner;
            }
            e.partner_account = peer_account;
            e.when = timestamp_now();
            e.label = "CO-OP with " + e.partner + " " + e.when;
            coop_notes.upsert(e);
            changed = true;
            log(std::string("Co-op save: ") + (r.slot == 0 ? std::string("the autosave") : "slot " + std::to_string(r.slot)) +
                (e.partner.empty() ? "" : ", with " + e.partner) + ". Your single-player saves are not touched.");
        }
        if (note_saved_info(saved_info, save_rows(cfg_.coop_dir), coop_notes)) changed = true;  // (13.114)
        if (changed) coop_notes.save("", true, {}, cfg_.coop_dir.u8string());
        if (changed || last_look) write_coop_labels(cfg_.data_dir, cfg_.coop_dir, coop_notes);  // (12.160) the names and dates in the Load screen
    };
    if (coop_on) {
        coop_notes.load();
        {   // (12.160) names for saves that were copied from the single-player list
            CoopManifest older(cfg_.data_dir / "re7mp_coop_saves.json");
            older.load();
            if (carry_partners(older, cfg_.coop_dir, coop_notes) > 0) coop_notes.save("", true, {}, cfg_.coop_dir.u8string());
            write_coop_labels(cfg_.data_dir, cfg_.coop_dir, coop_notes);
        }
        for (const auto& r : save_rows(cfg_.coop_dir)) coop_seen[r.slot].when = r.when;  // what is there now is known already
        look_at_coop(false);
        last_save_event = "Co-op saves go to their own folder: " + cfg_.coop_dir.u8string();
        log(last_save_event);
    }
    Clock::time_point last_prune = Clock::now();
    std::map<int, std::filesystem::file_time_type> verify_seen;  // file times of the received copies, to notice a rewrite
    if (save_sync_on && manifest.prune(cfg_.save_dir, true) > 0) log("Forgot co-op saves whose slot changed while this tool was closed.");
    publish_saves();
    st.last_save_event = last_save_event;

    log(std::string("re7mp.exe v") + kReleaseVersion + " (protocol " + std::to_string(static_cast<int>(kProtocolVersion)) + ")");
    if (cfg_.mode == Mode::Loopback) {
        log("Started in loopback mode over TCP: a fake player will appear once the game is running.");
    } else if (cfg_.transport == Transport::SteamHost || cfg_.transport == Transport::SteamJoin) {
        log(std::string("Started: over Steam's relay to Steam ID ") + std::to_string(cfg_.peer_steam_id) + " (" +
            (cfg_.transport == Transport::SteamHost ? "you host" : "they host") + "); waiting for the other player.");
    } else if (cfg_.transport == Transport::TcpHost) {
        log("Started: hosting on TCP " + std::to_string(cfg_.listen_port) + (ip_lobby ? "; up to 3 players can join with this PC's IP address." : ", waiting for the other player."));
    } else {
        log("Started: connecting over TCP to " + cfg_.peer_host + ":" + std::to_string(cfg_.peer_port));
    }

    // (12.126, the owner: "the exe should only give and receive when asked for the files ... rather than checking them") the four files the game script writes are looked at once
    // every kBridgeEveryMs, not on every pass of this loop (a pass is about 3 ms: each file's time and size were asked for about 300 times a second, while the script writes the
    // pose 25 times a second and the enemies at most 60). The game's own file reads and writes stall at 5-6 s intervals in the 12.124 files; this is far fewer looks at the folder.
    constexpr int kBridgeEveryMs = 8;
    Clock::time_point last_bridge{};
    WatchedLoop watched(cfg_.beat);  // (13.103)
    // (13.138) the connection log (link_log.hpp): re7mp_link.txt beside the other files, and what a silence was in the launcher's log
    LinkLog link_log;
    const auto link_file = cfg_.data_dir / "re7mp_link.txt";
    {   // the last 100 KB are plenty
        std::error_code lec;
        if (std::filesystem::file_size(link_file, lec) > 200000 && !lec) {
            std::ifstream in(link_file, std::ios::binary);
            const std::string t((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            in.close();
            std::ofstream(link_file, std::ios::binary | std::ios::trunc) << t.substr(t.size() - (std::min<size_t>)(t.size(), 100000));
        }
    }
    const auto link_write = [&] {
        const auto lines = link_log.drain();
        if (lines.empty()) return;
        std::ofstream f(link_file, std::ios::binary | std::ios::app);
        for (const auto& l : lines) {
            f << Watchdog::stamp() << "  " << l.text << "\r\n";
            if (l.tell) log("Connection: " + l.text);
        }
    };
    while (!stop_) {
        watched.pass();
        const auto now = Clock::now();
        link_log.pass(watch_ms());
        link_write();
        const bool bridge_due = now - last_bridge >= milliseconds(kBridgeEveryMs);
        if (bridge_due) last_bridge = now;

        watch_step("position from the game");
        // 1. Pose from the Lua script -> peer.
        LocalPose lp;
        if (bridge_due && bridge.poll_pose(lp)) {
            st.have_local = true;
            st.lx = lp.x;
            st.ly = lp.y;
            st.lz = lp.z;
            last_local = now;
            voice_me = lp;  // (13.207)
            const auto pkt =
                make_position(session, ++send_seq, lp.x, lp.y, lp.z, lp.qx, lp.qy, lp.qz, lp.qw, lp.flags);
            const bool pose_out = net_->send(&pkt, sizeof(pkt));
            if (pose_out) ++st.sent;
            link_log.sent(pose_out);  // (13.138)
            to_extras(&pkt, sizeof(pkt));  // (13.26)
            rec_.pose(my_slot(), pkt, now);  // (13.9998)
            if ((lp.flags ^ local_flags) & (kFlagReady | kFlagGo | kFlagDiffMask)) {
                if ((lp.flags & kFlagGo) && !(local_flags & kFlagGo)) {
                    log("Both players are ready: going.");
                } else if ((lp.flags & kFlagReady) && !(local_flags & kFlagReady)) {
                    log(std::string("You are ready to start a new game (") + difficulty_name(flag_difficulty(lp.flags)) +
                        ").");
                } else if (!(lp.flags & kFlagReady) && (local_flags & kFlagReady)) {
                    log("You are no longer ready.");
                }
            }
            local_flags = lp.flags;
        }

        watch_step("an event from the game");
        // 1b. One-shot event from the Lua script -> peer, resent until acked.
        LocalEvent le;
        if (bridge_due && bridge.poll_event(le)) {
            pending.active = true;
            pending.id = ++event_seq;
            pending.type = le.type;
            pending.arg = le.arg;
            pending.first = pending.last = now;
            const auto ep = make_event(session, pending.id, static_cast<EventType>(pending.type), pending.arg);
            net_->send(&ep, sizeof(ep));
            if (le.type == static_cast<uint8_t>(EventType::NewGame)) {
                log(std::string("Sent new-game request (") + difficulty_name(le.arg) + ") to the other player.");
            } else {
                log("Sent event " + std::to_string(le.type) + " to the other player.");
            }
        }
        if (pending.active) {
            if (now - pending.first > seconds(10)) {
                pending.active = false;
                log("The other player never confirmed that request (is their game running re7mp?).");
            } else if (now - pending.last >= milliseconds(250)) {
                pending.last = now;
                const auto ep = make_event(session, pending.id, static_cast<EventType>(pending.type), pending.arg);
                net_->send(&ep, sizeof(ep));
            }
        }

        watch_step("messages from the game");
        // 1c. Reliable messages (chat, pings, item events...) from the Lua script -> peer, resent until acked.
        after_reconnect();  // (13.110) before anything newer
        std::vector<LocalMessage> lms;
        const bool new_messages = bridge_due && bridge.poll_messages(lms);
        if (uint64_t n = 0; bridge_due && bridge.script_got(session, n) && inbox.got(n)) inbox_dirty = true;  // (13.135) the next ones
        if (new_messages) {
            for (auto& lm : lms) {
                if (lm.kind == kMsgMark) lm.payload = std::to_string(my_slot());  // (13.9998) only the launcher knows which place this player has
                rec_message(RecDir::Out, my_slot(), lm.kind, lm.payload);
                // (13.55) a "once" kind (a VR player's hands): sent and forgotten. Waiting for its answer, 15 a second would push real messages out of pending_msgs on a bad link
                if (bridge.routes().once.count(lm.kind)) {
                    const auto& rt = bridge.routes();
                    send_message_packet(*net_, session, ++msg_seq, lm.kind, lm.payload);
                    ++st.messages_sent;
                    if (hub_with_extras() && (rt.all.count(lm.kind) || rt.fwd.count(lm.kind) || rt.live.count(lm.kind)))
                        for (uint64_t x : steam_->extra_ids())
                            if (lobby.has(x)) {
                                ToOnePlayer one(*steam_, x);
                                send_message_packet(one, session, ++msg_seq, lm.kind, lm.payload);
                            }
                    continue;
                }
                if (pending_msgs.size() >= kMaxPendingMessages) {
                    // (12.106) one line per 5 s with the count, not one line per dropped message
                    ++dropped_msgs;
                    if (now - dropped_logged >= seconds(5)) {
                        log("Too many unconfirmed messages: dropped " + std::to_string(dropped_msgs) + " of the oldest (the other player is not confirming).");
                        dropped_logged = now;
                        dropped_msgs = 0;
                    }
                    pending_msgs.pop_front();
                }
                PendingMessage pm;
                pm.id = ++msg_seq;
                pm.kind = lm.kind;
                pm.payload = std::move(lm.payload);
                pm.first = pm.last = pm.born = now;
                send_message_packet(*net_, session, pm.id, pm.kind, pm.payload);
                const uint16_t sent_kind = pm.kind;
                const std::string sent_payload = pm.payload;
                pending_msgs.push_back(std::move(pm));
                ++st.messages_sent;
                if (lobby.i_host() && bridge.routes().fwd.count(sent_kind)) log_world(sent_kind, sent_payload);  // (13.31)
                // (13.30) the host's word for everyone (or a world change of its own) goes to players 3 and 4 too
                if (hub_with_extras() && (bridge.routes().all.count(sent_kind) || bridge.routes().fwd.count(sent_kind) || bridge.routes().live.count(sent_kind)))
                    for (uint64_t x : steam_->extra_ids())
                        if (lobby.has(x)) queue_extra(x, sent_kind, sent_payload);
            }
        }
        // (10.12) The 15 s retry clock only runs while the other player is reachable (a packet from them in the last 6 s). The old clock
        // started when the script handed the message over, so health/version messages queued while the link was still coming up (Steam relay,
        // a save being copied, the other game loading) were reported as "never confirmed" although nobody could have confirmed them yet.
        // They now wait for the link, with a 3-minute hard limit.
        const bool link_up = last_any != Clock::time_point{} && now - last_any < seconds(6);
        if (link_up != rec_link) {  // (13.9998)
            rec_link = link_up;
            rec_.link(link_up, now);
        }
        int resent_this_pass = 0;
        for (auto it = pending_msgs.begin(); it != pending_msgs.end();) {
            if (!link_up && now - it->born <= seconds(180)) {
                it->first = now;  // not reachable: the clock stands still and nothing is resent into the void
                ++it;
            } else if (now - it->first > seconds(15) || now - it->born > seconds(180)) {
                log("A message (kind " + std::to_string(it->kind) + ") was never confirmed by the other player" +
                    (link_up ? "." : " (the link to them was down)."));
                it = pending_msgs.erase(it);
            } else {
                // (12.106, "too many unconfirmed messages ... destroying the connection") every unconfirmed message was sent again 4 times a second: with dozens
                // waiting that is hundreds of packets a second into a link that is already struggling. Now the wait doubles with each try (0.25, 0.5, 1, 2 s, then
                // every 2 s), and at most 16 are sent again per pass.
                const int tries = it->tries;
                const auto wait = milliseconds(250 * (1 << std::min(tries, 3)));
                if (now - it->last >= wait && resent_this_pass < 16) {
                    it->last = now;
                    ++it->tries;
                    ++resent_this_pass;
                    send_message_packet(*net_, session, it->id, it->kind, it->payload);
                }
                ++it;
            }
        }

        // (13.30) players 3 and 4: what they have not confirmed is sent again (the same growing wait as for the first joiner), dropped after 15 s of tries
        if (steam_ && !extra_pending.empty()) {
            int resent = 0;
            for (auto qi = extra_pending.begin(); qi != extra_pending.end();) {
                if (!lobby.has(qi->first)) { qi = extra_pending.erase(qi); continue; }
                ToOnePlayer one(*steam_, qi->first);
                auto& q = qi->second;
                const auto hd = extra_heard.find(qi->first);  // (13.31) link down (nothing from them for 6 s): the clock stands still, nothing is sent into the void
                const bool up = hd != extra_heard.end() && now - hd->second < seconds(6);
                for (auto it = q.begin(); it != q.end();) {
                    if (!up && now - it->born <= seconds(180)) { it->first = now; ++it; continue; }
                    if (now - it->first > seconds(15) || now - it->born > seconds(180)) { it = q.erase(it); continue; }
                    const auto wait = milliseconds(250 * (1 << std::min(it->tries, 3)));
                    if (now - it->last >= wait && resent < 16) {
                        it->last = now;
                        ++it->tries;
                        ++resent;
                        send_message_packet(one, session, it->id, it->kind, it->payload);
                    }
                    ++it;
                }
                ++qi;
            }
        }
        // (13.27) a player 3 or 4 who just arrived gets our name now (the repeat is every 2 s: their "other player" had no name until then)
        if (bridge_due && hub_with_extras()) {
            for (uint64_t x : steam_->extra_ids())
                if (steam_->extra_connected(x) && named_extras.insert(x).second) {
                    name_dirty_ = true;
                    for (const auto& w : world_log) queue_extra(x, w.first, w.second);  // (13.31) what happened before they came, in order
                }
        }
        watch_step("the team and the other players");
        // (13.28) my own team state from the script (it writes it only in a lobby of 3 or 4) -> the host, or from the host -> everyone
        LocalTeam lt;
        if (bridge_due && bridge.poll_team(lt) && lobby_peer_ != 0) {
            std::string my_name;
            {
                std::lock_guard<std::mutex> g(mu_);
                my_name = name_;
            }
            const auto pp = make_peer_state(session, lobby.self(), lobby.i_host() ? 1 : 0, my_name, lt.hp, lt.max, lt.down, lt.dead);
            net_->send(&pp, sizeof(pp));
            if (lobby.i_host()) to_extras(&pp, sizeof(pp));
            rec_team_at = now;  // (13.9998)
            rec_.team(my_slot(), lt.hp, lt.max, lt.down, lt.dead, now);
        }
        if (bridge_due && (team_dirty || (team_live && now - team_written >= seconds(1)))) {
            std::vector<FileBridge::TeamOut> out;
            for (auto it = team_seen.begin(); it != team_seen.end();) {
                const uint64_t tid = it->first;
                if (now - it->second.at > seconds(5) || (lobby.i_host() && !lobby.has(tid))) { it = team_seen.erase(it); continue; }
                FileBridge::TeamOut o;
                o.slot = lobby.i_host() ? slot_of(tid) : it->second.slot;
                o.name = it->second.name;
                o.hp = it->second.hp;
                o.max = it->second.max;
                o.down = it->second.down;
                o.dead = it->second.dead;
                o.age_ms = std::chrono::duration_cast<milliseconds>(now - it->second.at).count();
                out.push_back(std::move(o));
                ++it;
            }
            std::string me;  // (13.47)
            {
                std::lock_guard<std::mutex> g(mu_);
                me = name_;
            }
            bridge.publish_team(++team_seq, out, me);
            team_written = now;
            team_dirty = false;
            team_live = !out.empty();
        }
        // (13.26) the peers file: on news, and every second while it lists anyone (so a player who went quiet drops out after 3 s)
        if (bridge_due && (peers_dirty || (peers_live && now - peers_written >= seconds(1)))) {
            std::vector<FileBridge::PeerOut> out;
            for (auto it = peers_seen.begin(); it != peers_seen.end();) {
                if (now - it->second.at > seconds(3)) { it = peers_seen.erase(it); continue; }
                // (13.27) not the player already in re7mp_in.json (an extra that took the primary slot), nor the host, nor one the host's lobby dropped
                const uint64_t pid = it->first;
                if (pid == lobby_peer_ || pid == lobby.host() || (lobby.i_host() && !lobby.has(pid))) { it = peers_seen.erase(it); continue; }
                FileBridge::PeerOut o;
                o.slot = lobby.i_host() ? slot_of(pid) : it->second.slot;
                o.name = it->second.name;
                o.pose = it->second.pose;
                o.age_ms = std::chrono::duration_cast<milliseconds>(now - it->second.at).count();
                out.push_back(std::move(o));
                ++it;
            }
            bridge.publish_peers(++peers_seq, out);
            peers_written = now;
            peers_dirty = false;
            peers_live = !out.empty();
        }

        watch_step("enemies from the game");
        // 1f. Enemy snapshot from the Lua script (the host's game writes it) -> peer. Latest wins, never resent.
        LocalState lst;
        if (bridge_due && bridge.poll_state(lst)) {
            const auto sp = encode_state(session, ++state_seq, lst.payload);
            if (!sp.empty() && net_->send(sp.data(), sp.size())) ++st.states_sent;
            if (!sp.empty()) to_extras(sp.data(), sp.size());  // (13.26) their enemy copies follow the host's enemies too
            rec_.enemies(RecDir::Out, lst.payload, now);  // (13.9998)
        }
        if (now - rec_look >= milliseconds(100)) {  // (13.9998) what this game shows (4 times a second), and whether my place in the lobby changed
            rec_look = now;
            std::string seen;
            if (bridge.poll_see(seen)) rec_.see(seen, now);
            if (const int s = my_slot(); s != rec_slot) rec_.slot(rec_slot = s, now);
            rec_.players(static_cast<int>(lobby.size()));
        }

        watch_step("co-op saves and bug reports");
        // 1e. Co-op saves: notice a finished save, send it in pieces, and pump a transfer already under way.
        const bool reachable = last_any != Clock::time_point{} && now - last_any < seconds(6);
        // 1d. (9.42) Tell the other player's re7mp.exe which Steam account this PC's saves belong to: once it is reachable, again after a
        // break in the connection, and every minute (it may have been restarted without us noticing). It is a reliable message of its
        // own kind, never shown to the script; the other exe consumes it.
        // (12.118) a bug report filed here: its short message to the other player's launcher (reliable, like the lobby record)
        auto send_bug_word = [&](const std::string& text) {  // (13.66: was the body of the loop below)
            if (!valid_payload(text)) return;
            PendingMessage pm;
            pm.id = ++msg_seq;
            pm.kind = kMsgBug;
            pm.payload = text;
            pm.first = pm.last = pm.born = now;
            send_message_packet(*net_, session, pm.id, pm.kind, pm.payload);
            pending_msgs.push_back(std::move(pm));
        };
        if (const std::string w = link_log.take_word(); !w.empty()) {  // (13.138) a silence is over: what it looked like from here
            PendingMessage pm;
            pm.id = ++msg_seq;
            pm.kind = kMsgLink;
            pm.payload = w;
            pm.first = pm.last = pm.born = now;
            send_message_packet(*net_, session, pm.id, pm.kind, pm.payload);
            pending_msgs.push_back(std::move(pm));
        }
        {   // (13.66) how far the files are, for the bar
            std::vector<BugCount> counts;
            std::string asked;
            {
                std::lock_guard<std::mutex> g(mu_);
                asked.swap(bug_asked_);
                if (reachable) counts.swap(bug_counts_);
            }
            if (!asked.empty()) bug_get.ask(asked, now);
            for (const auto& c : counts) {
                bug_put.ask(c.id, now);
                bug_put.begin(c.id, c.files, c.bytes, now);
                send_bug_word(bug_files_message(c.id, c.files, c.bytes));
            }
            bug_get.tick(now, reachable);
            bug_put.tick(now, reachable);
            st.bug_in = bug_get.view();
            st.bug_out = bug_put.view();
        }
        {
            // (13.8) kept until the other launcher is there: sent while the link was down, the note ran out after 3 minutes and their files never came
            std::vector<std::string> out;
            if (reachable) {
                std::lock_guard<std::mutex> g(mu_);
                out.swap(bug_out_);
            }
            if (!out.empty()) log("Bug report: the other player's launcher is there and was asked for its files.");
            for (const auto& bm : out) send_bug_word(bm);
        }
        // (12.119) THE FILES OF A BUG REPORT go to the launcher that filed it, one after another, with the save transfer's packets (FileBegin / Chunk / End,
        // reliable on both links). Slot kBugSlot marks them, so a receiver never takes one for a save; the label is "bug|<report id>|<file name>". At most
        // 16 pieces (128 KB) a pass, so the game's own packets keep flowing.
        if (!bug_send && reachable) {
            std::lock_guard<std::mutex> g(mu_);
            if (!bug_files_out_.empty()) {
                bug_send = std::make_unique<OutFile>();
                bug_send->id = ++file_seq;
                bug_send->slot = kBugSlot;
                bug_send->label = ("bug|" + bug_files_out_.front().id + "|" + bug_files_out_.front().name).substr(0, 250);
                bug_send->data.assign(bug_files_out_.front().data.begin(), bug_files_out_.front().data.end());
                bug_send->crc = crc32(bug_send->data.data(), bug_send->data.size());
                bug_send->started = now;
                bug_files_out_.erase(bug_files_out_.begin());
            }
        }
        if (bug_send) {
            OutFile& o = *bug_send;
            if (!reachable) {
                o.begun = false;
                o.offset = 0;
                o.started = now;  // (13.8) the 3 minutes count only while the link is up; it starts again when they are back
            } else {
                bool ok = true;
                if (!o.begun) {
                    const auto b = encode_file_begin(session, o.id, static_cast<uint32_t>(o.data.size()), o.crc, static_cast<uint16_t>(o.slot), o.label);
                    ok = net_->send(b.data(), b.size());
                    o.begun = ok;
                }
                // (12.136, 13 Dec: the host's launcher wrote "Steam: sending failed (Steam's answer 25)" ~460 times while a bug report went across) 25 is Steam's
                // "limit exceeded": 16 pieces of 8 KB every pass filled its send queue, and the game's own packets were refused with them. One piece every
                // kBugPieceGap (~130 KB/s, under Steam's default send rate), and a longer wait after a refused one.
                constexpr auto kBugPieceGap = milliseconds(60);
                constexpr auto kBugRefusedWait = milliseconds(250);
                if (ok && o.begun && o.offset < o.data.size() && now >= o.next_piece) {
                    const size_t n = std::min(kFileChunkBytes, o.data.size() - o.offset);
                    const auto c = encode_file_chunk(session, o.id, static_cast<uint32_t>(o.offset), o.data.data() + o.offset, n);
                    if (net_->send(c.data(), c.size())) { o.offset += n; o.next_piece = now + kBugPieceGap; o.started = now; bug_put.part(o.offset, now); }  // (13.66) the 3 minutes count without progress: at 133 KB/s a file over 24 MB never arrived
                    else { ok = false; o.next_piece = now + kBugRefusedWait; }
                }
                if (o.begun && o.offset >= o.data.size()) {
                    const auto e = make_file_end(session, o.id);
                    if (net_->send(&e, sizeof(e))) {
                        log("Bug report: sent " + o.label.substr(o.label.rfind('|') + 1) + " (" + std::to_string(o.data.size() / 1024) + " KB) to the other player's launcher.");
                        bug_put.file_over(o.data.size(), true, now);  // (13.66)
                        if (bug_put.view().state != BugView::Moving) send_bug_word(bug_end_message(bug_put.id(), bug_put.view().file));
                        bug_send.reset();
                    }
                }
            }
            if (bug_send && now - bug_send->started > seconds(180)) {
                log("Bug report: gave up sending a file to the other player (the connection was too slow or down).");
                bug_put.file_over(bug_send->data.size(), false, now);  // (13.66)
                if (bug_put.view().state != BugView::Moving) send_bug_word(bug_end_message(bug_put.id(), bug_put.view().file));
                bug_send.reset();
            }
        }
        watch_step("the lobby");
        // (12.116) the lobby record: every 5 s while the other player is reachable, and at once after a change
        if (!loop_mode) {
            // ---- (13.24) the lobby for up to 4, Kick, and the host leaving (peers.hpp; design in docs/superpowers/specs) ----
            if (steam_ && steam_->peer_id() != lobby_peer_) {  // the hub took its first friend, a freed slot went to the next one, or we follow a new host
                // (13.27) the old first joiner's name goes with them: it was written onto the new one (set_name below) until their own name
                // arrived, up to 2 s; the private lobby simulator caught Ben passed on to the others as "Ann" after Ann was kicked
                if (lobby_peer_ != 0) st.remote_name.clear();
                lobby_peer_ = steam_->peer_id();
                roster_send_now = lobby_send_now = true;
                name_dirty_ = true;  // and ours goes to them at once
            }
            if (steam_) {
                uint64_t from = 0;
                std::vector<uint8_t> d;
                // (13.138) A SCRIPT MESSAGE FROM PLAYER 3 OR 4. Which kinds travel where is known only once this PC's own script has written its lists. Until then such a message was confirmed and thrown away, so it was
                // lost for good (found by a test that failed by chance: at alpha 93 and four times before). It waits now, in order, as the first joiner's does in the inbox.
                const auto take_extra = [&](uint64_t from, uint32_t xid, uint16_t xk, std::string xp) {
                    const auto& rt = bridge.routes();
                    const bool fwd = rt.fwd.count(xk) > 0;
                    const bool live = rt.live.count(xk) > 0;  // (13.34)
                    if (!fwd && !live && !rt.up.count(xk)) return;
                    InMessage im;
                    im.id = xid;
                    im.kind = xk;
                    fair_chat(xk, xp);  // (13.134)
                    im.payload = xp;
                    rec_message(RecDir::In, slot_of(from), xk, xp);  // (13.9998)
                    inbox_add(std::move(im));
                    ++st.messages_received;
                    if (fwd || live) {
                        if (fwd) log_world(xk, xp);  // (13.31; 13.34: a live one is not kept for later)
                        relay_to_joiners(from, xk, xp);
                    }
                };
                while (bridge.routes().have && !extra_early.empty()) {
                    EarlyMessage e = std::move(extra_early.front());
                    extra_early.pop_front();
                    if (lobby.i_host() && lobby.has(e.from)) take_extra(e.from, e.id, e.kind, std::move(e.payload));
                }
                while (steam_->recv_extra(from, d)) {  // players 3 and 4: the lobby's messages, and (13.26) their pose; nothing else yet
                    extra_heard[from] = Clock::now();  // (13.31)
                    if (peek_type(d.data(), d.size()) == static_cast<int>(PacketType::PeerState)) {  // (13.28)
                        PeerStatePacket xst;
                        if (decode_peer_state(d.data(), d.size(), xst)) team_heard(from, xst);
                        continue;
                    }
                    if (peek_type(d.data(), d.size()) == static_cast<int>(PacketType::Position)) {
                        PositionPacket xpos;
                        extra_pose_at = Clock::now();  // (13.66)
                        if (decode_position(d.data(), d.size(), xpos)) member_pose(from, xpos, true);
                        continue;
                    }
                    if (peek_type(d.data(), d.size()) == static_cast<int>(PacketType::MessageAck)) {  // (13.30) they confirmed one of the host's
                        AckPacket xa;
                        if (decode_message_ack(d.data(), d.size(), xa)) {
                            auto& q = extra_pending[from];
                            for (auto it = q.begin(); it != q.end(); ++it)
                                if (it->id == xa.id) { q.erase(it); break; }
                        }
                        continue;
                    }
                    if (peek_type(d.data(), d.size()) == static_cast<int>(PacketType::Seed)) {  // (13.66)
                        seed_packet(from, d.data(), d.size());
                        continue;
                    }
                    if (peek_type(d.data(), d.size()) == static_cast<int>(PacketType::Voice)) {  // (13.207)
                        voice_heard(from, d.data(), d.size());
                        continue;
                    }
                    uint32_t xs = 0, xid = 0;
                    uint16_t xk = 0;
                    std::string xp;
                    if (peek_type(d.data(), d.size()) != static_cast<int>(PacketType::Message) || !decode_message(d.data(), d.size(), xs, xid, xk, xp)) continue;
                    const auto xack = make_message_ack(session, xid);  // acked, or their exe sends it again and again
                    steam_->send_to(from, &xack, sizeof(xack));
                    if (xk == kMsgLobby) {
                        uint32_t ep = 0;
                        uint64_t hid = 0, sid = 0;
                        std::string nm2;
                        bool answer = false;
                        if (parse_lobby_text(xp, ep, hid, sid, nm2) && sid == from) {
                            const size_t before = lobby.size();
                            if (lobby.heard(ep, hid, sid, fair_name(sid, nm2), answer)) lobby_changed("the lobby agreed on it");
                            if (answer || lobby.size() != before) roster_send_now = true;
                        }
                    } else if (xk == kMsgRoster && xp == kRosterHello) {
                        if (v2_peers.insert(from).second) roster_send_now = seed_send_now = true;
                    } else if (xk == kMsgSeed) {  // (13.55)
                        seed_heard(from, xp);
                    } else if (xk == kMsgHours) {  // (13.88)
                        hours_heard(from, xp);
                    } else if (xk == kMsgTrophies) {  // (13.185)
                        trophies_heard(from, xp);
                    } else if (xk == kMsgCard) {  // (13.129)
                        card_heard(from, xp);
                    } else if (xk == kMsgProfile) {  // (13.143)
                        profile_heard(from, xp);
                    } else if (xk == kMsgProfileMore) {  // (13.149)
                        profile_more_heard(from, xp);
                    } else if (xk == kMsgSticks) {  // (13.147)
                        sticks_heard(from, xp);
                    } else if (xk == kMsgPass) {  // (13.133)
                        pass_heard(from, xp);
                    } else if (xk == kMsgWitness) {  // (13.130)
                        witness_heard(from, xp);
                    } else if (lobby.i_host() && lobby.has(from) && xk < 65000) {
                        // (13.30) step 4a: a script message from player 3 or 4. Taken once (they send it again until confirmed); a report ("up") goes to the
                        // host's script only, a world change ("fwd") to the host's script and on to the other joiners; anything else stays dropped
                        auto& seen = extra_seen[from];
                        if (!seen.first.insert(xid).second) continue;
                        seen.second.push_back(xid);
                        if (seen.second.size() > 256) {
                            seen.first.erase(seen.second.front());
                            seen.second.pop_front();
                        }
                        if (bridge.routes().have) take_extra(from, xid, xk, std::move(xp));
                        else {  // (13.138)
                            if (extra_early.size() >= 1000) extra_early.pop_front();
                            extra_early.push_back({from, xid, xk, std::move(xp)});
                        }
                    }
                }
                uint64_t gone = 0;
                while (steam_->take_left(gone)) {
                    const std::string who = lobby.name_of(gone);
                    v2_peers.erase(gone);
                    named_extras.erase(gone);  // (13.27) named again at once if they come back
                    extra_pending.erase(gone);  // (13.30) nothing waits for someone who left; their ids start again if they come back
                    extra_seen.erase(gone);
                    extra_heard.erase(gone);  // (13.31)
                    seed_out.left(gone);  // (13.66)
                    extra_recent.erase(gone);
                    if (lobby.left(gone)) lobby_changed(who + " left");
                    else log("Lobby: " + who + " left.");
                    roster_send_now = true;
                }
            }
            {   // Kick (the host only; two players too)
                std::vector<uint64_t> want;
                {
                    std::lock_guard<std::mutex> g(mu_);
                    want.swap(kick_req_);
                }
                for (uint64_t id : want) {
                    if (!lobby.i_host() || id == lobby.self() || !lobby.has(id)) {
                        log("Lobby: only the host can remove a player, and only one who is in the lobby.");
                        continue;
                    }
                    send_one(id, kMsgKick, kick_text(id));
                    kicks_due.emplace_back(id, now + seconds(1));
                    log("Lobby: removing " + lobby.name_of(id) + " from the game...");
                }
                for (size_t i = 0; i < kicks_due.size();) {
                    if (now < kicks_due[i].second) { ++i; continue; }
                    const uint64_t id = kicks_due[i].first;
                    kicks_due.erase(kicks_due.begin() + static_cast<std::ptrdiff_t>(i));
                    const std::string who = lobby.name_of(id);
                    if (steam_) steam_->ban(id);
                    else if (tcp_ && id == lobby_peer_) tcp_->kick();
                    v2_peers.erase(id);
                    lobby.left(id);
                    roster_send_now = true;
                    log("Lobby: " + who + " was removed from the game. They cannot come back until you press Stop.");
                }
            }
            // The host gone for kHostGoneMs (a joiner): the next host from the host's last roster takes over (the lowest id when there was none). In a
            // two-player game that is you, and your game goes on as the host; if they come back they join you.
            if (!lobby.i_host() && lobby_peer_ != 0 && lobby.host() == lobby_peer_ && last_any != Clock::time_point{} &&
                now - last_any > milliseconds(kHostGoneMs) && now - host_switch_at > milliseconds(kHostGoneMs)) {
                const std::string who = lobby.name_of(lobby.host());
                v2_peers.erase(lobby.host());
                lobby.left(lobby.host());
                host_switch_at = now;
                lobby_changed(who + " (the host) left the game");
                roster_send_now = lobby_send_now = true;
            }
            // Over Steam everybody talks to the host: follow it when it changed (handed on, or the host left). A two-player game never needs this.
            if (steam_) {
                const uint64_t h = lobby.host();
                if (h == lobby.self()) {
                    if (!steam_->hub() && lobby.size() > 2) {  // we host a lobby of 3 or 4 now: the others come to us
                        steam_->set_hub(true, kMaxPlayers - 1);
                        std::vector<uint64_t> others;
                        for (const auto& m : lobby.members()) if (m.id != lobby.self()) others.push_back(m.id);
                        if (!lobby.has(steam_->peer_id()) && !others.empty()) steam_->retarget(others[0]);  // our old partner (the old host) is gone
                        for (uint64_t id : others) steam_->expect(id);
                        lobby_peer_ = steam_->peer_id();
                        host_switch_at = now;
                        roster_send_now = true;
                        log("Lobby: you host the lobby now; the other players are coming over to you.");
                    }
                } else if (h != steam_->peer_id() && lobby.has(h)) {
                    if (steam_->hub()) steam_->set_hub(false, 1);
                    steam_->retarget(h);
                    lobby_peer_ = h;
                    host_switch_at = now;
                    lobby_send_now = true;
                    log("Lobby: going over to " + lobby.name_of(h) + ", the host now.");
                }
            }
            // The roster (the host, to every exe that can read it): who is in, who hosts, and who hosts NEXT (picked at random, kept while still here)
            if (lobby.i_host() && !v2_peers.empty() && (roster_send_now || now - roster_sent_at >= seconds(5))) {
                roster_send_now = false;
                roster_sent_at = now;
                std::vector<uint64_t> cand;
                for (const auto& m : lobby.members()) if (m.id != lobby.self() && v2_peers.count(m.id)) cand.push_back(m.id);
                if (std::find(cand.begin(), cand.end(), lobby.next_host()) == cand.end()) lobby.set_next_host(pick_next_host(cand, next_rng));
                Roster r;
                r.epoch = lobby.epoch();
                r.host = lobby.host();
                r.next = lobby.next_host();
                for (const auto& m : lobby.members()) r.members.push_back({m.id, m.name});
                const std::string text = roster_text(r);
                for (uint64_t id : v2_peers) if (lobby.has(id)) send_one(id, kMsgRoster, text);
            }
            if (give_host_req_.exchange(false)) {
                std::string why;
                const uint64_t to = lobby_peer_;
                if (lobby.transfer(to, why)) {
                    lobby_changed("you handed it on");
                    lobby_send_now = true;
                } else {
                    log("Lobby: could not hand the host role on: " + why + ".");
                }
            }
            if (reachable && (lobby_send_now || now - lobby_sent_at >= seconds(5))) {
                lobby_send_now = false;
                lobby_sent_at = now;
                std::string my_name;
                {
                    std::lock_guard<std::mutex> g(mu_);
                    my_name = name_;
                }
                lobby.set_my_name(my_name);
                PendingMessage pm;
                pm.id = ++msg_seq;
                pm.kind = kMsgLobby;
                pm.payload = lobby_text(lobby.epoch(), lobby.host(), lobby.self(), my_name);
                pm.first = pm.last = pm.born = now;
                send_message_packet(*net_, session, pm.id, pm.kind, pm.payload);
                if (steam_) for (uint64_t x : steam_->extra_ids()) send_one(x, kMsgLobby, pm.payload);  // (13.24) the lobby's other players
                pending_msgs.push_back(std::move(pm));
                // (13.55) with the lobby record: the seeds, when there is news or every 20 s
                SeedNote mine;
                {
                    std::lock_guard<std::mutex> g(mu_);
                    mine = seed_note_;
                }
                SeedNote& kept = seeds[lobby.self()];
                if (kept.state != mine.state || kept.seed != mine.seed || kept.fingerprint != mine.fingerprint) seed_send_now = true;
                kept = mine;
                if (!mine.state.empty() && (seed_send_now || now - seed_sent_at >= seconds(20))) {
                    seed_send_now = false;
                    seed_sent_at = now;
                    std::vector<uint64_t> to{lobby_peer_};
                    if (steam_) for (uint64_t x : steam_->extra_ids()) to.push_back(x);
                    for (uint64_t id : to) {
                        send_one(id, kMsgSeed, seed_msg_text(lobby.self(), mine));
                        if (lobby.i_host())
                            for (const auto& kv : seeds)
                                if (kv.first != id && kv.first != lobby.self() && lobby.has(kv.first) && !kv.second.state.empty()) send_one(id, kMsgSeed, seed_msg_text(kv.first, kv.second));
                    }
                }
                {   // (13.88) the hours: on news, else once a minute
                    int mine_m = -1;
                    {
                        std::lock_guard<std::mutex> g(mu_);
                        mine_m = my_minutes_;
                        if (my_trophies_.got >= 0) trophies[lobby.self()] = my_trophies_;
                    }
                    if (mine_m >= 0) minutes[lobby.self()] = mine_m;
                    if (hours_send_now || now - hours_sent_at >= seconds(60)) {
                        hours_send_now = false;
                        hours_sent_at = now;
                        std::vector<uint64_t> to{lobby_peer_};
                        if (steam_) for (uint64_t x : steam_->extra_ids()) to.push_back(x);
                        for (uint64_t id : to)
                            for (const auto& kv : minutes)
                                if (kv.first != id && (kv.first == lobby.self() || (lobby.i_host() && lobby.has(kv.first)))) send_one(id, kMsgHours, hours_text(kv.first, kv.second));
                        for (uint64_t id : to)  // (13.185)
                            for (const auto& kv : trophies)
                                if (kv.first != id && (kv.first == lobby.self() || (lobby.i_host() && lobby.has(kv.first)))) send_one(id, kMsgTrophies, trophies_text(kv.first, kv.second));
                    }
                }
                {   // (13.129) the rank cards
                    ShownCard my;
                    {
                        std::lock_guard<std::mutex> g(mu_);
                        my = my_card_;
                        if (my_profile_.have && profiles[lobby.self()] != my_profile_) profiles[lobby.self()] = my_profile_, cards_send_now = true;  // (13.143)
                        if (passes[lobby.self()] != my_pass_) passes[lobby.self()] = my_pass_, cards_send_now = true;
                    }
                    if (my.have && cards[lobby.self()] != my) {
                        if (cards[lobby.self()].tape != my.tape || cards[lobby.self()].worn != my.worn || cards[lobby.self()].rank != my.rank) cards_send_now = true;  // (the minutes alone can wait)
                        cards[lobby.self()] = my;
                    }
                    if ((cards_send_now && now - cards_sent_at >= seconds(1)) || now - cards_sent_at >= seconds(30)) {
                        cards_send_now = false;
                        cards_sent_at = now;
                        std::vector<uint64_t> to{lobby_peer_};
                        if (steam_) for (uint64_t x : steam_->extra_ids()) to.push_back(x);
                        for (uint64_t id : to)
                            for (const auto& kv : cards)
                                if (kv.second.have && kv.first != id && (kv.first == lobby.self() || (lobby.i_host() && lobby.has(kv.first)))) send_one(id, kMsgCard, card_text(kv.first, kv.second));
                        for (uint64_t id : to)  // (13.143)
                            for (const auto& kv : profiles)
                                if (kv.second.have && kv.first != id && (kv.first == lobby.self() || (lobby.i_host() && lobby.has(kv.first)))) send_one(id, kMsgProfile, profile_text(kv.first, kv.second));
                        for (uint64_t id : to)  // (13.149) also an empty one: a badge can not be lost, but who is no creator any more shows fewer
                            for (const auto& kv : profiles)
                                if (kv.second.have && kv.first != id && (kv.first == lobby.self() || (lobby.i_host() && lobby.has(kv.first)))) send_one(id, kMsgProfileMore, profile_more_text(kv.first, kv.second));
                        for (uint64_t id : to)  // (13.147)
                            for (const auto& kv : profiles)
                                if (kv.second.have_sticks && kv.first != id && (kv.first == lobby.self() || (lobby.i_host() && lobby.has(kv.first)))) send_one(id, kMsgSticks, sticks_text(kv.first, kv.second.sticks));
                        for (uint64_t id : to)  // (13.133)
                            for (const auto& kv : passes)
                                if (!kv.second.empty() && kv.first != id && (kv.first == lobby.self() || (lobby.i_host() && lobby.has(kv.first)))) send_one(id, kMsgPass, pass_text(kv.first, kv.second));
                    }
                }
                if (now - witness_asked_at >= seconds(10)) {  // (13.130) who saw it too?
                    std::vector<std::string> ask;
                    {
                        std::lock_guard<std::mutex> g(mu_);
                        ask = wit_ask_;
                    }
                    if (!ask.empty()) {
                        witness_asked_at = now;
                        std::vector<uint64_t> to{lobby_peer_};
                        if (steam_) for (uint64_t x : steam_->extra_ids()) to.push_back(x);
                        for (uint64_t id : to) send_one(id, kMsgWitness, witness_text(true, ask));
                    }
                }
                if (!lobby.i_host()) send_one(lobby_peer_, kMsgRoster, kRosterHello);  // (13.24) "this exe takes rosters and kicks" (an older host's script drops it)
            }
            if (!st.remote_name.empty()) lobby.set_name(lobby_peer_, st.remote_name);  // (13.27) not blanked while the new one's name is on its way
            st.i_am_host = lobby.i_host();
            st.can_give_host = lobby.i_host() && lobby.peer_seen() && reachable;
            st.give_to = lobby.name_of(lobby_peer_);
            std::string line;
            for (const auto& m : lobby.members()) {
                if (!line.empty()) line += ",   ";
                line += (m.id == lobby.self() ? std::string("You") : lobby.name_of(m.id));
                if (m.id == lobby.host()) line += " (host)";
                else if (m.id != lobby.self() && !m.seen) line += reachable ? " (older version: the lobby is off)" : " (not here)";
            }
            st.lobby_line = line;
            // (12.117) the launcher lists the players one per row (the host first)
            st.lobby_rows.clear();
            st.lobby_who.clear(), st.lobby_voice.clear();
            st.lobby_cards.clear();  // (13.129)
            st.lobby_profiles.clear(), st.lobby_minutes.clear(), st.lobby_trophies.clear();  // (13.143)
            for (auto it = profiles.begin(); it != profiles.end();) it = it->first != lobby.self() && !lobby.has(it->first) ? profiles.erase(it) : std::next(it);
            st.lobby_passes.clear();  // (13.133)
            for (auto it = passes.begin(); it != passes.end();) it = it->first != lobby.self() && !lobby.has(it->first) ? passes.erase(it) : std::next(it);
            for (auto it = cards.begin(); it != cards.end();) it = it->first != lobby.self() && !lobby.has(it->first) ? cards.erase(it) : std::next(it);
            for (auto it = minutes.begin(); it != minutes.end();) it = it->first != lobby.self() && !lobby.has(it->first) ? minutes.erase(it) : std::next(it);  // (13.88)
            for (auto it = trophies.begin(); it != trophies.end();) it = it->first != lobby.self() && !lobby.has(it->first) ? trophies.erase(it) : std::next(it);
            st.lobby_ids.clear();  // (13.24) the same order: who a row's Kick removes (0 = no Kick on that row)
            st.seed_text.clear();  // (13.55)
            st.seed_clash = false;
            for (auto it = seeds.begin(); it != seeds.end();)  // (13.60) who left is forgotten: back with another seed, or with an older launcher, the old word would still have counted
                it = it->first != lobby.self() && !lobby.has(it->first) ? seeds.erase(it) : std::next(it);
            for (int pass = 0; pass < 2; ++pass) {
                for (const auto& m : lobby.members()) {
                    if ((m.id == lobby.host()) != (pass == 0)) continue;
                    // (13.24) a lobby's other players (not the primary) are reachable when their own link is up
                    // (13.88) only the host has a link of its own to each of them: a joiner takes the others from the host's list (they read "Not connected" there until now)
                    const bool here = (steam_ && lobby.i_host() && m.id != lobby_peer_ && m.id != lobby.self()) ? steam_->extra_connected(m.id) : reachable;
                    const bool them_host = m.id == lobby.host() && m.id != lobby.self();
                    std::string row = (m.id == lobby.self() ? lobby.name_of(m.id) + " (you)" : lobby.name_of(m.id));
                    if (m.id == lobby.host()) row += them_host && !here ? "\tHost (not connected)" : "\tHost";
                    else if (m.id != lobby.self() && !here) row += "\tNot connected";
                    else if (m.id != lobby.self() && !m.seen) row += "\tJoined (older version)";
                    else row += "\tJoined";
                    if (m.id != lobby.self() && (here || (reachable && !lobby.i_host()))) {  // (13.55) their BioRand seed against mine (a joiner hears of the other joiners through the host)
                        const SeedNote mine = seeds[lobby.self()], theirs = seeds.count(m.id) ? seeds[m.id] : SeedNote{};
                        const SeedMatch sm = mine.state.empty() ? SeedMatch::NoSeeds : compare_seeds(mine, theirs);
                        const std::string note = seed_row_note(sm), text = seed_match_text(sm, lobby.name_of(m.id), mine, theirs);
                        if (!note.empty()) row += ", " + note;
                        if (!text.empty()) st.seed_text += (st.seed_text.empty() ? "" : "\n") + text;
                        if (seeds_clash(sm)) st.seed_clash = true;
                    }
                    if (const auto h = minutes.find(m.id); h != minutes.end()) row += "\t" + hours_shown(h->second);  // (13.88) the third column
                    st.lobby_rows.push_back(row);
                    st.lobby_voice.push_back(m.id);  // (13.208)
                    st.lobby_who.push_back(steam_ && !ip_lobby ? m.id : 0);
                    const auto card = cards.find(m.id);  // (13.129)
                    const auto pass = passes.find(m.id);  // (13.133)
                    st.lobby_passes.push_back(pass != passes.end() ? pass->second : std::string());
                    st.lobby_cards.push_back(card != cards.end() ? card->second : ShownCard{});
                    const auto prof = profiles.find(m.id);  // (13.143)
                    st.lobby_profiles.push_back(prof != profiles.end() ? prof->second : ShownProfile{});
                    st.lobby_minutes.push_back(minutes.count(m.id) ? minutes[m.id] : -1);
                    st.lobby_trophies.push_back(trophies.count(m.id) ? trophies[m.id] : Trophies{});
                    st.lobby_ids.push_back((lobby.i_host() && m.id != lobby.self()) ? m.id : 0);
                }
            }
            if (st.seed_text != seed_told) {  // (13.55) said once in the log each time it changes
                seed_told = st.seed_text;
                if (!seed_told.empty()) log((st.seed_clash ? "BIORAND SEEDS DO NOT MATCH: " : "BioRand: ") + seed_told);
            }
            {   // (13.66) for the windows: a joiner's offer, the host's list
                st.seed_get = seed_in.view();
                st.seed_host = lobby.i_host() ? std::string() : lobby.name_of(lobby.host());
                const SeedNote mine = seeds[lobby.self()], hosts = !lobby.i_host() && seeds.count(lobby.host()) ? seeds[lobby.host()] : SeedNote{};
                st.seed_host_none = !lobby.i_host() && reachable && hosts.state == "none" && (mine.state == "in" || mine.state == "unread");
                st.seed_send_text.clear();
                st.seed_rows.clear();
                st.seed_sending = lobby.i_host() && seed_out.busy();
                if (lobby.i_host() && mine.state == "in") {
                    const auto views = seed_out.view(now);
                    for (const auto& m : lobby.members()) {
                        if (m.id == lobby.self()) continue;
                        const SeedMatch sm = compare_seeds(mine, seeds.count(m.id) ? seeds[m.id] : SeedNote{});
                        SeedSendView v;
                        for (const auto& x : views) if (x.id == m.id) v = x;
                        const bool here = steam_ && m.id != lobby_peer_ ? steam_->extra_connected(m.id) : reachable;
                        if (sm == SeedMatch::Same || v.can || !here) seed_clash_since.erase(m.id);
                        else seed_clash_since.emplace(m.id, now);
                        if (!here) continue;
                        const bool old = seed_clash_since.count(m.id) && now - seed_clash_since[m.id] > seconds(25);
                        const std::string t = seed_send_text(v, sm, lobby.name_of(m.id), old);
                        if (!t.empty()) st.seed_send_text += (st.seed_send_text.empty() ? "" : "\n") + t;
                        const bool work = sm != SeedMatch::Same && (v.doing == SeedDoing::Checking || v.doing == SeedDoing::Arrived || v.doing == SeedDoing::Installing);
                        if (!t.empty()) st.seed_rows.push_back({t, sm != SeedMatch::Same && v.sending ? v.percent : -1, work});
                    }
                }
            }
            {   // (13.182) the rank cards on RE7's title screen: written when something changed, and once a minute (the script takes a file older than two minutes for that of a closed launcher)
                std::string list = title_cards_list(st.lobby_rows, st.lobby_cards), tapes;
                { std::lock_guard<std::mutex> tg(mu_); tapes = title_tapes_; }
                if (!tapes.empty()) list += ",\"tapes\":\"" + tapes + "\"";  // (13.185)
                if (list != title_cards.list || now - title_cards.at >= seconds(60)) {
                    title_cards.list = list, title_cards.at = now;
                    write_title_cards(title_cards.file, list, static_cast<int64_t>(std::time(nullptr)));
                }
            }
            st.host_steam_id = steam_ && !ip_lobby ? lobby.host() : 0;
            st.lobby_open = steam_ && steam_->hub() && lobby.i_host();
        } else {
            st.i_am_host = true;
            st.lobby_line = "You (host), Ethan's friend";
            st.lobby_rows = {"You\tHost", "Ethan's friend (test bot)\tJoined"};
            st.lobby_who = {0, 0};
            {   // (13.129) Ethan's friend has no card
                std::lock_guard<std::mutex> g(mu_);
                st.lobby_cards = {my_card_, ShownCard{}};
                st.lobby_profiles = {my_profile_, ShownProfile{}};
            }
        }
        if (my_account != 0 && save_sync_on) {
            if (!reachable) {
                account_told = false;
            } else if (!account_told || now - account_told_at >= seconds(60)) {
                if (!account_told) log("Told the other player's re7mp.exe that this PC uses Steam account " + std::to_string(my_account) + ".");
                account_told = true;
                account_told_at = now;
                PendingMessage pm;
                pm.id = ++msg_seq;
                pm.kind = kMsgAccount;
                pm.payload = account_text(my_account);
                pm.first = pm.last = pm.born = now;
                send_message_packet(*net_, session, pm.id, pm.kind, pm.payload);
                pending_msgs.push_back(std::move(pm));
            }
        }
        // (12.129, 13 Dec, the owner: "the disk is spiking at consistent times and affecting fps still, just make it so the files that the launcher needs is only checked when asked for")
        // THE SAVE FOLDER IS LOOKED AT ONLY AFTER A SAVE. It was listed every 0.5 s and every co-op entry checked every 5 s, all session long; now the game script writes
        // re7mp_saved.json when the game finishes saving (its get_NowSaving going false) and the folder is watched for kSaveWatchS after that (and for the first kSaveWatchS after the
        // start), long enough for a save to settle. The marker itself is looked at once a second (its time only).
        static constexpr int kSaveWatchS = 20;
        // (12.158) the flag for the script is kept fresh only while RE7 is not sending positions: it is read once, as RE7 starts (again)
        if (coop_on && !hooked && now - flag_at >= seconds(5)) {
            flag_at = now;
            write_saveset_flag(cfg_.data_dir, true, static_cast<int64_t>(std::time(nullptr)));
        }
        if (coop_on && now < save_watch_until && now - coop_look >= milliseconds(500)) {
            coop_look = now;
            look_at_coop(false);
        }
        if ((save_sync_on || coop_on) && now - saved_mark_look >= seconds(1)) {
            const bool first_look = saved_mark_look == Clock::time_point{};
            saved_mark_look = now;
            std::error_code mec;
            const auto mt = std::filesystem::last_write_time(cfg_.data_dir / "re7mp_saved.json", mec);
            if (!mec && (!saved_mark_have || mt != saved_mark_time)) {
                if (!first_look) save_watch_until = now + seconds(kSaveWatchS);
                if (!first_look && coop_on) saved_info = read_saved_info(cfg_.data_dir / "re7mp_saved.json");
                saved_mark_have = true;
                saved_mark_time = mt;
            }
        }
        if (save_sync_on && now < save_watch_until) {
            if (now - last_save_poll >= milliseconds(500)) {
                last_save_poll = now;
                for (auto& p : watcher->poll(now)) {
                    // Only saves made while connected are shared; single-player saves stay private.
                    if (reachable) {
                        if (std::find(save_queue.begin(), save_queue.end(), p) == save_queue.end()) save_queue.push_back(p);
                    } else if (manifest.remove_slot(parse_slot(p.filename().u8string()))) {
                        // A co-op slot saved over while nobody was connected is a single-player save now.
                        log("Slot " + p.filename().u8string() + " was saved over while disconnected: no longer marked CO-OP.");
                        publish_saves();
                    }
                }
                if (now - last_prune >= seconds(5)) {  // a save deleted in the game's own menu
                    last_prune = now;
                    bool changed = manifest.prune(cfg_.save_dir, false) > 0;
                    std::vector<int> dropped;  // a received copy somebody wrote over (the game, Steam Cloud, the player)
                    if (manifest.verify_received(cfg_.save_dir, verify_seen, dropped) > 0) {
                        for (int sl : dropped) {
                            last_save_event = "Slot " + std::to_string(sl) + " no longer holds the save that was received: something wrote the file again, so it is no longer marked CO-OP.";
                            log(last_save_event);
                        }
                        changed = true;
                    }
                    if (changed) publish_saves();
                }
            }
            if (!out_file && !save_queue.empty() && reachable) {
                const std::filesystem::path p = save_queue.front();
                save_queue.pop_front();
                std::vector<uint8_t> data;
                if (!cfg_.share_save_files) {
                    // (12.16) Label only: the save stays on this PC and is marked "co-op with <the other player>" in the Load screen. Nothing is sent,
                    // so there is no transfer to fail, no re-signing for another Steam account and no slot to find on the other PC.
                    if (!read_whole_file(p, data) || data.empty()) {
                        log("Could not read " + p.filename().u8string() + " to label it.");
                    } else {
                        const uint32_t crc = crc32(data.data(), data.size());
                        const int sl = parse_slot(p.filename().u8string());
                        if (sl > 0 && !manifest.has_crc(crc)) {
                            CoopEntry le;
                            le.slot = sl;
                            le.role = "with";
                            le.partner_account = peer_account;
                            le.partner = st.remote_name.empty() ? std::string("Player") : st.remote_name;
                            {
                                std::lock_guard<std::mutex> g(mu_);
                                le.from = name_;
                            }
                            le.label = "CO-OP with " + le.partner + " " + timestamp_now();
                            le.when = timestamp_now();
                            le.crc = crc;
                            le.size = data.size();
                            manifest.upsert(le);
                            ++st.saves_labelled;
                            last_save_event = "Noted your save in Load screen row " + std::to_string(sl) + " as a co-op save with " + le.partner + " (nothing is sent).";
                            log(last_save_event);
                            publish_saves();
                        }
                    }
                } else if (!read_whole_file(p, data) || data.empty() || data.size() > kMaxFileBytes) {
                    log("Could not read " + p.filename().u8string() + " to share it.");
                } else {
                    const uint32_t crc = crc32(data.data(), data.size());
                    if (!manifest.has_crc(crc)) {  // not one we installed ourselves
                        std::string nm;
                        {
                            std::lock_guard<std::mutex> g(mu_);
                            nm = name_;
                        }
                        out_file = std::make_unique<OutFile>();
                        out_file->id = ++file_seq;
                        out_file->crc = crc;
                        out_file->slot = parse_slot(p.filename().u8string());
                        out_file->label = "CO-OP " + (nm.empty() ? std::string("Player") : nm) + " " + timestamp_now();
                        out_file->data = std::move(data);
                        out_file->started = now;
                        // 10.9: which Load-screen row the exe takes this file for, so it can be compared with the row you saved in
                        log("Sending your save (" + p.filename().u8string() +
                            (out_file->slot > 0 ? " = Load screen row " + std::to_string(out_file->slot) : std::string()) + ", " +
                            std::to_string(out_file->data.size() / 1024) + " KB) to the other player...");
                    }
                }
            }
            if (out_file) {
                OutFile& o = *out_file;
                if (!reachable) {  // the link dropped: start this transfer over once it is back
                    o.begun = false;
                    o.offset = 0;
                } else {
                    bool ok = true;
                    if (!o.begun) {
                        const auto b = encode_file_begin(session, o.id, static_cast<uint32_t>(o.data.size()), o.crc,
                                                         static_cast<uint16_t>(o.slot), o.label);
                        ok = net_->send(b.data(), b.size());
                        o.begun = ok;
                    }
                    while (ok && o.begun && o.offset < o.data.size()) {
                        const size_t n = std::min(kFileChunkBytes, o.data.size() - o.offset);
                        const auto c = encode_file_chunk(session, o.id, static_cast<uint32_t>(o.offset),
                                                         o.data.data() + o.offset, n);
                        if (net_->send(c.data(), c.size())) o.offset += n;
                        else ok = false;  // buffer full: carry on next loop
                    }
                    if (o.begun && o.offset >= o.data.size()) {
                        const auto e = make_file_end(session, o.id);
                        if (net_->send(&e, sizeof(e))) {
                            ++st.saves_sent;
                            {
                                CoopEntry se;  // our own save, now shared: remember who with
                                se.slot = o.slot;
                                se.label = o.label;
                                se.role = "sent";
                                se.partner_account = peer_account;
                                se.partner = st.remote_name.empty() ? std::string("Player") : st.remote_name;
                                {
                                    std::lock_guard<std::mutex> g(mu_);
                                    se.from = name_;
                                }
                                se.when = timestamp_now();
                                se.crc = o.crc;
                                se.size = o.data.size();
                                manifest.upsert(se);
                            }
                            last_save_event = "Sent your save to the other player (" + o.label + ").";
                            log(last_save_event);
                            publish_saves();
                            out_file.reset();
                        }
                    }
                }
                if (out_file && now - out_file->started > seconds(180)) {
                    log("Gave up sending the save (the connection was too slow or down).");
                    out_file.reset();
                }
            }
        }

        // 1d. Our name, repeated in case the peer restarted. Faster until we've heard theirs.
        const auto name_every = st.remote_name.empty() ? milliseconds(250) : milliseconds(2000);
        if (name_dirty_.exchange(false) || now - last_name_sent >= name_every) {
            last_name_sent = now;
            std::string nm;
            {
                std::lock_guard<std::mutex> g(mu_);
                nm = name_;
            }
            if (!nm.empty()) {
                const auto np = make_name(session, nm);
                net_->send(&np, sizeof(np));
                to_extras(&np, sizeof(np));  // (13.26)
            }
        }

        uint8_t* buf = bufv.data();
        const size_t kBuf = bufv.size();

        watch_step("Ethan's friend");
        // 2. Loopback only: the fake player answers with a pose, plays the ready check, acks and echoes messages.
        if (fake_) {
            const float t = std::chrono::duration<float>(now - t0).count();
            if (now - fake_last_name >= seconds(2)) {
                fake_last_name = now;
                const auto np = make_name(fake_session, kLoopbackName);
                fake_->send(&np, sizeof(np));
            }
            std::string unused;
            while (fake_->take_status(unused)) {}
            const auto mode = static_cast<BotMode>(bot_mode_.load());
            if (bot_char_ver_.load() != bot_char_seen) {  // (10.5) the window picked what the friend looks like
                std::string want;
                {
                    std::lock_guard<std::mutex> g(mu_);
                    want = bot_char_want_;
                    bot_char_seen = bot_char_ver_.load();
                }
                if (want != bot_char) {
                    log(want.empty() ? std::string("Ethan's friend: says nothing about its character again.") : "Ethan's friend: now looks like " + want + ".");
                    bot_char = want;
                    bot_char_at = Clock::time_point{};  // said at once
                }
            }
            for (int i = 0; i < 16; ++i) {
                const int n = fake_->recv(buf, kBuf, 0);
                if (n <= 0) break;
                PositionPacket in;
                EventPacket ev;
                uint32_t m_session = 0, m_id = 0;
                uint16_t m_kind = 0;
                std::string m_payload;
                if (decode_position(buf, static_cast<size_t>(n), in)) {
                    // Where the bot stands: circling you, or parked where you were when it was told to teleport.
                    const bool tele = bot_teleport_.exchange(false);
                    if (tele || (mode == BotMode::Stationary && !bot_anchor_valid)) {
                        bot_ax = in.x;
                        bot_ay = in.y;
                        bot_az = in.z;
                        bot_anchor_valid = true;
                    }
                    if (bot_stay_here) {  // (10.26) the script said "stay": it stops where it stands now (not where you are)
                        bot_stay_here = false;
                        if (bot_l_valid && !tele) {
                            bot_ax = bot_lx;
                            bot_ay = in.y;
                            bot_az = bot_lz;
                            bot_anchor_valid = true;
                        }
                    }
                    if (tele) {  // (9.37) "Move bot to me" also puts a following bot next to you
                        bot_follow.valid = false;
                        bot_follow_spawn = true;
                    }
                    float bx, by, bz;
                    // (10.1) Where the bot stands is the mode's choice for "Copies me" and the old timer (10.26: follow or stay, the script's F5 key;
                    // it was the window's radios, with "beside you" as a third).
                    // Only the one-state choices of the script's list (idle, walk, run ...) place the bot themselves.
                    if (bot_act != BotAct::Timer && bot_act != BotAct::Copy) {  // (9.38) one state: circle a fixed spot at that state's speed, or stand
                        float dt = std::chrono::duration<float>(now - bot_act_at).count();
                        bot_act_at = now;
                        if (!(dt > 0.0f) || dt > 0.25f) dt = 0.0f;
                        const float v = bot_act_speed(bot_act);
                        if (v > 0.0f) {
                            if (!bot_act_centre || std::hypot(in.x - bot_act_cx, in.z - bot_act_cz) > 20.0f) {  // (you went far: circle you again)
                                bot_act_cx = in.x;
                                bot_act_cz = in.z;
                                bot_act_phase = (bot_act_centre || !bot_l_valid) ? 0.0f : std::atan2(bot_lz - in.z, bot_lx - in.x);
                                bot_act_centre = true;
                            }
                            bot_act_phase += v / kOrbitRadius * dt;
                            bx = bot_act_cx + kOrbitRadius * std::cos(bot_act_phase);
                            bz = bot_act_cz + kOrbitRadius * std::sin(bot_act_phase);
                        } else {
                            if (!bot_act_spot) {
                                bot_act_x = bot_l_valid ? bot_lx : in.x + 2.5f;
                                bot_act_z = bot_l_valid ? bot_lz : in.z;
                                bot_act_spot = true;
                            }
                            bx = bot_act_x;
                            bz = bot_act_z;
                        }
                        by = in.y;
                    } else if (mode == BotMode::Stationary) {
                        bx = bot_ax;
                        by = bot_ay;
                        bz = bot_az;
                    } else {  // (10.5) BotMode::Follow, the default: walk after you (Orbit is gone)
                        float dt = std::chrono::duration<float>(now - bot_follow_at).count();
                        bot_follow_at = now;
                        if (!bot_follow.valid && !bot_follow_spawn && bot_l_valid) {  // switched over from another mode: walk from where it stood
                            bot_follow.x = bot_lx;
                            bot_follow.z = bot_lz;
                            bot_follow.valid = true;
                        }
                        bot_follow_spawn = false;
                        if (!bot_down) bot_follow_step(bot_follow, in.x, in.z, dt);  // (down: it stays where it fell)
                        else if (!bot_follow.valid) bot_follow_step(bot_follow, in.x, in.z, 0.0f);
                        bx = bot_follow.x;
                        by = in.y;
                        bz = bot_follow.z;
                    }
                    if (bot_down) {  // down: it stays where it fell
                        if (!bot_fall_valid) {
                            bot_fx = bx;
                            bot_fy = by;
                            bot_fz = bz;
                            bot_fall_valid = true;
                        }
                        bx = bot_fx;
                        by = bot_fy;
                        bz = bot_fz;
                    }

                    // The bot "presses ready" a moment after you do, copies your difficulty, and goes once
                    // you can see it is ready. Lets the whole ready check be tested alone.
                    const bool you_ready = (in.flags & kFlagReady) != 0;
                    if (you_ready && !bot_seen_ready) bot_ready_since = now;
                    bot_seen_ready = you_ready;
                    bot_ready = you_ready && (now - bot_ready_since) >= milliseconds(kBotReadyDelayMs);
                    if (!you_ready) bot_go = false;
                    if (bot_ready && (in.flags & kFlagSeesReady)) bot_go = true;
                    uint16_t bflags = 0;
                    if (bot_ready) bflags |= static_cast<uint16_t>(kFlagReady | (in.flags & kFlagDiffMask));
                    if (you_ready) bflags |= kFlagSeesReady;
                    if (bot_go) bflags |= kFlagGo;
                    if (bot_act == BotAct::Copy) bflags |= static_cast<uint16_t>(in.flags & (kFlagPoseMask | kFlagGunMask));  // (9.38) what you do
                    else if (bot_act == BotAct::Timer) bflags |= bot_pose_flags(t, cfg_.bot_pose_first_s);  // blocks, crouches and heals on a timer (see packet.hpp)
                    else bflags |= bot_act_flags(bot_act, t);  // (9.38) one state
                    if (bot_down) bflags = static_cast<uint16_t>(bflags & ~(kFlagPoseMask | kFlagGunMask));  // nobody blocks, heals or aims while down

                    bot_lx = bx;
                    bot_lz = bz;
                    bot_l_valid = true;

                    // It copies YOUR rotation, so it doesn't depend on any axis guess: its look-line
                    // should point the same way you are looking.
                    const auto out = make_position(fake_session, ++fake_seq, bx, by, bz, in.qx, in.qy, in.qz, in.qw,
                                                   bflags);
                    fake_->send(&out, sizeof(out));

                    // (9.13) what a player who has gone down (or got up) tells the other script
                    if (bot_say == 1) {
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgHealth, bot_event_text("down", bx, by, bz));
                        bot_health_at = Clock::time_point{};  // and the health report goes out at once
                        bot_say = 0;
                    } else if (bot_say == 2) {
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgHealth, bot_event_text("up", bx, by, bz));
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgHealth, bot_health_text(false));
                        bot_say = 0;
                    }
                    if (bot_down && now - bot_health_at >= seconds(1)) {  // (the script ignores a report older than 10 s)
                        bot_health_at = now;
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgHealth, bot_health_text(true));
                    }
                    if (!bot_char.empty() && now - bot_char_at >= seconds(10)) {  // (9.33) which character it is, like a real player's script
                        bot_char_at = now;
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgHealth, bot_character_text(bot_char, bx, by, bz));
                    }
                    if (bot_hp_report && !bot_down) {  // (9.33) a friendly-fire hit: the new health goes out at once
                        bot_hp_report = false;
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgHealth, bot_health_text_hp(bot_hp));
                    }

                    // Two pretend enemies, so the enemy ghosts can be tried without a second player: one circles
                    // the bot, one stands still 8 m from where you first were. Same text format the Lua script
                    // writes (see bridge.hpp).
                    // (9.35) The circling one is called "Em3000", which is Jack Baker's id: the script draws a known id as the
                    // enemy's real model (the scene's own Jack, else his files) instead of a red box, so the model can be
                    // seen loading. The standing one stays a red box ("Em9998" is no known id).
                    if (!bot_enemy_anchored) {
                        bot_enemy_anchored = true;
                        bot_enx = in.x + 8.0f;
                        bot_eny = in.y;
                        bot_enz = in.z;
                    }
                    if (now - fake_last_state >= milliseconds(100)) {
                        fake_last_state = now;
                        const float ex = bx + 6.0f * std::cos(0.5f * t), ez = bz + 6.0f * std::sin(0.5f * t);
                        char eb[256];
                        std::snprintf(eb, sizeof(eb),
                                      "Em3000,%.2f,%.2f,%.2f,0,0,0,1,100,1,0,0,0;Em9998,%.2f,%.2f,%.2f,0,0,0,1,40,1,0,0,0",
                                      ex, by, ez, bot_enx, bot_eny, bot_enz);
                        const auto sp = encode_state(fake_session, ++fake_state_seq, eb);
                        if (!sp.empty()) fake_->send(sp.data(), sp.size());
                    }
                } else if (peek_type(buf, static_cast<size_t>(n)) == static_cast<int>(PacketType::FileBegin) ||
                           peek_type(buf, static_cast<size_t>(n)) == static_cast<int>(PacketType::FileChunk) ||
                           peek_type(buf, static_cast<size_t>(n)) == static_cast<int>(PacketType::FileEnd)) {
                    // The bot takes a save you send it and sends a copy back as "its" co-op save, so the whole
                    // save-sharing path can be tried alone. Small saves only.
                    uint32_t fid = 0, ftotal = 0, fcrc = 0, foff = 0;
                    uint16_t fslot = 0;
                    std::string flabel;
                    const uint8_t* fbytes = nullptr;
                    size_t fn = 0;
                    if (decode_file_begin(buf, static_cast<size_t>(n), fid, ftotal, fcrc, fslot, flabel)) {
                        bot_in = InFile{};
                        bot_in.active = ftotal <= 262144;
                        bot_in.id = fid;
                        bot_in.total = ftotal;
                        bot_in.crc = fcrc;
                        bot_in.slot = fslot;
                    } else if (decode_file_chunk(buf, static_cast<size_t>(n), fid, foff, fbytes, fn)) {
                        if (bot_in.active && fid == bot_in.id && foff == bot_in.data.size()) {
                            bot_in.data.insert(bot_in.data.end(), fbytes, fbytes + fn);
                        }
                    } else if (decode_file_end(buf, static_cast<size_t>(n), fid) && bot_in.active && fid == bot_in.id &&
                               bot_in.data.size() == bot_in.total) {
                        const uint32_t out_id = 1000 + fid;
                        bot_frames.push_back(encode_file_begin(fake_session, out_id, bot_in.total, bot_in.crc,
                                                               static_cast<uint16_t>(bot_in.slot),
                                                               std::string("CO-OP ") + kLoopbackName + " " + timestamp_now()));
                        for (size_t off = 0; off < bot_in.data.size(); off += kFileChunkBytes) {
                            const size_t cn = std::min(kFileChunkBytes, bot_in.data.size() - off);
                            bot_frames.push_back(encode_file_chunk(fake_session, out_id, static_cast<uint32_t>(off),
                                                                   bot_in.data.data() + off, cn));
                        }
                        const auto fe = make_file_end(fake_session, out_id);
                        bot_frames.emplace_back(reinterpret_cast<const uint8_t*>(&fe),
                                                reinterpret_cast<const uint8_t*>(&fe) + sizeof(fe));
                        bot_in = InFile{};
                    }
                } else if (decode_event(buf, static_cast<size_t>(n), ev)) {
                    const auto ack = make_ack(fake_session, ev.id);
                    fake_->send(&ack, sizeof(ack));
                } else if (decode_message(buf, static_cast<size_t>(n), m_session, m_id, m_kind, m_payload)) {
                    const auto ack = make_message_ack(fake_session, m_id);
                    fake_->send(&ack, sizeof(ack));
                    // (13.121) a message sent again because its ack was slow counts once: Jack's first two hits were each taken twice (29 Dec)
                    const uint64_t bot_key = (static_cast<uint64_t>(m_session) << 32) | m_id;
                    if (std::find(bot_seen.begin(), bot_seen.end(), bot_key) != bot_seen.end()) continue;
                    bot_seen.push_back(bot_key);
                    if (bot_seen.size() > 256) bot_seen.pop_front();
                    // Echo chat, and answer a ping with a ping at the same spot, so the in-game UI can be
                    // tried without a second player.
                    if (m_kind == 1) {
                        std::string reply = "echo: " + m_payload;
                        if (reply.size() > 180) reply.resize(180);
                        while (!reply.empty() && !valid_utf8(reply)) reply.pop_back();
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, 1, reply);
                    } else if (m_kind == 2) {
                        send_message_packet(*fake_, fake_session, ++fake_msg_id, 2, m_payload);
                    } else if (m_kind == kMsgGive || m_kind == kMsgDrop) {
                        // (9.13) answer like a receiving script does, or the sender never takes the item out of its inventory
                        const std::string answer = m_kind == kMsgGive ? bot_answer_gift(m_payload) : bot_answer_drop(m_payload);
                        if (!answer.empty()) {
                            send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgGiveAnswer, answer);
                            log(std::string("Ethan's friend answered ") + (m_kind == kMsgGive ? "a gift" : "a drop") + ": " + answer);
                        }
                    } else if (m_kind == kMsgAccount) {
                        // (9.42) answer like a real player's re7mp.exe: the bot "uses" the same Steam account (it is this PC)
                        if (my_account != 0) send_message_packet(*fake_, fake_session, ++fake_msg_id, kMsgAccount, account_text(my_account));
                    } else if (m_kind == kMsgBotCommand) {
                        std::string ckey;
                        const int cc = bot_character_command(m_payload, ckey);
                        if (cc == 1) {
                            if (ckey != bot_char) {  // a new answer goes out at once; the script repeats the command now and then, and a repeat changes nothing
                                log("Ethan's friend: now says it is " + ckey + ".");
                                bot_char = ckey;
                                bot_char_at = Clock::time_point{};
                            }
                        } else if (cc == 2) {
                            if (!bot_char.empty()) log("Ethan's friend: says nothing about its character again.");
                            bot_char.clear();
                        }
                        BotAct want = bot_act;
                        if (bot_act_command(m_payload, want) && want != bot_act) {  // (9.38) the script repeats it now and then: a repeat changes nothing
                            bot_act = want;
                            bot_act_spot = false;
                            bot_act_centre = false;
                            bot_act_at = now;
                            log(std::string("Ethan's friend: now does '") + bot_act_key(want) + "'.");
                        }
                        const int want_mode = bot_mode_command(m_payload);  // (10.26) the script's F5 key: follow you / stay where it stands
                        if (want_mode != 0) {
                            const BotMode now_mode = static_cast<BotMode>(bot_mode_.load());
                            const BotMode new_mode = want_mode == 2 ? BotMode::Stationary : BotMode::Follow;
                            if (new_mode != now_mode) {  // the script repeats it now and then: a repeat changes nothing
                                bot_mode_ = static_cast<int>(new_mode);
                                bot_stay_here = new_mode == BotMode::Stationary;
                                log(new_mode == BotMode::Stationary ? "Ethan's friend: told to stay where it is." : "Ethan's friend: told to follow you.");
                            }
                        }
                        const int set_hp = bot_hp_command(m_payload);  // (10.8) the script heals the friend by an exact amount
                        if (set_hp > 0 && !bot_down) {
                            bot_hp = set_hp;
                            bot_hp_report = true;
                            char hpnote[96];
                            std::snprintf(hpnote, sizeof(hpnote), "Ethan's friend: health set to %d / %d.", bot_hp, kBotHealthMax);
                            log(hpnote);
                        }
                        if (bot_revive_command(m_payload)) {  // (10.9) after the player's game over: up at full health, next to the player
                            const bool was_down = bot_down;
                            bot_down = false;
                            bot_fall_valid = false;
                            bot_hp = kBotHealthMax;
                            if (was_down) bot_say = 2;  // "up" + a health report go out
                            else bot_hp_report = true;
                            bot_teleport_ = true;       // the next position packet puts it next to the player (following and parked bots alike)
                            bot_act_centre = false;     // a one-state bot circles the player again
                            bot_act_spot = false;
                            log(was_down ? "Ethan's friend: told to revive after a game over: up at full health, put next to you."
                                         : "Ethan's friend: told to revive after a game over: full health, put next to you.");
                        }
                        const int cmd = bot_command(m_payload);
                        if (cmd == 1 && !bot_down) {
                            bot_down = true;
                            bot_fall_valid = false;
                            bot_say = 1;
                            bot_hp_report = false;
                            log("Ethan's friend: told to go down.");
                        } else if (cmd == 0 && bot_down) {
                            bot_down = false;
                            bot_hp = kBotHealthMax;
                            bot_say = 2;
                            log("Ethan's friend: told to get up.");
                        } else if (cmd == 0 && bot_hp < kBotHealthMax) {  // (9.33) "up" also heals a bot that was shot but is still standing
                            bot_hp = kBotHealthMax;
                            bot_hp_report = true;
                            log("Ethan's friend: told to get up (healed to full health).");
                        }
                    } else if (m_kind == kMsgHealth) {
                        BotEvent be;
                        if (bot_parse_event(m_payload, be)) {
                            const int ff = bot_ff_damage(be);
                            char note[160];
                            if (ff > 0) {
                                if (!bot_down) {  // (9.33) friendly fire: a hit takes health off, never below 1; at 1 it goes down
                                    bot_hp = bot_apply_damage(bot_hp, ff);
                                    bot_hp_report = true;
                                    std::snprintf(note, sizeof(note), "Ethan's friend: shot for %d, health now %d / %d.", ff, bot_hp, kBotHealthMax);
                                    log(note);
                                    if (bot_hp <= 1) {
                                        bot_down = true;
                                        bot_fall_valid = false;
                                        bot_say = 1;
                                        bot_hp_report = false;  // the "down" report says it
                                        log("Ethan's friend: its health ran out, it goes down.");
                                    }
                                }
                            } else if (bot_down && bot_is_healing(be) && bot_fall_valid) {
                                const double d = bot_distance(be.x, be.y, be.z, bot_fx, bot_fy, bot_fz);
                                if (bot_heal_reaches(d)) {
                                    bot_down = false;
                                    bot_hp = kBotHealthMax;
                                    bot_say = 2;
                                    std::snprintf(note, sizeof(note), "Ethan's friend: got up (a %s %.1f m away).", be.kind.c_str(), d);
                                } else {
                                    std::snprintf(note, sizeof(note), "Ethan's friend: still down (a %s %.1f m away, it takes %.0f m).",
                                                  be.kind.c_str(), d, kBotReviveRadius);
                                }
                                log(note);
                            }
                        }
                    }
                }
            }
        }

        if (fake_) {
            while (!bot_frames.empty() && fake_->send(bot_frames.front().data(), bot_frames.front().size())) {
                bot_frames.pop_front();
            }
        }

        watch_step("the BioRand seed");
        // 2b. (13.66) The host's BioRand seed for the others: after everything the game wanted to send, and slowly while somebody is in the game.
        if (!loop_mode) {
            const auto tnow = Clock::now();
            std::shared_ptr<const SeedOffer> offer;
            bool fresh = false;
            std::string want;
            std::filesystem::path want_dir;
            SeedGetHooks want_hooks;
            std::vector<std::pair<SeedDoing, std::string>> doing;
            {
                std::lock_guard<std::mutex> g(mu_);
                fresh = seed_offer_new_;
                seed_offer_new_ = false;
                offer = seed_offer_;
                want.swap(seed_get_offer_);
                want_dir = seed_get_dir_;
                want_hooks = seed_get_hooks_;
                doing.swap(seed_doing_);
            }
            const bool up = last_any != Clock::time_point{} && tnow - last_any < seconds(6);
            const bool playing = (st.have_local && tnow - last_local < seconds(3)) || (st.have_remote && tnow - last_remote < seconds(3)) ||
                                 (extra_pose_at != Clock::time_point{} && tnow - extra_pose_at < seconds(3));
            const auto host_gone = [&] {
                if (seed_in.host_gone()) log("BioRand: the host changed, so the seed that was coming from the last one is not put in.");
                seed_in_told = seed_in.view().doing;
            };
            if (lobby.i_host()) {
                if (seed_in_host != 0) { host_gone(); seed_in_host = 0; seed_out.clear(); }  // (this PC became the host)
                for (const auto& d : doing) seed_in.say(d.first, d.second);  // (the end of an install that had begun before; dropped here, it was begun again and again)
                if (fresh || seed_out.view(tnow).empty()) seed_out.set_offer(offer, session, seed_send);
                if (seed_send_stop_.exchange(false)) seed_out.stop_all(session, seed_send);
                seed_out.pump(tnow, session, playing, 8, [&](uint64_t id) { return id != lobby_peer_ || net_->queued() < 64 * 1024; }, seed_send);
            } else {
                seed_out.clear();
                seed_send_stop_ = false;
                if (seed_in_host != lobby.host()) {
                    if (seed_in_host != 0) host_gone();
                    seed_in_host = lobby.host();
                    seed_hello_at = Clock::time_point{};
                }
                const SeedNote mine = seeds.count(lobby.self()) ? seeds[lobby.self()] : SeedNote{}, theirs = seeds.count(lobby.host()) ? seeds[lobby.host()] : SeedNote{};
                if (theirs.state == "none" && seed_in.view().offer) seed_in.on_offer("");
                // hello: only to a host that said which seed it has (so to a launcher that knows seeds), and only when it is not mine
                if (up && theirs.state == "in" && theirs.fingerprint != mine.fingerprint && tnow - seed_hello_at > seconds(8)) {
                    seed_hello_at = tnow;
                    seed_wire::Packet h;
                    h.op = seed_wire::Hello;
                    seed_send(lobby.host(), seed_wire::encode(session, h));
                }
                for (const auto& d : doing) seed_in.say(d.first, d.second);
                const auto shown = seed_in.view().offer;
                if (!want.empty() && shown && seed_offer_text(*shown) == want) seed_in.start(want_dir, static_cast<uint32_t>(next_rng()) | 1u, want_hooks, tnow);
                seed_in.pump(tnow, session, up, lobby.host(), seed_send);
                const SeedDoing d = seed_in.view().doing;
                if (d != seed_in_told) {
                    seed_in_told = d;
                    const std::string t = seed_get_text(seed_in.view(), lobby.name_of(lobby.host()), mine);
                    if (d != SeedDoing::Nothing && !t.empty()) log("BioRand: " + t);
                }
            }
        }

        watch_step("voices");
        {   // (13.207) mine go out; where everybody is, for the loudspeaker
            std::vector<std::vector<uint8_t>> mine;
            { std::lock_guard<std::mutex> g(voice_mu_); mine.swap(voice_out_); }
            for (const auto& v : mine) {
                const auto p = encode_voice(session, 0, ++voice_seq, v.data(), v.size());
                if (p.empty()) continue;
                net_->send_fast(p.data(), p.size());
                if (hub_with_extras()) for (uint64_t x : steam_->extra_ids()) steam_->send_fast_to(x, p.data(), p.size());
            }
            const auto vt = Clock::now();
            if (voice_on_ && vt - voice_room_at >= milliseconds(30)) {
                voice_room_at = vt;
                VoiceRoom r;
                r.self = lobby.self();
                r.me.known = st.have_local && vt - last_local < milliseconds(1500) && !(voice_me.flags & kFlagNoPose);
                r.me.x = voice_me.x, r.me.y = voice_me.y, r.me.z = voice_me.z;
                r.me.qx = voice_me.qx, r.me.qy = voice_me.qy, r.me.qz = voice_me.qz, r.me.qw = voice_me.qw;
                VoiceWho w;
                w.id = lobby_peer_;
                w.name = st.remote_name.empty() ? std::string("The other player") : st.remote_name;
                w.at.known = st.have_remote && vt - last_remote < milliseconds(3000) && !(remote_flags & kFlagNoPose);
                w.at.x = st.rx, w.at.y = st.ry, w.at.z = st.rz;
                if (w.id != 0) r.others.push_back(w);
                for (const auto& kv : peers_seen) {
                    if (kv.first == lobby_peer_ || kv.first == lobby.self()) continue;
                    VoiceWho x;
                    x.id = kv.first;
                    x.name = kv.second.name;
                    x.at.known = vt - kv.second.at < milliseconds(3000) && !(kv.second.pose.flags & kFlagNoPose);
                    x.at.x = kv.second.pose.x, x.at.y = kv.second.pose.y, x.at.z = kv.second.pose.z;
                    r.others.push_back(std::move(x));
                }
                std::lock_guard<std::mutex> g(voice_mu_);
                voice_room_ = std::move(r);
            }
        }

        watch_step("receiving from the other player");
        // 3. Peer -> pose/name/events/messages for the Lua script.
        // (13.187, 1 Jan, MEASURED in two copies at the 21 table) EVERYTHING THAT WAITS IS READ IN ONE PASS. It was one packet a pass, and a pass has all the files to look after: about 60 packets a second. A PC that was busy for a
        // moment fell behind, its confirmations waited in the same queue, so the other side sent everything again, and that filled the queue further: it never caught up (20 minutes later cards came 4 minutes late, and it grew).
        // At most kReadsPerPass packets or 10 ms, so the rest of the pass is never kept waiting for long.
        constexpr int kReadsPerPass = 128;
        bool link_over = false;
        const auto reading_since = Clock::now();
        for (int reads = 0; reads < kReadsPerPass; ++reads) {
        const int n = net_->recv(buf, kBuf, reads == 0 ? 3 : 0);
        {
            std::string tmsg;
            while (net_->take_status(tmsg)) log(tmsg);
        }
        if (n < 0) {
            log("Network error while receiving; stopping.");
            link_over = true;
            break;
        }
        if (kicked_now) {  // (13.24) set while the last packet was read: the link stops here
            link_over = true;
            break;
        }
        if (n > 0) {
            const auto len = static_cast<size_t>(n);
            if (peek_type(buf, len) >= 0) {
                last_any = Clock::now();
                link_log.heard(watch_ms());  // (13.138)
                st.foreign_protocol = 0;
            } else {
                // One of ours, but another protocol version: say so instead of silently ignoring it.
                const int fv = peek_foreign_version(buf, len);
                if (fv >= 0) {
                    if (st.foreign_protocol != fv) {
                        log("The other player's re7mp.exe uses protocol " + std::to_string(fv) + ", yours uses " +
                            std::to_string(static_cast<int>(kProtocolVersion)) + " (release v" + kReleaseVersion +
                            "). You both need the same version of re7mp.exe and the script.");
                    }
                    st.foreign_protocol = fv;
                }
            }
            PositionPacket pos;
            EventPacket ev;
            AckPacket ack;
            std::string nm;
            uint32_t m_session = 0, m_id = 0;
            uint16_t m_kind = 0;
            std::string m_payload;
            switch (peek_type(buf, len)) {
                case static_cast<int>(PacketType::Position):
                    if (decode_position(buf, len, pos)) {
                        const bool newer = !have_remote_pkt || pos.h.session != remote_session ||
                                           static_cast<int32_t>(pos.seq - remote_seq) > 0;
                        if (newer) {
                            have_remote_pkt = true;
                            remote_session = pos.h.session;
                            remote_seq = pos.seq;
                            link_log.position(watch_ms(), pos.h.session, pos.seq);  // (13.138)
                            ++st.received;
                            st.have_remote = true;
                            st.rx = pos.x;
                            st.ry = pos.y;
                            st.rz = pos.z;
                            last_remote = Clock::now();
                            RemotePose rp;
                            rp.seq = pos.seq;
                            rp.x = pos.x; rp.y = pos.y; rp.z = pos.z;
                            rp.qx = pos.qx; rp.qy = pos.qy; rp.qz = pos.qz; rp.qw = pos.qw;
                            rp.flags = pos.flags;
                            if ((pos.flags ^ remote_flags) & (kFlagReady | kFlagDiffMask)) {
                                const std::string who = st.remote_name.empty() ? "The other player" : st.remote_name;
                                if (pos.flags & kFlagReady) {
                                    log(who + " is ready to start a new game (" +
                                        difficulty_name(flag_difficulty(pos.flags)) + ").");
                                } else if (remote_flags & kFlagReady) {
                                    log(who + " is no longer ready.");
                                }
                            }
                            remote_flags = pos.flags;
                            bridge.publish_remote(rp, st.received, st.remote_name, "tcp", role_name);
                            rec_.pose(their_slot(), pos, last_remote);  // (13.9998)
                            member_pose(lobby_peer_, pos, false);  // (13.26) the first joiner's pose to players 3 and 4
                        }
                    }
                    break;
                case static_cast<int>(PacketType::Voice): voice_heard(lobby_peer_, buf, len); break;  // (13.207)
                case static_cast<int>(PacketType::PeerState): {  // (13.28) the team's health and state
                    PeerStatePacket tp;
                    if (decode_peer_state(buf, len, tp)) team_heard(lobby_peer_, tp);
                    break;
                }
                case static_cast<int>(PacketType::PeerPose): {  // (13.26) another joiner of the host's lobby
                    PeerPosePacket pp;
                    if (!lobby.i_host() && decode_peer_pose(buf, len, pp) && pp.id != lobby.self()) {
                        auto& p = peers_seen[pp.id];
                        p.slot = pp.slot;
                        p.name = fair_name(pp.id, std::string(pp.name, pp.len));  // (13.134)
                        p.pose.seq = pp.seq;
                        p.pose.x = pp.x; p.pose.y = pp.y; p.pose.z = pp.z;
                        p.pose.qx = pp.qx; p.pose.qy = pp.qy; p.pose.qz = pp.qz; p.pose.qw = pp.qw;
                        p.pose.flags = pp.flags;
                        p.at = Clock::now();
                        peers_dirty = true;
                        PositionPacket rec_pos{};  // (13.9998)
                        rec_pos.x = pp.x; rec_pos.y = pp.y; rec_pos.z = pp.z;
                        rec_pos.qx = pp.qx; rec_pos.qy = pp.qy; rec_pos.qz = pp.qz; rec_pos.qw = pp.qw;
                        rec_pos.flags = pp.flags;
                        rec_.pose(pp.slot, rec_pos, p.at);
                    }
                    break;
                }
                case static_cast<int>(PacketType::Name):
                    if (decode_name(buf, len, nm) && (nm = fair_name(lobby_peer_, nm)) != st.remote_name) {  // (13.134)
                        st.remote_name = nm;
                        name_dirty_ = true;  // they probably haven't heard ours yet: answer right away
                        log("The other player is called \"" + nm + "\".");
                    }
                    break;
                case static_cast<int>(PacketType::Event):
                    if (decode_event(buf, len, ev)) {
                        const auto reply = make_ack(session, ev.id);  // always ack, even duplicates
                        net_->send(&reply, sizeof(reply));
                        const bool fresh = !have_event || ev.h.session != event_session ||
                                           static_cast<int32_t>(ev.id - event_id) > 0;
                        if (fresh) {
                            have_event = true;
                            event_session = ev.h.session;
                            event_id = ev.id;
                            bridge.publish_event(ev.h.session, ev.id, ev.type, ev.arg);
                            const std::string who = st.remote_name.empty() ? "The other player" : st.remote_name;
                            if (ev.type == static_cast<uint8_t>(EventType::NewGame)) {
                                log(who + " started a new game (" + difficulty_name(ev.arg) + ").");
                            } else {
                                log("Received event " + std::to_string(ev.type) + " from " + who + ".");
                            }
                        }
                    }
                    break;
                case static_cast<int>(PacketType::EventAck):
                    if (decode_ack(buf, len, ack) && pending.active && ack.id == pending.id) {
                        pending.active = false;
                        log("The other player received the request.");
                    }
                    break;
                case static_cast<int>(PacketType::Message):
                    if (decode_message(buf, len, m_session, m_id, m_kind, m_payload)) {
                        const auto reply = make_message_ack(session, m_id);  // always ack, even duplicates
                        net_->send(&reply, sizeof(reply));
                        if (!have_msg_session || m_session != seen_msg_session) {
                            seen_msg_ids.clear();
                            seen_msg_order.clear();
                            seen_msg_session = m_session;
                            have_msg_session = true;
                        }
                        if (seen_msg_ids.insert(m_id).second) {  // first time we see this one
                            seen_msg_order.push_back(m_id);
                            if (seen_msg_order.size() > 256) {
                                seen_msg_ids.erase(seen_msg_order.front());
                                seen_msg_order.pop_front();
                            }
                            if (m_kind == kMsgLink) {  // (13.138) exe to exe: how the last silence looked from there
                                link_log.told(m_payload);
                            } else if (m_kind == kMsgBug) {  // (12.118) exe to exe: the other player filed a bug report; the window makes ours
                                bool end = false;
                                std::string bid;
                                int bn = 0;
                                uint64_t bb = 0;
                                if (parse_bug_count(m_payload, end, bid, bn, bb)) {  // (13.66) how much is coming, or that it is over
                                    if (!end) bug_get.begin(bid, bn, bb, Clock::now());
                                    else if (bid == bug_get.id()) bug_get.ended();
                                } else {
                                    std::lock_guard<std::mutex> g(mu_);
                                    if (bug_in_.size() < 8) bug_in_.push_back(m_payload);
                                }
                            } else if (m_kind == kMsgLobby) {  // (12.116) exe to exe: never handed to the script
                                uint32_t ep = 0;
                                uint64_t hid = 0, sid = 0;
                                std::string nm2;
                                bool answer = false;
                                if (!parse_lobby_text(m_payload, ep, hid, sid, nm2)) {
                                    log("Ignored a malformed lobby message from the other player.");
                                } else if (lobby.heard(ep, hid, sid, fair_name(sid, nm2), answer)) {
                                    lobby_changed(lobby.i_host() ? "the other player handed it to you" : "the lobby agreed on it");
                                }
                                if (answer) lobby_send_now = true;
                            } else if (m_kind == kMsgRoster) {  // (13.24) exe to exe: the host's roster, or a joiner saying it can read one
                                Roster r;
                                if (m_payload == kRosterHello) {
                                    if (lobby.i_host() && v2_peers.insert(lobby_peer_).second) roster_send_now = seed_send_now = true;
                                } else if (!lobby.i_host() && parse_roster(m_payload, r) && r.host == lobby_peer_) {
                                    std::vector<std::pair<uint64_t, std::string>> mm;
                                    for (const auto& e : r.members) mm.emplace_back(e.id, fair_name(e.id, e.name));
                                    int place = 1;  // (13.9998)
                                    for (const auto& e : r.members) {
                                        if (e.id != r.host) ++place;
                                        if (e.id == lobby.self() && e.id != r.host) joined_as = place;
                                    }
                                    if (lobby.adopt(r.epoch, r.host, r.next, mm)) lobby_changed("the host's lobby says so");
                                }
                            } else if (m_kind == kMsgSeed) {  // (13.55) exe to exe
                                seed_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgHours) {  // (13.88) exe to exe
                                hours_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgTrophies) {  // (13.185) exe to exe
                                trophies_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgCard) {  // (13.129) exe to exe
                                card_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgProfile) {  // (13.143) exe to exe
                                profile_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgProfileMore) {  // (13.149) exe to exe
                                profile_more_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgSticks) {  // (13.147) exe to exe
                                sticks_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgPass) {  // (13.133) exe to exe
                                pass_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgWitness) {  // (13.130) exe to exe
                                witness_heard(lobby_peer_, m_payload);
                            } else if (m_kind == kMsgKick) {  // (13.24) exe to exe: the host removed someone (only the one named stops)
                                uint64_t kid = 0;
                                if (parse_kick(m_payload, kid) && kid == lobby.self() && !lobby.i_host()) {
                                    st.kicked = true;
                                    kicked_now = true;
                                    log("The host removed you from the game. The link is stopped; your game goes on by itself.");
                                }
                            } else if (m_kind == kMsgAccount) {  // (9.42) exe to exe: never handed to the script
                                uint32_t acct = 0;
                                if (!parse_account_text(m_payload, acct)) {
                                    log("Ignored a malformed account message from the other player.");
                                } else if (acct != peer_account) {
                                    peer_account = acct;
                                    st.peer_account = acct;
                                    log("The other player's PC uses Steam account " + std::to_string(acct) +
                                        (acct == my_account ? " (the same as this PC's: loopback, or one Steam account on both)" : "") + ".");
                                    publish_saves();
                                }
                            } else {
                            InMessage im;
                            im.id = m_id;
                            im.kind = m_kind;
                            fair_chat(m_kind, m_payload);  // (13.134)
                            im.payload = m_payload;
                            rec_message(RecDir::In, their_slot(), m_kind, m_payload);  // (13.9998)
                            inbox_add(std::move(im));
                            ++st.messages_received;
                            if (lobby.i_host() && bridge.routes().fwd.count(m_kind)) log_world(m_kind, m_payload);  // (13.31)
                            // (13.30) the first joiner changed the shared world: players 3 and 4 hear it from the host
                            if (hub_with_extras() && (bridge.routes().fwd.count(m_kind) || bridge.routes().live.count(m_kind)))
                                for (uint64_t x : steam_->extra_ids())
                                    if (lobby.has(x)) queue_extra(x, m_kind, m_payload);
                            }
                        }
                    }
                    break;
                case static_cast<int>(PacketType::MessageAck):
                    if (decode_message_ack(buf, len, ack)) {
                        for (auto it = pending_msgs.begin(); it != pending_msgs.end(); ++it) {
                            if (it->id == ack.id) {
                                pending_msgs.erase(it);
                                break;
                            }
                        }
                    }
                    break;
                case static_cast<int>(PacketType::State): {
                    uint32_t s_session = 0, s_seq = 0;
                    std::string s_payload;
                    if (decode_state(buf, len, s_session, s_seq, s_payload)) {
                        const bool newer = !have_state_pkt || s_session != remote_state_session ||
                                           static_cast<int32_t>(s_seq - remote_state_seq) > 0;
                        if (newer) {
                            have_state_pkt = true;
                            remote_state_session = s_session;
                            remote_state_seq = s_seq;
                            ++st.states_received;
                            bridge.publish_state(s_seq, st.states_received, s_payload);
                            rec_.enemies(RecDir::In, s_payload, Clock::now());  // (13.9998)
                        }
                    }
                    break;
                }
                case static_cast<int>(PacketType::Seed):  // (13.66)
                    if (!loop_mode) seed_packet(lobby_peer_, buf, len);
                    break;
                case static_cast<int>(PacketType::FileBegin): {
                    uint32_t fid = 0, ftotal = 0, fcrc = 0;
                    uint16_t fslot = 0;
                    std::string flabel;
                    // (12.119) a bug report's file (slot kBugSlot): kept apart from the saves, whatever the save settings are
                    if (decode_file_begin(buf, len, fid, ftotal, fcrc, fslot, flabel) && fslot == kBugSlot) {
                        if (ftotal <= (64u << 20) && flabel.compare(0, 4, "bug|") == 0) {
                            bug_in = InFile{};
                            bug_in.active = true;
                            bug_in.id = fid;
                            bug_in.total = ftotal;
                            bug_in.crc = fcrc;
                            bug_in.label = flabel;
                            bug_in.data.reserve(ftotal);
                            bug_in_ours = !bug_get.id().empty() && flabel.compare(4, bug_get.id().size() + 1, bug_get.id() + "|") == 0;
                            if (bug_in_ours) bug_get.part(0, Clock::now());  // (13.66: only for the report that was filed here)
                        }
                        break;
                    }
                    fid = ftotal = fcrc = 0;
                    fslot = 0;
                    flabel.clear();
                    if (!save_sync_on) break;  // we are not labelling/sharing saves: ignore
                    if (!cfg_.share_save_files) {  // (12.16) saves are labelled, not sent: a file from an older tool is ignored
                        if (!warned_file_ignored) {
                            warned_file_ignored = true;
                            log("The other player's tool tried to send a save file. Saves are only labelled now, so it was ignored (both of you can update re7mp.exe).");
                        }
                        break;
                    }
                    if (decode_file_begin(buf, len, fid, ftotal, fcrc, fslot, flabel)) {
                        in_file = InFile{};
                        in_file.active = true;
                        in_file.id = fid;
                        in_file.total = ftotal;
                        in_file.crc = fcrc;
                        in_file.slot = fslot;
                        in_file.label = flabel;
                        in_file.data.reserve(ftotal);
                    }
                    break;
                }
                case static_cast<int>(PacketType::FileChunk): {
                    uint32_t fid = 0, foff = 0;
                    const uint8_t* fbytes = nullptr;
                    size_t fn = 0;
                    if (bug_in.active && decode_file_chunk(buf, len, fid, foff, fbytes, fn) && fid == bug_in.id) {  // (12.119)
                        if (foff == bug_in.data.size() && bug_in.data.size() + fn <= bug_in.total) {
                            bug_in.data.insert(bug_in.data.end(), fbytes, fbytes + fn);
                            if (bug_in_ours) bug_get.part(bug_in.data.size(), Clock::now());  // (13.66)
                        } else { log("Bug report: a file from the other player arrived out of order; dropped."); bug_in.active = false; if (bug_in_ours) bug_get.file_over(bug_in.total, false, Clock::now()); }
                        break;
                    }
                    if (!save_sync_on || !in_file.active) break;
                    if (decode_file_chunk(buf, len, fid, foff, fbytes, fn) && fid == in_file.id) {
                        if (foff == in_file.data.size() && in_file.data.size() + fn <= in_file.total) {
                            in_file.data.insert(in_file.data.end(), fbytes, fbytes + fn);
                        } else {
                            log("A received save arrived out of order; dropping it.");
                            in_file.active = false;
                        }
                    }
                    break;
                }
                case static_cast<int>(PacketType::FileEnd): {
                    uint32_t fid = 0;
                    if (bug_in.active && decode_file_end(buf, len, fid) && fid == bug_in.id) {  // (12.119)
                        InFile f = std::move(bug_in);
                        bug_in = InFile{};
                        if (f.data.size() != f.total || crc32(f.data.data(), f.data.size()) != f.crc) {
                            log("Bug report: a file from the other player arrived damaged; dropped.");
                            if (bug_in_ours) bug_get.file_over(f.total, false, Clock::now());  // (13.66)
                        } else {
                            const size_t b1 = f.label.find('|', 4);
                            Engine::BugFile bf;
                            bf.id = b1 == std::string::npos ? std::string() : f.label.substr(4, b1 - 4);
                            bf.name = b1 == std::string::npos ? std::string("file") : f.label.substr(b1 + 1);
                            bf.data.assign(f.data.begin(), f.data.end());
                            std::lock_guard<std::mutex> g(mu_);
                            if (bug_files_in_.size() < 32) bug_files_in_.push_back(std::move(bf));
                            if (bug_in_ours) bug_get.file_over(f.total, true, Clock::now());  // (13.66)
                        }
                        break;
                    }
                    if (!save_sync_on || !in_file.active) break;
                    if (decode_file_end(buf, len, fid) && fid == in_file.id) {
                        InFile f = std::move(in_file);
                        in_file = InFile{};
                        if (f.data.size() != f.total || crc32(f.data.data(), f.data.size()) != f.crc) {
                            last_save_event = "A save from the other player arrived damaged and was discarded.";
                            log(last_save_event);
                        } else {
                            const std::string from = st.remote_name.empty() ? "the other player" : st.remote_name;
                            // A save is bound to the Steam account that wrote it; the game calls another account's save "corrupted".
                            // Make it name THIS account before it goes into the folder (see save_resign.hpp). Nothing here changes
                            // the network protocol: the sender's file is sent exactly as it was.
                            std::vector<uint8_t> install = f.data;
                            const ResignResult rr = resign_for_this_pc(install, cfg_.save_dir, manifest);
                            const SlotPick pick = pick_slot_ex(cfg_.save_dir, f.slot, manifest);
                            const int slot = pick.slot;
                            std::error_code sec_ec;
                            if (!rr.install()) {
                                last_save_event = "The co-op save from " + from + " was NOT installed: " + rr.detail + ".";
                                log(last_save_event);
                            } else if (slot < 0) {
                                // (9.32) the game lists only kMaxSlot saves: with all of them taken, a co-op copy would be replaced, but there is none
                                last_save_event = "No save slot for the co-op save from " + from + ": the game lists only " + std::to_string(kMaxSlot) +
                                                  " saves and all of them hold saves of your own (no co-op copy that could be replaced). Delete one in the game, then ask " +
                                                  from + " to save again.";
                                log(last_save_event);
                            } else if (!write_save_file(cfg_.save_dir, slot, install)) {
                                last_save_event = "Could not write the co-op save from " + from + " to the save folder.";
                                log(last_save_event);
                            } else {
                                const std::filesystem::path file = cfg_.save_dir / slot_filename(slot);
                                watcher->ignore_current(file);
                                // Read it back: what is on disk must be what we wrote (nothing else may hold or rewrite the file).
                                const uint32_t install_crc = crc32(install.data(), install.size());
                                std::vector<uint8_t> back;
                                if (!read_whole_file(file, back) || back.size() != install.size() ||
                                    crc32(back.data(), back.size()) != install_crc) {
                                    last_save_event = "The co-op save from " + from + " was written to " + slot_filename(slot) +
                                                      " but reading it back gave other data: it is NOT marked CO-OP. (Is something else using that file?)";
                                    log(last_save_event);
                                } else {
                                    CoopEntry e;
                                    e.slot = slot;
                                    e.label = f.label;
                                    e.from = from;
                                    e.partner = from;
                                    e.role = "received";
                                    e.partner_account = peer_account;
                                    e.when = timestamp_now();
                                    e.crc = install_crc;  // of what is on disk (re-signing changes it), so the 5-second check keeps working
                                    e.size = install.size();
                                    e.from_slot = f.slot;
                                    switch (pick.how) {
                                        case SlotChoice::SameSave:
                                            e.why = "it replaced the earlier copy from " + from + " of the same save";
                                            break;
                                        case SlotChoice::LowestFree:
                                            e.why = "it went into slot " + std::to_string(slot) + ", the lowest free one (the game lists only " + std::to_string(kMaxSlot) +
                                                    " saves, so there was no free slot past your highest save)";
                                            break;
                                        case SlotChoice::ReplacedOldestCopy:
                                            e.why = "all " + std::to_string(kMaxSlot) + " save slots were taken, so it replaced your oldest co-op copy (from " +
                                                    (pick.replaced_from.empty() ? std::string("the other player") : pick.replaced_from) +
                                                    (pick.replaced_when.empty() ? std::string() : ", received " + pick.replaced_when) +
                                                    "): the game lists only " + std::to_string(kMaxSlot) + " saves";
                                            break;
                                        default:
                                            e.why = "it went into slot " + std::to_string(slot) + ", one past your highest save, so it cannot collide with a save of your own";
                                            break;
                                    }
                                    if (rr.kind == ResignKind::Resigned) e.why += "; " + rr.detail;
                                    manifest.upsert(e);
                                    verify_seen[slot] = std::filesystem::last_write_time(file, sec_ec);
                                    ++st.saves_received;
                                    last_save_event = "Co-op save from " + from + " installed in slot " + std::to_string(slot) + " (" +
                                                      slot_filename(slot) + ", checked: the file holds what was written; " + e.why + "): " + f.label;
                                    log(last_save_event);
                                }
                            }
                        }
                        publish_saves();
                    }
                    break;
                }
                default: break;  // not ours, or a different protocol version
            }
        }
        if (n == 0 || Clock::now() - reading_since > milliseconds(10)) break;
        }  // (reads)
        if (link_over) break;

        // Hand received messages to the Lua script (retried if Lua happened to have the file open).
        if (inbox_dirty) {
            if (bridge.publish_messages(session, inbox.window(), inbox.top(), inbox.lost(), inbox.skipped())) inbox_dirty = false;
        }
        if (inbox.lost() > inbox_lost && now - inbox_lost_at >= seconds(5)) {  // (13.135)
            log("Your game has not read its messages for a long time: " + std::to_string(inbox.lost() - inbox_lost) + " of the oldest are gone.");
            inbox_lost = inbox.lost();
            inbox_lost_at = now;
        }

        watch_step("the state for the window");
        // 4. Connection state, with a log line whenever it changes.
        const auto t = Clock::now();
        const bool now_hooked = st.have_local && (t - last_local) < milliseconds(1500);
        const bool now_peer = st.have_remote && (t - last_remote) < seconds(3);
        if (now_hooked != hooked) {
            hooked = now_hooked;
            log(hooked ? "Game hooked: the Lua script is sending positions."
                       : "Game stopped sending positions (menu, loading screen, or the game closed).");
        }
        // (12.158) did the script get RE7 to use the co-op folder? (13.119) It may still be waiting for a quiet moment at the title, so the file is looked at once a second and only a new answer is said.
        if (hooked && coop_on && t - folder_looked >= seconds(1)) {
            folder_looked = t;
            std::ifstream sf(cfg_.data_dir / "re7mp_savefolder.json", std::ios::binary);
            const std::string text((std::istreambuf_iterator<char>(sf)), std::istreambuf_iterator<char>());
            const int answer = save_folder_answer(text);
            if (answer >= 0 && answer != folder_said) {
                folder_said = answer;
                log(answer == 1 ? "RE7 is using your co-op saves."
                                : "WARNING: RE7 is NOT using the co-op saves in this session, so it can write over your single-player ones. Close RE7 and press Start again.");
            }
        }
        if (now_peer != peer_active) {
            peer_active = now_peer;
            log(peer_active ? "Peer connected: receiving positions." : "Peer went quiet.");
        }
        st.game_hooked = hooked;
        st.peer_active = peer_active;
        st.last_save_event = last_save_event;
        {
            std::lock_guard<std::mutex> g(mu_);
            status_ = st;
        }
    }

    { std::lock_guard<std::mutex> g(voice_mu_); voice_room_ = VoiceRoom{}; voice_out_.clear(); voice_in_.clear(); }  // (13.207) nobody is here any more
    link_log.stop(watch_ms());
    link_write();
    if (coop_on) look_at_coop(true);  // a save made just before Stop
    st.running = false;
    st.game_hooked = false;
    st.peer_active = false;
    {
        std::lock_guard<std::mutex> g(mu_);
        status_ = st;
    }
    running_ = false;
}

}  // namespace re7mp
