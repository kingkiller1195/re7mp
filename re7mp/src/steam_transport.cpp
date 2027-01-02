#include "steam_transport.hpp"

#include <algorithm>
#include <cstring>
#include <thread>

namespace re7mp {

namespace {
const char* relay_words(int s) {
    if (s == 100) return "ready";
    if (s == 3) return "connecting";
    if (s == 2) return "waiting for a network configuration";
    if (s == 1) return "waiting";
    if (s == 0) return "not started";
    return "not available";
}
}  // namespace

std::unique_ptr<SteamTransport> SteamTransport::create(std::unique_ptr<ISteamApi> api, uint64_t peer_id, std::string& err) {
    if (!api) {
        err = "Steam is not available in this build";
        return nullptr;
    }
    if (peer_id < kSteamIdIndividualMin || peer_id > kSteamIdIndividualMax) {
        err = "enter the other player's Steam ID (17 digits, starting 7656119...), or paste their invite line";
        return nullptr;
    }
    if (!api->init(err)) {
        if (err.empty()) err = "Steam could not be started";
        return nullptr;
    }
    const uint64_t self = api->self_id();
    if (self == 0) {
        err = "Steam started but says nobody is signed in";
        return nullptr;
    }
    if (self == peer_id) {
        err = "that is your own Steam ID: enter the OTHER player's";
        return nullptr;
    }
    std::unique_ptr<SteamTransport> t(new SteamTransport());
    t->api_ = std::move(api);
    t->self_ = self;
    t->peer_ = peer_id;
    t->last_rx_ = t->last_accept_ = t->last_relay_check_ = t->started_ = t->last_tx_ = t->last_session_check_ = t->last_stuck_ = t->now_();
    t->api_->accept_session(peer_id);
    const std::string app = t->api_->app_text();
    t->say("Steam: signed in as " + t->api_->self_name() + " (Steam ID " + std::to_string(self) + (app.empty() ? "" : ", " + app) + "); waiting for " +
           std::to_string(peer_id) + " over Steam's relay (" + (steam_i_host(self, peer_id) ? "you host" : "they host") + ", the lower Steam ID hosts).");
    t->send_hello(t->started_);  // the session starts now, not when the game first writes something
    return t;
}

SteamTransport::~SteamTransport() {
    if (api_ && presence_set_) api_->clear_rich_presence();  // (12.35) the friends list stops offering "Join Game" for a link that is gone
    if (api_ && peer_) api_->close_session(peer_);  // the next Start begins a clean session
    if (api_) for (const auto& x : extras_) api_->close_session(x.id);  // (13.24) and the lobby's other players
}

// (12.35) What the friends list shows. Called when the presence was just set, or the link went from waiting to connected or back.
void SteamTransport::update_presence() {
    presence_dirty_ = false;
    // (13.24) a hub stays open ("Join Game" offered) while a slot is free; a two-player link closes once the partner is there, as before
    const bool full = connected_ && (!hub_ || joiners_here() >= max_joiners_);
    presence_connected_ = full;
    if (presence_connect_.empty()) return;
    const bool a = api_->set_rich_presence("status", full ? "Resident Evil 7 co-op: playing together"
                                                          : (connected_ ? "Resident Evil 7 co-op: playing, room for more" : "Resident Evil 7 co-op: waiting for a friend"));
    const bool b = api_->set_rich_presence("connect", full ? std::string() : presence_connect_);
    if (a && b) {
        presence_set_ = true;
        if (!presence_told_) {
            presence_told_ = true;
            say("Steam: your friends list now says you are hosting Resident Evil 7 co-op: a friend can use Steam's \"Join Game\" (right-click you in their friends list), "
                "or you can use \"Invite to Game\" in the Steam overlay.");
        }
    } else if (!presence_fail_told_) {
        presence_fail_told_ = true;
        say("Steam: could not set your Steam status (this steam_api64.dll has no rich presence): \"Join Game\" will not show. Use \"Invite a friend...\" in the launcher instead.");
    }
}

bool SteamTransport::raw_send(const void* data, size_t len) {
    if (peer_ == 0) return false;  // (13.24) a hub nobody has reached yet
    return raw_send_to(peer_, data, len);
}

bool SteamTransport::raw_send_to(uint64_t to, const void* data, size_t len) {
    const int r = api_->send(to, data, len, true);
    // (12.136) a refusal is written once per 10 s at most, with how many came since: the 12.134 host log had ~460 lines of answer 25 in two seconds
    if (r != 1) {
        ++fails_since_log_;
        const auto t = now_();
        if (r != last_send_result_ || t - last_fail_log_ >= std::chrono::seconds(10)) {
            say("Steam: sending failed (Steam's answer " + std::to_string(r) + (r == 25 ? ": its send queue is full" : "") + ", " + std::to_string(fails_since_log_) +
                " refused since the last line); it is tried again with the next packet.");
            last_fail_log_ = t;
            fails_since_log_ = 0;
        }
    }
    last_send_result_ = r;
    if (r != 1) {
        ++send_failures_;
        return false;
    }
    if (to == peer_) last_tx_ = now_();
    return true;
}

// A hello is 8 bytes: "S7HI" and a counter. It is eaten here (it never reaches the engine) but it counts as hearing the other player.
void SteamTransport::send_hello(Clock::time_point now) {
    if (peer_ == 0) return;  // (13.24) a hub nobody has reached yet
    uint8_t h[8] = {'S', '7', 'H', 'I', 0, 0, 0, 0};
    const uint32_t n = ++hello_seq_;
    std::memcpy(h + 4, &n, sizeof(n));
    last_tx_ = now;
    if (raw_send(h, sizeof(h))) ++hellos_sent_;
}

// What Steam says about the session with the friend, logged when it changes: this is what separates "the other side never answered" from "Steam gave
// up on the route" from "we never started a session at all".
void SteamTransport::poll_session(Clock::time_point now) {
    if (peer_ == 0) return;  // (13.24)
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_session_check_).count() < kSessionPollMs) return;
    last_session_check_ = now;
    const SteamSessionInfo si = api_->session_info(peer_);
    if (!si.known) return;
    if (si.state == session_state_seen_ && si.end_reason == session_reason_seen_ && si.pop_relay == session_relay_seen_) return;
    session_state_seen_ = si.state;
    session_reason_seen_ = si.end_reason;
    session_relay_seen_ = si.pop_relay;
    std::string t = std::string("Steam: the session with the other player is ") + session_state_words(si.state);
    if (si.state == 3 || si.state == 2) {
        const std::string pr = pop_text(si.pop_remote), pl = pop_text(si.pop_relay);
        if (!pl.empty()) t += ", through the " + pl + " relay";
        else if (si.state == 3) t += ", on a direct path";
        if (!pr.empty()) t += " (their side: " + pr + ")";
    }
    if (si.end_reason != 0) t += " [reason " + std::to_string(si.end_reason) + (si.end_debug.empty() ? "" : ": " + si.end_debug) + "]";
    t += ".";
    say(t);
}

