#pragma once
// (13.9998, 26 Dec, docs/FILMING_AND_PLAYBACK.md) THE BLACK BOX: the last 10 minutes of what this launcher sent and received, for bug reports. A sync bug is a difference between two
// games, and until now each report only held how things stood at its end. The launcher keeps it, not the game: everything passes through here anyway, it costs the game nothing, and the launcher
// is still there after RE7 crashed. Only text in memory: no file and no network in here.
//
// One JSON value a line (format version 1, docs/superpowers/plans/2026-12-26-recorder-and-viewer.md): a header, then [milliseconds since the start, what, ...]. A reader skips what it does not know.
//   "pose" player,x,y,z,qx,qy,qz,qw,flags | "en" "in"/"out",snapshot | "msg" "in"/"out",kind,payload | "team" player,health,max,down,dead | "see" {what this game shows}
//   "mark" player | "link" 0/1 | "slot" my number | "skip" "msg",kind,how many were left out by the limit
//
// PRIVATE: players are numbers, never names. Chat (kind 1, and kind 64 "c|name|words" of a lobby of 3 or 4) keeps only its length; what launchers say to each other (65000 and up: accounts,
// the lobby) is never kept. Names in other messages are taken out by ReportCleaner before the text goes to a file.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <string>
#include <utility>

#include "json_mini.hpp"
#include "packet.hpp"

namespace re7mp {

enum class RecDir : uint8_t { In, Out };

class Recorder {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr long long kKeepMs = 10 * 60 * 1000;
    static constexpr size_t kMaxBytes = 4000000;  // a bug report sends about 130 KB a second to the other player
    static constexpr int kMaxPerKind = 20;        // messages of one kind in one second

    void start(const std::string& build, int slot, int players, Clock::time_point now) {
        std::lock_guard<std::mutex> g(mu_);
        t0_ = now;
        build_ = build;
        slot_ = slot;
        players_ = players;
        lines_.clear();
        bytes_ = 0;
        last_ms_ = 0;
        pose_due_.clear();
        en_due_[0] = en_due_[1] = Clock::time_point{};
        kinds_.clear();
        remake_header();
    }

    // How many are in the lobby: known only after the start, so the header keeps the most there were.
    void players(int n) {
        std::lock_guard<std::mutex> g(mu_);
        if (n <= players_) return;
        players_ = n;
        remake_header();
    }

    void pose(int slot, const PositionPacket& p, Clock::time_point now) {
        std::lock_guard<std::mutex> g(mu_);
        if (!due(pose_due_[slot], now, std::chrono::milliseconds(100))) return;
        std::string s = "\"pose\"," + std::to_string(slot);
        for (const float v : {p.x, p.y, p.z}) s += "," + num(v, 2);
        for (const float v : {p.qx, p.qy, p.qz, p.qw}) s += "," + num(v, 3);
        add(now, s + "," + std::to_string(p.flags));
    }

    void enemies(RecDir d, const std::string& payload, Clock::time_point now) {
        std::lock_guard<std::mutex> g(mu_);
        if (due(en_due_[d == RecDir::In ? 0 : 1], now, std::chrono::milliseconds(200))) add(now, "\"en\"," + dir(d) + ",\"" + text(payload) + "\"");
    }

    void message(RecDir d, uint16_t kind, const std::string& payload, bool once, Clock::time_point now) {
        if (once || kind >= 65000) return;
        std::lock_guard<std::mutex> g(mu_);
        Kind& k = kinds_[kind];
        if (now - k.since >= std::chrono::seconds(1)) {
            if (k.left_out) add(now, skipped(kind, k.left_out));
            k = Kind{now, 0, 0};
        }
        if (k.kept >= kMaxPerKind) { ++k.left_out; return; }
        ++k.kept;
        const bool chat = kind == 1 || kind == 64;
        add(now, "\"msg\"," + dir(d) + "," + std::to_string(kind) + ",\"" + (chat ? "(chat " + std::to_string(payload.size()) + ")" : text(payload)) + "\"");
    }

    void team(int slot, float hp, float max, bool down, bool dead, Clock::time_point now) {
        std::lock_guard<std::mutex> g(mu_);
        add(now, "\"team\"," + std::to_string(slot) + "," + num(hp, 1) + "," + num(max, 1) + (down ? ",1" : ",0") + (dead ? ",1" : ",0"));
    }

    // What this game shows, as the script wrote it: only a whole JSON object on one line gets in.
    void see(const std::string& json_object, Clock::time_point now) {
        mini::Value v;
        if (json_object.size() > 4000 || !valid_text(json_object, 4000) || !mini::parse(json_object, v) || v.type != mini::Value::Type::Obj) return;
        std::lock_guard<std::mutex> g(mu_);
        add(now, "\"see\"," + json_object);
    }

    void link(bool up, Clock::time_point now) { std::lock_guard<std::mutex> g(mu_); add(now, up ? "\"link\",1" : "\"link\",0"); }
    void slot(int s, Clock::time_point now) { std::lock_guard<std::mutex> g(mu_); add(now, "\"slot\"," + std::to_string(s)); }
    void mark(int slot, Clock::time_point now) { std::lock_guard<std::mutex> g(mu_); add(now, "\"mark\"," + std::to_string(slot)); }

