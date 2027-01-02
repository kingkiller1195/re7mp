// (10.10) The Steam relay transport: the same ITransport the TCP one is, over ISteamNetworkingMessages (see steam_api.hpp for how and why).
// (10.13) It no longer waits for the game to say something: each side sends a tiny hello at once and every second until it hears the other (then a
// quiet keepalive), because "relay ready (100)" only says Steam's network is up. The session with the friend only exists once somebody SENDS, and the
// engine sends nothing until the Lua script writes a pose. The log also carries the session's own state, so a failure says where it stopped.
// Datagrams go out as RELIABLE messages (retransmitted and kept in order, like the TCP link the rest of the engine was written for), addressed to the
// friend's SteamID64. Only that friend's messages are taken; anyone else's are counted and dropped.
#pragma once
#include <chrono>
#include <cstring>
#include <map>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "peers.hpp"  // (13.24)
#include "steam_api.hpp"
#include "transport.hpp"

namespace re7mp {

class SteamTransport : public ITransport {
public:
    using Clock = std::chrono::steady_clock;

    // Starts Steam (api->init), refuses a peer that is not a player's Steam ID or is the player itself, and accepts the peer's session.
    // nullptr, with the reason in err, when it cannot.
    static std::unique_ptr<SteamTransport> create(std::unique_ptr<ISteamApi> api, uint64_t peer_id, std::string& err);

    ~SteamTransport() override;

    bool send(const void* data, size_t len) override;
    int recv(void* buf, size_t cap, int timeout_ms) override;
    bool take_status(std::string& msg) override;
    bool send_fast(const void* data, size_t len) override { return send_fast_to(peer_, data, len); }  // (13.207) Steam's unreliable way: a lost one is not sent again
    bool send_fast_to(uint64_t id, const void* data, size_t len);
    size_t queued() const override { return api_ ? api_->queued() : 0; }  // (13.9996)

    bool connected() const { return connected_; }
    uint64_t peer_id() const { return peer_; }
    uint64_t self_id() const { return self_; }
    uint64_t strays() const { return strays_; }        // messages from anyone but the friend (dropped)
    uint64_t send_failures() const { return send_failures_; }
    int relay_status() const { return relay_seen_; }
    uint64_t hellos_sent() const { return hellos_sent_; }
    uint64_t hellos_seen() const { return hellos_seen_; }
    bool is_hello(const std::vector<uint8_t>& d) const { return d.size() == 8 && std::memcmp(d.data(), "S7HI", 4) == 0; }

    // (12.35) STEAM'S OWN INVITES. `connect_line` is the invite line (invite.hpp) a friend's "Join Game" hands to their exe. While nobody has connected the friends
    // list says "waiting for a friend" and carries that line (so "Join Game" appears); once the friend is connected the line is taken away (two players is the
    // limit until the relay, and a full game must not be offered), and it comes back if the link is lost. Cleared when the transport ends.
    void set_presence(const std::string& connect_line) {
        presence_connect_ = connect_line;
        presence_dirty_ = true;
    }
    uint64_t joins_ignored() const { return joins_ignored_; }

    // (13.24) THE LOBBY FOR UP TO 4 (peers.hpp). Off unless the host ticked "4-player lobby (experimental)": then this is the HUB. The first friend who
    // reaches it becomes the PRIMARY (peer_id(): the two-player partner of all the old code; game data goes only to and from it in step 1). Up to
    // max_joiners - 1 more become EXTRAS: their messages wait in recv_extra (the engine reads only the lobby's from them), each has its own hellos and
    // is dropped after kJoinerGoneMs of silence. Friends who knock are let in by accepting their session (Steam delivers nothing from a stranger
    // until accepted): the friends list is asked again every minute and every online friend's session is accepted every 2 s while a slot is free.
    static std::unique_ptr<SteamTransport> create_hub(std::unique_ptr<ISteamApi> api, int max_joiners, std::string& err);
    void set_hub(bool on, int max_joiners);   // a joiner who became the host turns it on
    bool hub() const { return hub_; }
    bool send_to(uint64_t id, const void* data, size_t len);  // to the primary or to one extra
    bool recv_extra(uint64_t& from, std::vector<uint8_t>& out);
    bool take_left(uint64_t& id);             // a player gone for kJoinerGoneMs (hub only)
    void ban(uint64_t id);                    // Kick: refused until this link ends; a freed primary slot goes to the first extra still here
    bool is_banned(uint64_t id) const;
    void retarget(uint64_t id);               // the primary becomes this player (a joiner whose host changed, or the new hub's first joiner)
    void expect(uint64_t id);                 // hub: a known member (after the host changed) is greeted now instead of waiting for its knock
    std::vector<uint64_t> extra_ids() const;  // the extras, connected or not
    bool extra_connected(uint64_t id) const;
    uint32_t links() const override { return links_to(peer_); }  // (13.110)
    uint32_t links_to(uint64_t id) const {
        const auto i = back_.find(id);
        return (i == back_.end() ? 0 : i->second) + (api_ ? api_->links(id) : 0);
    }