// Silent for kStuckHintMs: say what is known and what to check (again every minute, five times at most).
void SteamTransport::tell_stuck(Clock::time_point now) {
    const auto since = std::chrono::duration_cast<std::chrono::milliseconds>(now - started_).count();
    if (have_rx_ || since < kStuckHintMs || peer_ == 0) return;  // (13.24: a hub waits for friends to knock, it is not stuck)
    if (stuck_told_ > 0 && std::chrono::duration_cast<std::chrono::milliseconds>(now - last_stuck_).count() < 60000) return;
    if (stuck_told_ >= 5) return;
    ++stuck_told_;
    last_stuck_ = now;
    const SteamSessionInfo si = api_->session_info(peer_);
    std::string t = "Steam: nothing has come from " + std::to_string(peer_) + " after " + std::to_string(since / 1000) + " s (" + std::to_string(hellos_sent_) +
                    " hellos sent, " + std::to_string(send_failures_) + " refused by Steam";
    if (si.known) t += std::string("; the session is ") + session_state_words(si.state);
    t += "). Check that the other player has pressed Start with YOUR Steam ID (" + std::to_string(self_) +
         "), that Steam is running and signed in on both PCs (different accounts), and that both of you run this same build.";
    if (si.known && si.state == 0) t += " Steam has no session at all: the first send did not start one.";
    if (si.known && (si.state == 1 || si.state == 2)) t += " Steam is still trying to reach them: their copy of the exe probably has not started the link yet, or Steam's request is not reaching it.";
    say(t);
}

