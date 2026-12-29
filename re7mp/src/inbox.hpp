#pragma once
// (13.135) What the other players said and this game has not read yet.
//
// WHY: a message is confirmed to its sender the moment the launcher has it, so nobody ever sends it again. The launcher then kept only the newest 64 for the game. A game that stands still in
// a load reads nothing: with a gun's moving parts alone at up to 36 messages a second (kind 51), two seconds were enough to push a door, an item or a story step out, for good and without a word.
// Now the script says how far it has read ("got" and "gotep" in re7mp_msg_out.json) and only what it has read is thrown away. The file for the game still holds 64 at most: the OLDEST 64
// it has not read, the next ones as soon as it says it has those.
//   * A script that does not say how far it has read (before 13.135), or has not said it yet: the newest 64, as always.
//   * More than 64 waiting: kinds that are worthless when late ("late" in the script's routes) go first, once they are kLateMs old.
//   * kMost waiting: the oldest goes, and is counted (lost). The script writes that number into its report.
//   * top = the newest number there is, in the file or not: a script that has just been loaded starts after it, as it always skipped what was there before it.
#include <cstddef>
#include <cstdint>
#include <deque>
#include <set>
#include <string>
#include <vector>

namespace re7mp {

struct InMessage {  // engine -> Lua
    uint64_t n = 0;  // delivery number in this engine run; Lua processes each n once
    uint32_t id = 0;
    uint16_t kind = 0;
    std::string payload;
    int64_t at_ms = 0;  // (13.135) when it came, for "late"; not written to the file
};

class Inbox {
public:
    static constexpr size_t kWindow = 64;
    static constexpr size_t kMost = 2048;
    static constexpr int64_t kLateMs = 4000;

    void push(InMessage m, int64_t now_ms, const std::set<uint16_t>& late) {
        m.n = ++top_;
        m.at_ms = now_ms;
        q_.push_back(std::move(m));
        if (q_.size() <= kWindow) return;
        if (!known_) {
            q_.pop_front();
            return;
        }
        if (!late.empty()) {
            for (auto it = q_.begin(); it != q_.end();) {
                if (now_ms - it->at_ms < kLateMs) break;  // (in the order they came)
                if (late.count(it->kind)) {
                    it = q_.erase(it);
                    ++skipped_;
                } else {
                    ++it;
                }
            }
        }
        if (q_.size() > kMost) {
            q_.pop_front();
            ++lost_;
        }
    }

    // The script has read everything up to n. True: there is more than the file held, so it has to be written again.
    bool got(uint64_t n) {
        known_ = true;
        const bool more = q_.size() > kWindow;
        bool any = false;
        while (!q_.empty() && q_.front().n <= n) {
            q_.pop_front();
            any = true;
        }
        return more && any;
    }

    std::vector<InMessage> window() const {
        return std::vector<InMessage>(q_.begin(), q_.begin() + static_cast<std::ptrdiff_t>(q_.size() < kWindow ? q_.size() : kWindow));
    }
    uint64_t top() const { return top_; }
    uint64_t lost() const { return lost_; }        // never read by the game
    uint64_t skipped() const { return skipped_; }  // left out because they were worthless by then
    size_t waiting() const { return q_.size(); }

private:
    std::deque<InMessage> q_;
    uint64_t top_ = 0, lost_ = 0, skipped_ = 0;
    bool known_ = false;
};

}  // namespace re7mp