    std::string box_text() const {  // the header and the last 10 minutes; "" before the first start
        std::lock_guard<std::mutex> g(mu_);
        const std::string end = tail();
        std::string out;
        out.reserve(header_.size() + bytes_ + end.size());
        out += header_;
        for (const auto& l : lines_) out += l.second;
        return out += end;
    }
    size_t box_bytes() const {
        std::lock_guard<std::mutex> g(mu_);
        return header_.size() + bytes_ + tail().size();
    }

private:
    struct Kind { Clock::time_point since{}; int kept = 0, left_out = 0; };

    static std::string dir(RecDir d) { return d == RecDir::In ? "\"in\"" : "\"out\""; }
    static std::string skipped(uint16_t kind, int n) { return "\"skip\",\"msg\"," + std::to_string(kind) + "," + std::to_string(n); }
    static std::string num(float v, int places) {  // JSON knows no nan or inf
        if (!std::isfinite(v)) return "0";
        char b[64];
        std::snprintf(b, sizeof(b), "%.*f", places, static_cast<double>(v));
        std::string s = b;
        while (s.back() == '0') s.pop_back();
        if (s.back() == '.') s.pop_back();
        return s == "-0" || s == "-" || s.empty() ? "0" : s;
    }
    static std::string text(const std::string& t) {  // inside quotes; a text that is not clean UTF-8 loses its odd bytes, never the line
        const bool ok = valid_utf8(t);
        std::string o;
        o.reserve(t.size() + 8);
        for (const char ch : t) {
            const auto c = static_cast<unsigned char>(ch);
            if (c < 0x20 || c == 0x7F || (!ok && c >= 0x80)) { o += '?'; continue; }
            if (ch == '"' || ch == '\\') o += '\\';
            o += ch;
        }
        return o;
    }
    static bool due(Clock::time_point& next, Clock::time_point now, Clock::duration every) {
        if (now < next) return false;
        next = std::max(next + every, now);  // an even rate, also when the frames do not fit into it
        if (next == now) next = now + every;
        return true;
    }
    void remake_header() {
        header_ = "{\"re7mp_rec\":1,\"build\":\"" + text(build_) + "\",\"mode\":\"box\",\"slot\":" + std::to_string(slot_) + ",\"players\":" + std::to_string(players_) +
                  ",\"rates\":{\"pose\":10,\"enemy\":5}}\n";
    }
    static std::string line(long long ms, const std::string& rest) { return "[" + std::to_string(ms) + "," + rest + "]\n"; }
    void add(Clock::time_point now, const std::string& rest) {
        last_ms_ = std::max(last_ms_, static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(now - t0_).count()));
        lines_.emplace_back(last_ms_, line(last_ms_, rest));
        bytes_ += lines_.back().second.size();
        while (!lines_.empty() && lines_.front().first < last_ms_ - kKeepMs) drop();
        while (!lines_.empty() && bytes_ > kMaxBytes - 4096) {  // (room for the header and what tail() adds) the oldest second, whole
            const long long sec = lines_.front().first / 1000;
            while (!lines_.empty() && lines_.front().first / 1000 == sec) drop();
        }
    }
    void drop() {
        bytes_ -= lines_.front().second.size();
        lines_.pop_front();
    }
    std::string tail() const {  // messages left out in a second that nothing has closed yet
        std::string s;
        for (const auto& k : kinds_) if (k.second.left_out) s += line(last_ms_, skipped(k.first, k.second.left_out));
        return s;
    }

    mutable std::mutex mu_;  // written by the engine's thread, read by the window's
    Clock::time_point t0_{};
    std::string build_, header_;
    int slot_ = 0, players_ = 0;
    std::deque<std::pair<long long, std::string>> lines_;
    size_t bytes_ = 0;
    long long last_ms_ = 0;
    std::map<int, Clock::time_point> pose_due_;
    Clock::time_point en_due_[2]{};
    std::map<uint16_t, Kind> kinds_;
};

constexpr uint16_t kMsgMark = 91;  // the script's "that was a bug" key (CFG.see): recorded as a mark, with the number of the player who pressed it

// A copy on disk, for a report that is made after the launcher itself was closed: last.jsonl, and the session before it as last.prev.jsonl. `text` is cleaned already.
// same_session: this session has written its copy before, so only that one is replaced. False if it could not be written.
inline bool keep_recording(const std::filesystem::path& dir, const std::string& text, bool same_session) {
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    {
        std::ofstream f(dir / "last.tmp", std::ios::binary | std::ios::trunc);
        if (!f || !f.write(text.data(), static_cast<std::streamsize>(text.size())) || !f.flush()) return false;
    }
    if (!same_session && std::filesystem::exists(dir / "last.jsonl", ec)) std::filesystem::rename(dir / "last.jsonl", dir / "last.prev.jsonl", ec);
    std::filesystem::rename(dir / "last.tmp", dir / "last.jsonl", ec);
    return !ec;
}
// That copy, "" when there is none or it is over an hour old (another evening's session says nothing about this bug).
inline std::string kept_recording(const std::filesystem::path& dir, bool prev) {
    std::error_code ec;
    const std::filesystem::path p = dir / (prev ? "last.prev.jsonl" : "last.jsonl");
    const auto when = std::filesystem::last_write_time(p, ec);
    if (ec || std::filesystem::file_time_type::clock::now() - when > std::chrono::hours(1)) return {};
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

}  // namespace re7mp