void SteamTransport::pump() {
    const auto now = now_();
    api_->run_callbacks();
    for (std::string line; api_->take_note(line);) status_.push_back(line);  // (13.9996)

    std::vector<SteamMessage> msgs;
    api_->receive(msgs, 64);
    for (auto& m : msgs) {
        if (!banned_.empty() && is_banned(m.from)) continue;  // (13.24) kicked: nothing of theirs is taken, nor counted
        // (13.24) a hub nobody has reached yet: the first friend who does is the primary (the two-player partner of all the old code)
        if (hub_ && peer_ == 0 && m.from != 0 && m.from != self_ && !is_banned(m.from) &&
            std::none_of(extras_.begin(), extras_.end(), [&](const Extra& x) { return x.id == m.from; })) {
            peer_ = m.from;
            have_rx_ = connected_ = false;
            last_rx_ = last_accept_ = now;
            api_->accept_session(peer_);
            presence_dirty_ = true;
            say("Steam: " + std::to_string(peer_) + " joined your lobby.");
        }
        if (m.from != peer_) {
            if (hub_ && hub_take(m, now)) continue;  // (13.24)
            ++strays_;
            if (!stray_told_) {
                stray_told_ = true;
                say("Steam: a message from " + std::to_string(m.from) + " was ignored (you are connected to " + std::to_string(peer_) + " only).");
            }
            continue;
        }
        have_rx_ = true;
        last_rx_ = now;
        const bool was_connected = connected_;
        if (!connected_) {
            connected_ = true;
            ++back_[peer_];
            say(ever_connected_ ? "Steam: the other player is back (through Steam's relay)." : "Steam: connected to the other player through Steam's relay.");
            ever_connected_ = true;
        }
        if (is_hello(m.data)) {  // a hello: it only says "I am here" (and a hello gets one back, so the sender is heard even if it sends nothing else)
            ++hellos_seen_;
            if (!was_connected) send_hello(now);  // the first one (or the first after a loss) is answered at once
            continue;
        }
        inbox_.push_back(std::move(m.data));
    }

    if (connected_ && std::chrono::duration_cast<std::chrono::milliseconds>(now - last_rx_).count() > kLostAfterMs) {
        connected_ = false;
        say("Steam: nothing from the other player for " + std::to_string(kLostAfterMs / 1000) + " s (they may have stopped, or closed the game). Waiting.");
    }

    // (12.35) the friends list follows the link (waiting <-> connected); and a "Join Game" that reaches an exe that is already in a session is only logged
    if (presence_dirty_ || (connected_ && (!hub_ || joiners_here() >= max_joiners_)) != presence_connected_) update_presence();  // (13.24: full, not just connected)
    {
        uint64_t jf = 0;
        std::string jc;
        while (api_->take_join_request(jf, jc)) {
            ++joins_ignored_;
            say("Steam: " + std::to_string(jf) + " asked you to join them through Steam, but this link is already running: stop it first to join them (their invite: " + jc + ").");
        }
    }

    // The relay's state, when it changes (checked about twice a second).
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_relay_check_).count() >= 500) {
        last_relay_check_ = now;
        const int rs = api_->relay_status();
        if (rs != relay_seen_) {
            relay_seen_ = rs;
            say(std::string("Steam: the relay network is ") + relay_words(rs) + " (" + std::to_string(rs) + ").");
        }
    }

    // A friend who started later: until something has arrived, the session is accepted again every couple of seconds.
    if (peer_ != 0 && !have_rx_ && std::chrono::duration_cast<std::chrono::milliseconds>(now - last_accept_).count() >= kAcceptEveryMs) {
        last_accept_ = now;
        api_->accept_session(peer_);
    }

    // (10.13) Hellos: every second while the friend is not heard (never yet, or lost), then only when nothing else has been sent for a while.
    const auto since_tx = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_tx_).count();
    if (since_tx >= (connected_ ? kKeepAliveMs : kHelloEveryMs)) send_hello(now);

    poll_session(now);
    tell_stuck(now);
    if (hub_ || !extras_.empty()) hub_upkeep(now);  // (13.24)
}

