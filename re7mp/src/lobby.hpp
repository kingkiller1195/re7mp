#pragma once
// (12.116) THE LOBBY: who is in the session and who hosts, chosen by the players instead of by the Steam IDs.
//
// Before this, the host was always the lower Steam ID (steam_i_host), so which PC ran the enemies looked random to the players and could not be
// changed. Now every re7mp.exe keeps the same small record: an EPOCH (a number that only goes up) and the HOST's id. The default (epoch 0) is the old
// rule, so a session with an older re7mp.exe behaves as before. The host can give the role to another member: it raises the epoch and names the new
// host. Every exe sends its record now and then (kMsgLobby, exe to exe, never handed to the script); a record with a higher epoch wins, and two
// different records with the same epoch settle on the lower host id, so all copies end up the same without a vote.
//
// Ids are 64-bit: the Steam ID over Steam; over TCP 1 = the PC that listens, 2 = the one that connects. Members are a list so more than two players
// fit the same message later (the transport is still one peer).
#include <algorithm>
#include <utility>
#include <cstdint>
#include <string>
#include <vector>

namespace re7mp {

constexpr uint16_t kMsgLobby = 65002;

struct LobbyMember {
    uint64_t id = 0;
    std::string name;
    bool seen = false;  // its exe has sent a lobby record (an older exe never does)
};

// "lobby|1|<epoch>|<host id>|<sender id>|<sender name>" (the name last: it may hold '|')
inline std::string lobby_text(uint32_t epoch, uint64_t host, uint64_t sender, const std::string& name) {
    return "lobby|1|" + std::to_string(epoch) + "|" + std::to_string(host) + "|" + std::to_string(sender) + "|" + name;
}

inline bool lobby_parse_u64(const std::string& s, uint64_t& out) {
    if (s.empty() || s.size() > 20) return false;
    uint64_t v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        const uint64_t d = static_cast<uint64_t>(c - '0');
        if (v > (UINT64_MAX - d) / 10) return false;
        v = v * 10 + d;
    }
    out = v;
    return true;
}

inline bool parse_lobby_text(const std::string& s, uint32_t& epoch, uint64_t& host, uint64_t& sender, std::string& name) {
    static const char kHead[] = "lobby|1|";
    const size_t hn = sizeof(kHead) - 1;
    if (s.size() <= hn || s.size() > 200 || s.compare(0, hn, kHead) != 0) return false;
    std::vector<std::string> f;
    size_t at = hn;
    for (int i = 0; i < 3; ++i) {
        const size_t bar = s.find('|', at);
        if (bar == std::string::npos) return false;
        f.push_back(s.substr(at, bar - at));
        at = bar + 1;
    }
    uint64_t e = 0;
    if (!lobby_parse_u64(f[0], e) || e > 0xFFFFFFFFull) return false;
    if (!lobby_parse_u64(f[1], host) || !lobby_parse_u64(f[2], sender) || host == 0 || sender == 0) return false;
    epoch = static_cast<uint32_t>(e);
    name = s.substr(at);
    return true;
}

class Lobby {
public:
    // self / peer: this PC's id and the other player's; the default host is the lower id (the old rule)
    void reset(uint64_t self, uint64_t peer) {
        self_ = self;
        members_.clear();
        members_.push_back({self, "", true});
        if (peer != 0 && peer != self) members_.push_back({peer, "", false});
        epoch_ = 0;
        host_ = default_host();
        next_host_ = 0;
    }
    // a record remembered from the last session with the same partner; only used once their exe answers (see heard)
    void remember(uint32_t epoch, uint64_t host) { saved_epoch_ = epoch; saved_host_ = host; }

    uint64_t self() const { return self_; }
    uint64_t host() const { return host_; }
    uint32_t epoch() const { return epoch_; }
    bool i_host() const { return host_ == self_; }
    const std::vector<LobbyMember>& members() const { return members_; }
    void set_my_name(const std::string& n) { if (!members_.empty()) members_[0].name = n; }
    void set_name(uint64_t id, const std::string& n) { if (auto* m = find(id)) m->name = n; }
    bool peer_seen() const {
        for (size_t i = 1; i < members_.size(); ++i) if (members_[i].seen) return true;
        return false;
    }
    std::string name_of(uint64_t id) const {
        for (const auto& m : members_) if (m.id == id) return m.name.empty() ? (id == self_ ? std::string("You") : std::string("The other player")) : m.name;
        return "someone not here";
    }

