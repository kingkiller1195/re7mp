#pragma once
// (13.95, 24 Dec, the owner: "Go through the next steps for local split screen") LOCAL CO-OP FOR 3 AND 4. The lobby (peers.hpp, engine.cpp) already carries up to four players, but only over Steam, and one TCP
// connection holds two. All local players' links run inside this one launcher, so this stands where Steam stands: the same ISteamApi, messages handed over in memory. Nothing reaches Steam or the network.
// Two local players keep the TCP link of 13.91.
#include <cstdint>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "steam_api.hpp"

namespace re7mp {

// Made-up ids, in order (the lower one hosts): the last accounts there could be, so no real player has one. Never shown and never asked about: see local_link_id().
constexpr uint64_t kLocalLinkBase = kSteamId64Base + 0xFFFFFF00ull;
inline uint64_t local_link_id(int player) { return kLocalLinkBase + static_cast<uint64_t>(player); }
inline bool is_local_link_id(uint64_t id) { return id > kLocalLinkBase && id <= kLocalLinkBase + 0xFF; }

struct LocalLinkHub {  // shared by the players' links (each runs on a thread of its own)
    std::mutex mu;
    std::map<uint64_t, std::deque<SteamMessage>> boxes;  // only of players whose link runs
    static constexpr size_t kMost = 20000;  // a link that takes nothing any more: full, as Steam would say (25)
};

class LocalLink : public ISteamApi {
public:
    LocalLink(std::shared_ptr<LocalLinkHub> hub, int player, std::string name) : hub_(std::move(hub)), id_(local_link_id(player)), name_(std::move(name)) {}
    ~LocalLink() override {
        std::lock_guard<std::mutex> g(hub_->mu);
        hub_->boxes.erase(id_);
    }
    bool init(std::string&) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        hub_->boxes[id_].clear();
        return true;
    }
    void run_callbacks() override {}
    uint64_t self_id() override { return id_; }
    std::string self_name() override { return name_; }
    int relay_status() override { return 100; }
    std::vector<SteamFriendInfo> friends() override {  // every seat, started or not: the host's link reads this only every 10 s
        std::vector<SteamFriendInfo> out;
        for (int p = 1; p <= 4; ++p)
            if (local_link_id(p) != id_) out.push_back({local_link_id(p), "Player " + std::to_string(p), true, true});
        return out;
    }
    bool accept_session(uint64_t) override { return true; }
    int send(uint64_t peer, const void* data, size_t len, bool) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        const auto box = hub_->boxes.find(peer);
        if (box == hub_->boxes.end()) return 1;  // not started yet: lost, as over Steam (the link says hello until it is answered)
        if (box->second.size() >= LocalLinkHub::kMost) return 25;
        SteamMessage m;
        m.from = id_;
        const auto* b = static_cast<const uint8_t*>(data);
        m.data.assign(b, b + len);
        box->second.push_back(std::move(m));
        return 1;
    }
    void receive(std::vector<SteamMessage>& out, int max) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        auto& box = hub_->boxes[id_];
        for (; max > 0 && !box.empty(); --max) {
            out.push_back(std::move(box.front()));
            box.pop_front();
        }
    }
    bool set_rich_presence(const std::string&, const std::string&) override { return true; }  // (nothing to tell anybody)

private:
    std::shared_ptr<LocalLinkHub> hub_;
    uint64_t id_;
    std::string name_;
};

}  // namespace re7mp