// ---- (13.24) the hub ---------------------------------------------------------------------------------------------------------------------------------

std::unique_ptr<SteamTransport> SteamTransport::create_hub(std::unique_ptr<ISteamApi> api, int max_joiners, std::string& err) {
    if (!api) {
        err = "Steam is not available in this build";
        return nullptr;
    }
    if (!api->init(err)) {
        if (err.empty()) err = "Steam could not be started";
        return nullptr;
    }
    const uint64_t self = api->self_id();
    if (self == 0) {
        err = "Steam started but says nobody is signed in";
        return nullptr;
    }
    std::unique_ptr<SteamTransport> t(new SteamTransport());
    t->api_ = std::move(api);
    t->self_ = self;
    t->last_rx_ = t->last_accept_ = t->last_relay_check_ = t->started_ = t->last_tx_ = t->last_session_check_ = t->last_stuck_ = t->now_();
    t->set_hub(true, max_joiners);
    t->say("Steam: signed in as " + t->api_->self_name() + " (Steam ID " + std::to_string(self) + "). Your lobby is open for up to " +
           std::to_string(t->max_joiners_) + " friends: invite them, or they use Join Game on you in their Steam friends list.");
    return t;
}

void SteamTransport::set_hub(bool on, int max_joiners) {
    if (!on) {  // no longer the host: the others go to the new host (they follow the roster), their sessions here end
        for (const auto& x : extras_) api_->close_session(x.id);
        extras_.clear();
        extra_inbox_.clear();
    }
    hub_ = on;
    max_joiners_ = std::max(1, std::min(max_joiners, kMaxPlayers - 1));
    last_knock_ = Clock::time_point{};
    friends_read_ = false;
    presence_dirty_ = true;
}

bool SteamTransport::is_banned(uint64_t id) const { return std::find(banned_.begin(), banned_.end(), id) != banned_.end(); }

int SteamTransport::joiners_here() const {
    int n = (peer_ != 0 && connected_) ? 1 : 0;
    for (const auto& x : extras_) if (x.connected) ++n;
    return n;
}

std::vector<uint64_t> SteamTransport::extra_ids() const {
    std::vector<uint64_t> out;
    for (const auto& x : extras_) out.push_back(x.id);
    return out;
}

bool SteamTransport::extra_connected(uint64_t id) const {
    for (const auto& x : extras_) if (x.id == id) return x.connected;
    return false;
}

void SteamTransport::hello_to(uint64_t to) {
    uint8_t h[8] = {'S', '7', 'H', 'I', 0, 0, 0, 0};
    const uint32_t n = ++hello_seq_;
    std::memcpy(h + 4, &n, sizeof(n));
    if (raw_send_to(to, h, sizeof(h))) ++hellos_sent_;
}

bool SteamTransport::send_to(uint64_t id, const void* data, size_t len) {
    if (!api_ || len == 0 || id == 0) return false;
    if (id == peer_) return raw_send(data, len);
    for (auto& x : extras_) {
        if (x.id != id) continue;
        if (!raw_send_to(id, data, len)) return false;
        x.last_tx = now_();
        return true;
    }
    return false;
}