    // Tests drive time themselves.
    void set_clock_for_tests(std::function<Clock::time_point()> now) { now_ = std::move(now); }

    static constexpr int kLostAfterMs = 10000;   // nothing from the friend for this long = the link is called lost
    static constexpr int kAcceptEveryMs = 2000;  // until the first message: the session is accepted again this often (a friend who started later)
    static constexpr int kHelloEveryMs = 1000;   // (10.13) until the first message: a hello this often
    static constexpr int kKeepAliveMs = 4000;    // (10.13) afterwards, when nothing else has been sent for this long
    static constexpr int kSessionPollMs = 500;   // (10.13) how often the session's state is looked at (logged when it changes)
    static constexpr int kStuckHintMs = 20000;   // (10.13) silent for this long: the log says what Steam says about the session and what to check

private:
    SteamTransport() = default;
    void pump();
    void say(const std::string& s) {
        if (!api_ || !api_->ip_link()) status_.push_back(s);  // (13.9996: over an IP address the link says it itself, see pump)
    }
    bool raw_send(const void* data, size_t len);  // the send + its one-line complaint when Steam refuses
    void send_hello(Clock::time_point now);
    void poll_session(Clock::time_point now);
    void tell_stuck(Clock::time_point now);
    void update_presence();  // (12.35)
    bool raw_send_to(uint64_t to, const void* data, size_t len);  // (13.24)
    void hello_to(uint64_t to);                                   // (13.24)
    bool hub_take(SteamMessage& m, Clock::time_point now);        // (13.24) a message from someone who is not the primary
    void hub_upkeep(Clock::time_point now);                       // (13.24)
    void drop_primary(Clock::time_point now);                     // (13.24)
    int joiners_here() const;                                     // (13.24) the primary (if heard) and the connected extras

    struct Extra {  // (13.24)
        uint64_t id = 0;
        bool connected = false;
        Clock::time_point last_rx{}, last_tx{};
    };

    std::unique_ptr<ISteamApi> api_;
    uint64_t peer_ = 0, self_ = 0;
    std::string peer_name_;
    std::deque<std::vector<uint8_t>> inbox_;
    std::deque<std::string> status_;
    bool connected_ = false, ever_connected_ = false;
    std::map<uint64_t, uint32_t> back_;  // (13.110) how often each player was heard again after a silence
    int relay_seen_ = -1000;
    uint64_t strays_ = 0, send_failures_ = 0;
    int last_send_result_ = 1;
    uint64_t fails_since_log_ = 0;  // (12.136)
    Clock::time_point last_fail_log_{};  // (12.136)
    bool stray_told_ = false;
    std::function<Clock::time_point()> now_ = [] { return Clock::now(); };
    Clock::time_point last_rx_{}, last_accept_{}, last_relay_check_{};
    Clock::time_point started_{}, last_tx_{}, last_session_check_{}, last_stuck_{};
    bool have_rx_ = false;
    uint64_t hellos_sent_ = 0, hellos_seen_ = 0;
    uint32_t hello_seq_ = 0;
    int session_state_seen_ = -1, session_reason_seen_ = 0;
    uint32_t session_relay_seen_ = 0;
    int stuck_told_ = 0;
    std::string presence_connect_;  // (12.35)
    bool presence_dirty_ = false, presence_connected_ = false, presence_set_ = false, presence_told_ = false, presence_fail_told_ = false;
    uint64_t joins_ignored_ = 0;
    // (13.24) the hub
    bool hub_ = false, full_told_ = false;
    int max_joiners_ = 1;
    std::vector<Extra> extras_;
    std::deque<std::pair<uint64_t, std::vector<uint8_t>>> extra_inbox_;
    std::deque<uint64_t> left_;
    std::vector<uint64_t> banned_, friends_;
    Clock::time_point last_knock_{}, last_friends_{};
    bool friends_read_ = false;
};

}  // namespace re7mp
