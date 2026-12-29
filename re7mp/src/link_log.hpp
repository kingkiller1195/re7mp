#pragma once
// (13.138, 29 Dec) THE CONNECTION LOG. Report 20261228-024108: the other launcher fell silent, and nothing could say whether the connection or a PC was at fault. The watchdog (watchdog.hpp) only knows
// about this launcher; this knows about the link. It changes nothing, it only counts and writes re7mp_link.txt (in the bug report): numbers and fixed words, no names, accounts or addresses.
//
// How a silence is judged: every position carries a running number. 2 s after the silence it is looked at how far that number has moved. As far as if they had sent all the time: they did, so the link was
// at fault (Steam and TCP hold packets back and bring them late, or drop them; both count here). Not at all: their launcher sent nothing. This launcher standing still itself comes first.
// Then each side tells the other what it saw (kMsgLink), so one report has both views. Only the link to the first other player is looked at, not players 3 and 4.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace re7mp {

constexpr uint16_t kMsgLink = 65011;  // launcher to launcher: "1|<ms nothing came from you>|<ms I stood still myself>"

class LinkLog {  // no clock, no file, no thread: it can be tested. Times in ms, any start.
public:
    static constexpr long long kGapMs = 5000;    // names go out every 2 s even with no game open, so 5 s of nothing is not normal
    static constexpr long long kStallMs = 1000;  // our own loop
    static constexpr long long kLookMs = 2000;   // after a silence, before it is judged
    static constexpr long long kSumMs = 60000;

    struct Line { std::string text; bool tell = false; };  // tell: also for the launcher's own log