bool SteamTransport::send_fast_to(uint64_t id, const void* data, size_t len) {  // (13.207)
    if (!api_ || len == 0 || id == 0 || queued() >= kFastRoom) return false;
    bool here = id == peer_ && connected_;
    for (const auto& x : extras_) here = here || (x.id == id && x.connected);
    return here && api_->send(id, data, len, false) == 1;  // (a refusal is not worth a line: the next piece comes in a moment)
}

bool SteamTransport::recv_extra(uint64_t& from, std::vector<uint8_t>& out) {
    if (extra_inbox_.empty()) return false;
    from = extra_inbox_.front().first;
    out = std::move(extra_inbox_.front().second);
    extra_inbox_.pop_front();
    return true;
}

bool SteamTransport::take_left(uint64_t& id) {
    if (left_.empty()) return false;
    id = left_.front();
    left_.pop_front();
    return true;
}

// Someone who is not the primary: an extra, or a friend taking a free slot. false = not for the hub (counted as a stray by the caller).
bool SteamTransport::hub_take(SteamMessage& m, Clock::time_point now) {
    if (m.from == 0 || m.from == self_) return false;
    if (is_banned(m.from)) return true;  // kicked: swallowed
    Extra* x = nullptr;
    for (auto& e : extras_) if (e.id == m.from) x = &e;
    if (!x) {
        if (1 + static_cast<int>(extras_.size()) >= max_joiners_) {
            if (!full_told_) {
                full_told_ = true;
                say("Steam: " + std::to_string(m.from) + " tried to join, but your lobby is full (" + std::to_string(max_joiners_ + 1) + " players).");
            }
            return true;
        }
        extras_.push_back(Extra{m.from, false, now, Clock::time_point{}});
        x = &extras_.back();
        api_->accept_session(m.from);
        say("Steam: " + std::to_string(m.from) + " joined your lobby.");
    }
    x->last_rx = now;
    const bool was = x->connected;
    x->connected = true;
    if (!was) ++back_[x->id];
    if (is_hello(m.data)) {
        ++hellos_seen_;
        if (!was) { hello_to(x->id); x->last_tx = now; }
        return true;
    }
    if (extra_inbox_.size() < 512) extra_inbox_.emplace_back(m.from, std::move(m.data));
    return true;
}

// The primary went away (gone, or kicked): its slot goes to the first extra still connected, which then carries the game data.
void SteamTransport::drop_primary(Clock::time_point now) {
    if (peer_ != 0) api_->close_session(peer_);
    peer_ = 0;
    connected_ = have_rx_ = false;
    presence_dirty_ = true;
    for (size_t i = 0; i < extras_.size(); ++i) {
        if (!extras_[i].connected) continue;
        peer_ = extras_[i].id;
        connected_ = have_rx_ = true;
        last_rx_ = extras_[i].last_rx;
        last_tx_ = now;
        extras_.erase(extras_.begin() + static_cast<std::ptrdiff_t>(i));
        say("Steam: " + std::to_string(peer_) + " now carries the game with you (the first player in the lobby left).");
        break;
    }
}

