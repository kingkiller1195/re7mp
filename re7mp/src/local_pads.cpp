#include "local_pads.hpp"

#include <algorithm>
#include <cstdio>
#include <iterator>

#include "local_coop.hpp"

namespace re7mp {
namespace {
constexpr int64_t kQuietMs = 400;  // the game's count and the launcher's arrive a moment apart
constexpr int kBlindTries = 3;     // RE7 saw this many presses and the launcher none (it cannot read that controller): go by the order

template <class K>
void sync(std::map<K, uint32_t>& base, const std::map<K, uint32_t>& now) {
    for (auto it = base.begin(); it != base.end();) it = now.count(it->first) ? std::next(it) : base.erase(it);
    for (const auto& [k, n] : now) {
        const auto it = base.find(k);
        if (it == base.end() || it->second > n) base[k] = n;  // new, or counted from 0 again
    }
}
template <class K>
std::map<K, uint32_t> grown(const std::map<K, uint32_t>& base, const std::map<K, uint32_t>& now) {
    std::map<K, uint32_t> out;
    for (const auto& [k, n] : now) if (n > base.at(k)) out[k] = n - base.at(k);
    return out;
}
}  // namespace

std::string pad_model_name(uint16_t vid, uint16_t pid, const std::string& product) {
    if (vid == 0x054C) {
        if (pid == 0x05C4 || pid == 0x09CC || pid == 0x0BA0) return "PS4 controller";
        if (pid == 0x0CE6) return "PS5 controller";
        if (pid == 0x0DF2) return "PS5 Edge controller";
        if (pid == 0x0268) return "PS3 controller";
    }
    if (vid == 0x045E) {
        switch (pid) {
            case 0x028E: case 0x028F: case 0x0291: case 0x02A1: case 0x0719: return "Xbox 360 controller";
            case 0x02D1: case 0x02DD: case 0x02E0: case 0x02EA: case 0x02FD: case 0x0B20: return "Xbox One controller";
            case 0x02E3: case 0x0B00: case 0x0B05: case 0x0B22: return "Xbox Elite controller";
            case 0x0B12: case 0x0B13: return "Xbox Series X|S controller";
            default: return "Xbox controller";
        }
    }
    if (vid == 0x057E) {
        if (pid == 0x2009) return "Switch Pro controller";
        if (pid == 0x2069) return "Switch 2 Pro controller";
    }
    if (vid == 0x28DE) return "Steam controller";
    std::string t;
    for (const char c : product) if (c >= 32 && c < 127 && c != '"' && c != '\\') t += c;
    while (!t.empty() && t.back() == ' ') t.pop_back();
    return t.empty() ? "Controller" : t.substr(0, 40);
}

void name_pads(std::vector<PadSeen>& pads) {
    std::sort(pads.begin(), pads.end(), [](const PadSeen& a, const PadSeen& b) { return a.path < b.path; });
    std::map<std::string, int> ids, names, at;
    for (auto& p : pads) {
        char t[32];
        std::snprintf(t, sizeof t, "%04X:%04X", p.vid, p.pid);
        p.id = std::string(t) + "#" + std::to_string(++ids[t]);
        p.name = pad_model_name(p.vid, p.pid, p.product);
        ++names[p.name];
    }
    for (auto& p : pads) {
        const std::string plain = p.name;
        if (names[plain] > 1) p.name += " " + std::to_string(++at[plain]);
    }
}

std::string pad_name_of_id(const std::string& id) {
    unsigned v = 0, d = 0;
    if (std::sscanf(id.c_str(), "%4x:%4x", &v, &d) != 2) return "Controller";
    return pad_model_name(static_cast<uint16_t>(v), static_cast<uint16_t>(d), "");
}

std::optional<bool> sony_long_report_pressed(uint16_t vid, const uint8_t* r, size_t n) {
    if (vid != 0x054C || n < 12) return std::nullopt;
    const size_t at = r[0] == 0x11 ? 7 : r[0] == 0x31 ? 9 : 0;  // PS4, PS5: the four face buttons (high half), shoulders and sticks, PS and touch pad
    if (at == 0) return std::nullopt;
    return (r[at] & 0xF0) != 0 || r[at + 1] != 0 || (r[at + 2] & 0x03) != 0;
}

std::string local_pads_problem(const std::vector<std::string>& ids) {
    for (size_t a = 0; a < ids.size(); ++a) {
        if (ids[a].empty()) return "Player " + std::to_string(a + 1) + " has nothing to play with. Connect a controller and pick it in the list, or pick \"Keyboard and mouse\" to share it.";
        for (size_t b = a + 1; b < ids.size(); ++b)
            if (ids[a] == ids[b] && ids[a] != kKeyboardId)
                return "Player " + std::to_string(a + 1) + " and player " + std::to_string(b + 1) + " both have the " +
                       pad_name_of_id(ids[a]) + ". Give each player their own.";
    }
    return {};
}

bool keyboard_shared(const std::vector<std::string>& ids) { return std::count(ids.begin(), ids.end(), kKeyboardId) > 1; }

int keyboard_game_to_front(const std::vector<std::string>& ids, int front, int last_keyboard) {
    const auto has = [&](int p) { return p >= 1 && p <= static_cast<int>(ids.size()) && ids[static_cast<size_t>(p - 1)] == kKeyboardId; };
    if (front == 0 || has(front)) return 0;
    if (has(last_keyboard)) return last_keyboard;  // back to the one they were in
    for (int p = 1; p <= static_cast<int>(ids.size()); ++p) if (has(p)) return p;
    return 0;
}

int PadMatcher::device(const std::string& id) const {
    const auto it = pairs_.find(id);
    return it == pairs_.end() ? -1 : it->second;
}

void PadMatcher::pair(const std::string& id, int device) {
    for (auto it = pairs_.begin(); it != pairs_.end();) it = it->second == device ? pairs_.erase(it) : std::next(it);
    pairs_[id] = device;
}

void PadMatcher::tick(int64_t ms, const std::map<std::string, uint32_t>& real, const std::map<int, uint32_t>& game) {
    if (real != real_ || game != game_) {
        real_ = real;
        game_ = game;
        changed_at_ = ms;
        pending_ = true;
        sync(real_base_, real_);
        sync(game_base_, game_);
        for (auto it = pairs_.begin(); it != pairs_.end();) it = real_.count(it->first) && game_.count(it->second) ? std::next(it) : pairs_.erase(it);
    }
    if (pending_ && ms - changed_at_ >= kQuietMs) {
        pending_ = false;
        const auto r = grown(real_base_, real_);
        const auto g = grown(game_base_, game_);
        real_base_ = real_;
        game_base_ = game_;
        if (r.size() == 1 && g.size() == 1) {
            pair(r.begin()->first, g.begin()->first);
        } else if (r.size() > 1 && r.size() == g.size()) {  // pressed at the same time: told apart when each was pressed a different number of times
            std::map<uint32_t, std::string> by;
            for (const auto& [id, n] : r) by[n] = id;
            std::map<uint32_t, int> to;
            for (const auto& [d, n] : g) to[n] = d;
            bool same = by.size() == r.size() && to.size() == g.size();
            for (const auto& [n, id] : by) same = same && to.count(n) != 0;
            if (same) for (const auto& [n, id] : by) pair(id, to[n]);
        }
        blind_ = r.empty() && !g.empty() ? blind_ + 1 : r.empty() ? blind_ : 0;
    }
    std::vector<std::string> ids;  // what is left over
    std::vector<int> devs;
    for (const auto& [id, n] : real_) if (!pairs_.count(id)) ids.push_back(id);
    for (const auto& [d, n] : game_)
        if (std::none_of(pairs_.begin(), pairs_.end(), [&, dev = d](const auto& p) { return p.second == dev; })) devs.push_back(d);
    if (real_.size() == game_.size() && ids.size() == 1 && devs.size() == 1) pair(ids[0], devs[0]);
    else if (blind_ >= kBlindTries) for (size_t i = 0; i < (std::min)(ids.size(), devs.size()); ++i) pair(ids[i], devs[i]);
}

std::optional<std::map<int, uint32_t>> local_game_pads(const std::filesystem::path& data_dir, int player, int64_t since) {
    const std::string word = local_word(data_dir / "re7mp_local_pads.json", "pads", player, since);
    if (word.empty()) return std::nullopt;
    std::map<int, uint32_t> out;
    for (size_t at = 0; at < word.size();) {
        const size_t end = (std::min)(word.find(';', at), word.size());
        int d = 0;
        unsigned n = 0;
        if (std::sscanf(word.substr(at, end - at).c_str(), "%d:%u", &d, &n) == 2) out[d] = n;
        at = end + 1;
    }
    return out;
}

}  // namespace re7mp