    void pass(long long now) {  // once in every round of the engine's loop
        if (last_pass_ && now - last_pass_ >= kStallMs) {
            stalls_.push_back({now, now - last_pass_});
            if (stalls_.size() > 20) stalls_.erase(stalls_.begin());
            stall_min_ = (std::max)(stall_min_, now - last_pass_);
        }
        last_pass_ = now;
        if (!heard_) return;
        if (!open_ && !judge_at_ && now - heard_ >= kGapMs) {
            open_ = true;
            lines_.push_back({"nothing from the other player since " + secs(now - heard_), false});
        }
        if (judge_at_ && now >= judge_at_) judge();
        if (!judge_at_ && !open_ && now - win_at_ >= 5000) {  // how many positions a second they send
            rate_ = have_pos_ && win_seq_have_ && now > win_at_ ? static_cast<double>(seq_ - win_seq_) * 1000.0 / static_cast<double>(now - win_at_) : 0;
            begin_window(now);
        }
        if (now - sum_at_ >= kSumMs) sum(now);
    }
    void sent(bool ok) { ++sent_; failed_ += !ok; }
    void heard(long long now) {  // any packet of theirs
        if (heard_) {
            const long long gap = now - heard_;
            silence_ = (std::max)(silence_, gap);
            if (gap >= kGapMs) {
                if (judge_at_) judge();  // (two silences right after each other)
                gap_from_ = heard_, gap_ = gap, judge_at_ = now + kLookMs;
                gap_seq_ = seq_, gap_session_ = session_, gap_rate_ = have_pos_ && heard_ - pos_at_ < 1500 ? rate_ : 0;
            }
        } else {
            sum_at_ = now;
            begin_window(now);
            lines_.push_back({"first packet from the other player", false});
        }
        open_ = false;
        heard_ = now;
        ++packets_;
    }
    void position(long long now, uint32_t session, uint32_t seq) {  // one of theirs, newer than the last
        if (!have_pos_ || session != session_) { win_seq_have_ = false; rate_ = 0; }
        have_pos_ = true, session_ = session, seq_ = seq, pos_at_ = now;
        if (!win_seq_have_) { win_seq_have_ = true; win_seq_ = seq; win_at_ = now; }
        ++positions_;
    }
    void told(const std::string& p) {  // kMsgLink
        long long gap = 0, stood = 0;
        if (std::sscanf(p.c_str(), "1|%lld|%lld", &gap, &stood) != 2 || gap < 0 || stood < 0 || gap > 86400000 || stood > 86400000) return;
        lines_.push_back({"the other launcher says: nothing came from you for " + secs(gap) +
                          (stood >= gap / 2 && stood >= kStallMs ? ", because it stood still itself for " + secs(stood) + " (their PC or their launcher, not the connection)." : "; it did not stand still itself."), true});
    }
    void stop(long long now) {
        if (!heard_) return;
        if (judge_at_) judge();
        sum(now);
        lines_.push_back({open_ ? "stopped; still nothing from the other player, for " + secs(now - heard_) : std::string("stopped; the link was up"), false});
    }
    std::vector<Line> drain() { std::vector<Line> o; o.swap(lines_); return o; }
    std::string take_word() { std::string o; o.swap(word_); return o; }  // for kMsgLink, "" = nothing to tell

private:
    static std::string secs(long long ms) { return std::to_string(ms / 1000) + "." + std::to_string(ms % 1000 / 100) + " s"; }
    void begin_window(long long now) { win_at_ = now; win_seq_ = seq_; win_seq_have_ = have_pos_; }
    void judge() {
        long long stood = 0;
        for (const auto& s : stalls_) if (s.first > gap_from_ && s.first <= gap_from_ + gap_ + kLookMs) stood = (std::max)(stood, s.second);
        std::string why;
        if (stood >= gap_ / 2) why = "This launcher stood still itself for " + secs(stood) + ": this PC, not the connection.";
        else if (have_pos_ && session_ != gap_session_) why = "Their launcher was started again.";
        else if (gap_rate_ < 5) why = "Their game was not sending just before, so it cannot be told why.";
        else {
            const double moved = static_cast<double>(seq_ - gap_seq_), in_gap = gap_rate_ * static_cast<double>(gap_) / 1000.0, after = gap_rate_ * static_cast<double>(kLookMs) / 1000.0;
            const double share = (moved - after) / in_gap;
            char n[96];
            std::snprintf(n, sizeof(n), " (their positions moved on by %.0f; %.0f if they had sent all the time)", moved, in_gap + after);
            why = share >= 0.6 ? "They kept sending: it was the connection." : share <= 0.2 ? "They sent nothing in that time: their launcher or their PC stood still." : "They sent for a part of that time: not clear.";
            why += n;
        }
        lines_.push_back({"nothing came from the other player for " + secs(gap_) + ". " + why, true});
        word_ = "1|" + std::to_string(gap_) + "|" + std::to_string(stood);
        judge_at_ = 0;
        begin_window(last_pass_);
    }
    void sum(long long now) {
        if (packets_ || sent_) {
            char t[240];
            std::snprintf(t, sizeof(t), "last %lld s: %u packets heard (%u positions), longest silence %s; %u positions sent, %u could not be sent; longest standstill here %s", (now - sum_at_) / 1000, packets_, positions_,
                          secs((std::max)(silence_, now - heard_)).c_str(), sent_, failed_, secs(stall_min_).c_str());
            lines_.push_back({t, false});
        }
        packets_ = positions_ = sent_ = failed_ = 0;
        silence_ = stall_min_ = 0;
        sum_at_ = now;
    }
    std::vector<Line> lines_;
    std::string word_;
    std::vector<std::pair<long long, long long>> stalls_;  // when it ended, how long
    long long last_pass_ = 0, heard_ = 0, pos_at_ = 0, win_at_ = 0, sum_at_ = 0, silence_ = 0, stall_min_ = 0;
    long long gap_from_ = 0, gap_ = 0, judge_at_ = 0;
    bool open_ = false, have_pos_ = false, win_seq_have_ = false;
    uint32_t session_ = 0, seq_ = 0, win_seq_ = 0, gap_session_ = 0, gap_seq_ = 0;
    uint32_t packets_ = 0, positions_ = 0, sent_ = 0, failed_ = 0;
    double rate_ = 0, gap_rate_ = 0;
};

}  // namespace re7mp