void SteamTransport::hub_upkeep(Clock::time_point now) {
    using std::chrono::duration_cast;
    using std::chrono::milliseconds;
    // the extras: hellos, lost, gone
    for (size_t i = 0; i < extras_.size();) {
        Extra& x = extras_[i];
        const auto quiet = duration_cast<milliseconds>(now - x.last_rx).count();
        if (x.connected && quiet > kLostAfterMs) {
            x.connected = false;
            say("Steam: nothing from " + std::to_string(x.id) + " for " + std::to_string(kLostAfterMs / 1000) + " s. Waiting.");
        }
        if (quiet > kJoinerGoneMs) {
            say("Steam: " + std::to_string(x.id) + " left your lobby.");
            left_.push_back(x.id);
            api_->close_session(x.id);
            extras_.erase(extras_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        if (duration_cast<milliseconds>(now - x.last_tx).count() >= (x.connected ? kKeepAliveMs : kHelloEveryMs)) {
            hello_to(x.id);
            x.last_tx = now;
        }
        ++i;
    }
    if (!hub_) return;
    // the primary gone for good (only in a hub: a two-player link keeps waiting for its partner, as before)
    if (peer_ != 0 && have_rx_ && duration_cast<milliseconds>(now - last_rx_).count() > kJoinerGoneMs) {
        say("Steam: " + std::to_string(peer_) + " left your lobby.");
        left_.push_back(peer_);
        drop_primary(now);
    }
    // friends who knock: accept their sessions while a slot is free
    if (joiners_here() >= max_joiners_) return;
    // (13.26) read again every 10 s, not 60: a friend who signs in to Steam after the lobby opened waited up to a minute to get in
    if (!friends_read_ || duration_cast<milliseconds>(now - last_friends_).count() >= 10000) {
        friends_read_ = true;
        last_friends_ = now;
        friends_.clear();
        for (const auto& f : api_->friends()) if (f.online) friends_.push_back(f.id);
    }
    if (duration_cast<milliseconds>(now - last_knock_).count() < kAcceptEveryMs) return;
    last_knock_ = now;
    for (uint64_t f : friends_) if (!is_banned(f)) api_->accept_session(f);
}

void SteamTransport::ban(uint64_t id) {
    if (id == 0 || id == self_) return;
    if (!is_banned(id)) banned_.push_back(id);
    api_->block(id);  // (13.9996)
    for (size_t i = 0; i < extras_.size(); ++i) {
        if (extras_[i].id != id) continue;
        api_->close_session(id);
        extras_.erase(extras_.begin() + static_cast<std::ptrdiff_t>(i));
        break;
    }
    if (id == peer_) {
        if (hub_) drop_primary(now_());
        else {  // a two-player host: alone from now on (no hub, so nobody else is taken in)
            api_->close_session(peer_);
            peer_ = 0;
            connected_ = have_rx_ = false;
            presence_dirty_ = true;
        }
    }
    friends_.erase(std::remove(friends_.begin(), friends_.end(), id), friends_.end());
}

void SteamTransport::retarget(uint64_t id) {
    if (id == 0 || id == self_ || id == peer_) return;
    for (size_t i = 0; i < extras_.size(); ++i)
        if (extras_[i].id == id) { extras_.erase(extras_.begin() + static_cast<std::ptrdiff_t>(i)); break; }
    if (peer_ != 0) api_->close_session(peer_);
    const auto now = now_();
    peer_ = id;
    connected_ = have_rx_ = false;
    last_rx_ = last_accept_ = now;
    session_state_seen_ = -1;
    api_->accept_session(peer_);
    presence_dirty_ = true;
    send_hello(now);
    say("Steam: now talking to " + std::to_string(id) + ".");
}

void SteamTransport::expect(uint64_t id) {
    if (id == 0 || id == self_ || id == peer_ || is_banned(id)) return;
    for (const auto& x : extras_) if (x.id == id) return;
    if (peer_ == 0) { retarget(id); return; }
    const auto now = now_();
    extras_.push_back(Extra{id, false, now, now});
    api_->accept_session(id);
    hello_to(id);
}

bool SteamTransport::send(const void* data, size_t len) {
    if (!api_ || len == 0) return false;
    return raw_send(data, len);
}

int SteamTransport::recv(void* buf, size_t cap, int timeout_ms) {
    if (!api_) return -1;
    const auto start = Clock::now();  // (the wait is real time; only the link's own timers use the clock tests can move)
    for (;;) {
        pump();
        while (!inbox_.empty()) {
            std::vector<uint8_t> d = std::move(inbox_.front());
            inbox_.pop_front();
            if (d.empty() || d.size() > cap) continue;  // nothing in it, or too big for the caller: dropped
            std::memcpy(buf, d.data(), d.size());
            return static_cast<int>(d.size());
        }
        if (timeout_ms <= 0) return 0;
        const auto waited = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
        if (waited >= timeout_ms) return 0;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

bool SteamTransport::take_status(std::string& msg) {
    if (status_.empty()) return false;
    msg = std::move(status_.front());
    status_.pop_front();
    return true;
}

}  // namespace re7mp
