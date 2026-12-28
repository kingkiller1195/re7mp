#pragma once
// (13.9996, 26 Dec, the owner: "4 player support for radmin, just make it so the host doesnt need to put the ips in but the joiners put the hosts ip in and allow up to 4
// players") THE LOBBY OVER AN IP ADDRESS (Radmin VPN, or a forwarded port). The lobby for up to 4 (peers.hpp, steam_transport.cpp, engine.cpp) only knew Steam, and one
// TcpTransport holds one other player. As local_link.hpp does for games on one PC, this stands where Steam stands: the same ISteamApi, over TCP.
//   * The host listens on its port and takes anybody who gets there, up to 3 joiners; its "Allow only" list is optional.
//   * A joiner connects to the host's address, and again every second when the link drops.
//   * Joiners have no link to each other: a message for another joiner goes to the host's PC, which passes it on. So "Give host" works while that PC's launcher runs;
//     when it is gone, the joiners cannot reach each other (over Steam they can).
// On the wire: each side first sends 16 bytes (kIpMagic, then the joiner's id / the host's answer); then frames of u32 length, u64 player (to the host: who it is for;
// from the host: who sent it) and the message. The magic's first two bytes are a frame length the link before 13.9996 refuses, so an old version drops the connection at once.
#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "steam_api.hpp"

namespace re7mp {

// Made-up ids, as in local_link.hpp: accounts Steam has not given out. The host has the lowest (the lower id hosts); a joiner's is its own (ip_link_player_id).
constexpr uint64_t kIpLinkBase = kSteamId64Base + 0xFE000000ull;
constexpr uint64_t kIpLinkHost = kIpLinkBase + 1;
inline bool is_ip_joiner_id(uint64_t id) { return id > kIpLinkHost && id <= kIpLinkBase + 0xFFFFFF; }

// This player's id as a joiner: a random number kept in the data folder, mixed with the PC's name (a copied game folder must not give two players one id). The same after a
// restart, so the host knows the player again instead of holding the old place for half a minute.
uint64_t ip_link_player_id(const std::filesystem::path& data_dir);

// This PC's IPv4 addresses, for "tell the others this": Radmin VPN's (26.x.x.x) first.
std::vector<std::string> my_ipv4_addresses();

class IpLink : public ISteamApi {
public:
    using Clock = std::chrono::steady_clock;
    struct Options {
        bool host = false;
        std::string address;  // joiner: the host's. Host: only "127.0.0.1" means something (this PC only: the tests)
        uint16_t port = 27015;
        uint64_t id = kIpLinkHost;
        std::string name;
        int max_joiners = 3;
        std::vector<std::string> allow;  // host: only these addresses; empty = anyone
    };
    explicit IpLink(Options o) : o_(std::move(o)) {}
    ~IpLink() override;

    bool init(std::string& err) override;
    void run_callbacks() override { pump(); }
    uint64_t self_id() override { return o_.id; }
    std::string self_name() override { return o_.name; }
    int relay_status() override { return 100; }
    std::vector<SteamFriendInfo> friends() override { return {}; }
    bool accept_session(uint64_t) override { return true; }
    int send(uint64_t peer, const void* data, size_t len, bool reliable) override;
    void receive(std::vector<SteamMessage>& out, int max) override;
    bool set_rich_presence(const std::string&, const std::string&) override { return true; }  // (nobody to tell)
    bool ip_link() const override { return true; }
    uint32_t links(uint64_t peer) const override { const auto i = links_.find(peer); return i == links_.end() ? 0 : i->second; }
    bool take_note(std::string& line) override;
    void block(uint64_t peer) override;
    size_t queued() const override;

private:
    static constexpr uintptr_t kNoSock = static_cast<uintptr_t>(-1);
    static constexpr size_t kMaxFrame = 65536;
    static constexpr size_t kMaxOut = 1024 * 1024;  // a player who takes nothing any more: full, as Steam would say (25)
    static constexpr size_t kMaxInbox = 20000;
    static constexpr int kShakeMs = 5000;           // connected, but no greeting: closed
    static constexpr int kQuietMs = 15000;          // every link carries something at least every 4 s (SteamTransport::kKeepAliveMs)

    struct Conn {
        uintptr_t s = static_cast<uintptr_t>(-1);
        uint64_t id = 0;      // 0: not greeted yet
        uint32_t ip = 0;
        std::vector<uint8_t> in, out;
        size_t in_off = 0, out_off = 0;
        Clock::time_point since{}, last_rx{};
        bool dead = false;
        std::string why;
    };

    void pump();
    void pump_host(Clock::time_point now);
    void pump_join(Clock::time_point now);
    void read(Conn& c, Clock::time_point now);
    void parse(Conn& c, Clock::time_point now);
    void greeted(Conn& c, const uint8_t* p, Clock::time_point now);
    void flush(Conn& c);
    void queue(Conn& c, uint64_t player, const uint8_t* data, size_t len);
    void kill(Conn& c, const std::string& why);
    void shut(Conn& c);
    Conn* find(uint64_t id);
    void note(const std::string& s) { notes_.push_back(s); }

    Options o_;
    bool wsa_ = false;
    uintptr_t listen_ = kNoSock;
    uintptr_t connecting_ = kNoSock;
    uint32_t host_ip_ = 0;
    std::deque<Conn> conns_;  // host: the joiners; joiner: the one to the host
    std::deque<SteamMessage> inbox_;
    std::deque<std::string> notes_;
    std::vector<uint32_t> banned_ips_, allowed_ips_;
    std::vector<uint64_t> banned_ids_;
    std::map<uint64_t, uint32_t> links_;  // (13.110)
    std::string last_note_;   // the same trouble is written once a minute
    Clock::time_point last_note_at_{}, next_connect_{}, connect_started_{}, trying_since_{};
    int early_drops_ = 0;     // joiner: connections in a row the host closed without an answer
    void trouble(const std::string& s, Clock::time_point now);
};

}  // namespace re7mp