    // A record from another exe. Returns true when the host changed here.
    bool heard(uint32_t epoch, uint64_t host, uint64_t sender, const std::string& name, bool& answer_now) {
        answer_now = false;
        LobbyMember* m = find(sender);
        if (!m) {
            members_.push_back({sender, name, true});
            m = &members_.back();
        }
        const bool first = !m->seen;
        m->seen = true;
        if (!name.empty()) m->name = name;
        const uint64_t before = host_;
        if (first && saved_epoch_ > epoch_ && is_member(saved_host_)) {  // their exe knows the lobby: the remembered choice may come back
            epoch_ = saved_epoch_;
            host_ = saved_host_;
        }
        if (!is_member(host)) {
            answer_now = true;  // they name a host that is not here: tell them ours
        } else if (epoch > epoch_ || (epoch == epoch_ && host != host_ && host < host_)) {
            epoch_ = epoch;
            host_ = host;
        } else if (epoch < epoch_ || host != host_) {
            answer_now = true;  // they are behind: our record goes back at once
        }
        if (first) answer_now = true;
        return host_ != before;
    }

    // The host hands the role on. Returns false (and why) when it may not.
    bool transfer(uint64_t to, std::string& why) {
        if (!i_host()) { why = "only the host can hand the host role on"; return false; }
        const LobbyMember* m = find_c(to);
        if (!m || to == self_) { why = "that player is not in the lobby"; return false; }
        if (!m->seen) { why = "their re7mp.exe is too old to take the host role (both of you need this version)"; return false; }
        ++epoch_;
        host_ = to;
        return true;
    }

    // A member that left (the link dropped for good, or kicked): if they hosted, the NEXT host they named takes over (13.24: picked at random by the host and
    // sent to everyone in the roster, so all joiners end up the same), else the lowest id still here; one epoch on. (Was never called before 13.24.)
    bool left(uint64_t id) {
        if (id == self_) return false;
        members_.erase(std::remove_if(members_.begin() + 1, members_.end(), [&](const LobbyMember& m) { return m.id == id; }), members_.end());
        if (next_host_ == id) next_host_ = 0;
        if (host_ != id) return false;
        ++epoch_;
        host_ = (next_host_ != 0 && is_member(next_host_)) ? next_host_ : default_host();
        next_host_ = 0;
        return true;
    }

    // (13.24) THE LOBBY FOR UP TO 4 (peers.hpp). The one who opens the lobby hosts it: epoch 1 (above the old rule's 0), so a joiner with a lower Steam ID
    // follows it instead of taking the role by the old rule.
    void start_as_hub() {
        epoch_ = 1;
        host_ = self_;
        next_host_ = 0;
    }
    uint64_t next_host() const { return next_host_; }
    void set_next_host(uint64_t id) { next_host_ = (id == 0 || is_member(id)) ? id : 0; }
    // The host's roster (joiners only): its members, its host and its next host replace ours when it is not behind. Returns true when the host changed here.
    bool adopt(uint32_t epoch, uint64_t host, uint64_t next, const std::vector<std::pair<uint64_t, std::string>>& members) {
        if (epoch < epoch_) return false;
        bool self_in = false;
        for (const auto& p : members) if (p.first == self_) self_in = true;
        if (!self_in) return false;  // a roster that does not have us is not for us
        std::vector<LobbyMember> keep;
        keep.push_back(members_[0]);
        for (const auto& p : members) {
            if (p.first == self_) continue;
            const LobbyMember* old = find_c(p.first);
            keep.push_back({p.first, p.second.empty() && old ? old->name : p.second, old ? old->seen : true});
        }
        members_ = std::move(keep);
        const uint64_t before = host_;
        epoch_ = epoch;
        host_ = is_member(host) ? host : before;
        next_host_ = is_member(next) ? next : 0;
        return host_ != before;
    }
    size_t size() const { return members_.size(); }
    bool has(uint64_t id) const { return find_c(id) != nullptr; }  // (13.24)

private:
    uint64_t default_host() const {
        uint64_t h = self_;
        for (const auto& m : members_) h = std::min(h, m.id);
        return h;
    }
    bool is_member(uint64_t id) const { return find_c(id) != nullptr; }
    LobbyMember* find(uint64_t id) {
        for (auto& m : members_) if (m.id == id) return &m;
        return nullptr;
    }
    const LobbyMember* find_c(uint64_t id) const {
        for (const auto& m : members_) if (m.id == id) return &m;
        return nullptr;
    }
    uint64_t self_ = 0;
    uint64_t host_ = 0;
    uint32_t epoch_ = 0;
    uint32_t saved_epoch_ = 0;
    uint64_t saved_host_ = 0;
    uint64_t next_host_ = 0;  // (13.24)
    std::vector<LobbyMember> members_;
};

}  // namespace re7mp
