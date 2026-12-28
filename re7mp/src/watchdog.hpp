#pragma once
// (13.103, 28 Dec) THE LAUNCHER'S WATCHDOG. Report 20261228-024108: three times the other player's launcher fell silent together with their game, and nothing could say whether that launcher stood still, was
// killed, or the whole PC did. A thread of its own looks at two heartbeats (the engine's loop, the window) and writes to a file itself, so it still speaks when the launcher does not. It changes nothing.
//
// The file (recordings\watchdog.txt) holds only fixed words, times and memory numbers: no names, no accounts, no paths.
//   "the engine stands still since 3 s, at: messages from the game / reading a game file"   and, once it moves again, for how long it stood
//   "the whole PC stood still (or slept) for 12 s"    the watchdog itself was not woken: then nobody else is blamed
//   "the launcher did not close properly"             said at the next start, from alive.txt (written every 5 s, removed by a normal close)
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace re7mp {

inline long long watch_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// One heartbeat. `step` and `call` only ever point at string literals.
struct Beat {
    std::atomic<long long> at{0};  // the last beat, watch_ms(); 0 = not watched
    std::atomic<const char*> step{""};
    std::atomic<const char*> call{nullptr};
};
inline thread_local Beat* t_beat = nullptr;  // the beat of this thread, if it has one
inline void watch_step(const char* s) { if (t_beat) t_beat->step = s; }
struct WatchCall {  // something that can block (a file, Steam), for as long as it lives
    explicit WatchCall(const char* what) : beat_(t_beat) { if (beat_) before_ = beat_->call.exchange(what); }
    ~WatchCall() { if (beat_) beat_->call = before_; }
    WatchCall(const WatchCall&) = delete;
    WatchCall& operator=(const WatchCall&) = delete;
private:
    Beat* beat_;
    const char* before_ = nullptr;
};
struct WatchedLoop {  // a thread's loop is watched while this lives
    explicit WatchedLoop(Beat* b) : beat_(b) { t_beat = b; pass(); }
    ~WatchedLoop() { if (beat_) { beat_->at = 0; beat_->step = ""; } t_beat = nullptr; }
    WatchedLoop(const WatchedLoop&) = delete;
    WatchedLoop& operator=(const WatchedLoop&) = delete;
    void pass() { if (beat_) beat_->at = watch_ms(); }
private:
    Beat* beat_;
};

// What there is to say at a given moment. No clock, no thread and no file in here, so it can be tested.
class WatchLogic {
public:
    static constexpr long long kPcMs = 3000;
    struct One { const char* name; Beat* beat; long long limit; long long since = 0, next = 0; std::string where; };
    void add(const char* name, Beat* b, long long limit_ms) { ones_.push_back({name, b, limit_ms, 0, 0, {}}); }

    std::vector<std::string> tick(long long now) {
        std::vector<std::string> out;
        if (last_ && now - last_ > kPcMs) {
            out.push_back("the whole PC stood still (or slept) for " + secs(now - last_));
            quiet_until_ = now + kPcMs;  // the others need a moment too
        }
        last_ = now;
        for (auto& o : ones_) {
            const long long at = o.beat->at;
            const bool stuck = at != 0 && now - at > o.limit;
            if (o.since && (at == 0 || at > o.since)) {
                out.push_back(std::string(o.name) + (at == 0 ? " ended after standing still, at: " : " goes on; it stood still for " + secs(at - o.since) + ", at: ") + o.where);
                o.since = 0;
            }
            if (!stuck || (!o.since && now < quiet_until_)) continue;
            if (!o.since) { o.since = at; o.next = 0; }
            if (now < o.next) continue;
            const char* call = o.beat->call;
            const char* step = o.beat->step;
            o.where = std::string(step && *step ? step : "(not known)") + (call ? std::string(" / ") + call : std::string());
            out.push_back(std::string(o.name) + " stands still since " + secs(now - at) + ", at: " + o.where);
            o.next = now + (std::max)(10000LL, now - at);  // said at about 3, 13, 26, 52 s ...
        }
        return out;
    }

private:
    static std::string secs(long long ms) { return std::to_string(ms / 1000) + "." + std::to_string(ms % 1000 / 100) + " s"; }
    std::vector<One> ones_;
    long long last_ = 0, quiet_until_ = 0;
};

class Watchdog {
public:
    Beat engine, window;
    ~Watchdog() { stop(); }

    // `memory` gives a few words about the free memory, or "".
    void start(const std::filesystem::path& dir, std::function<std::string()> memory) {
        if (thread_.joinable()) return;
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        file_ = dir / "watchdog.txt";
        alive_ = dir / "alive.txt";
        memory_ = std::move(memory);
        shorten();
        const auto when = std::filesystem::last_write_time(alive_, ec);
        if (!ec) {
            const bool fresh = std::filesystem::file_time_type::clock::now() - when < std::chrono::seconds(12);
            std::ifstream f(alive_, std::ios::binary);
            const std::string was((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            say(fresh ? "the launcher was opened while another one was open, or right after it was ended. The last sign of it: " + was
                      : "the launcher did not close properly the last time (a crash, ended by hand, or the PC went off). The last sign of it: " + was);
        }
        write("launcher opened; " + memory_());
        logic_ = WatchLogic{};
        logic_.add("the engine", &engine, 3000);
        logic_.add("the window", &window, 5000);
        end_ = false;
        thread_ = std::thread([this] { run(); });
    }
    void stop() {  // a normal close
        if (!thread_.joinable()) return;
        { std::lock_guard<std::mutex> g(mu_); end_ = true; }
        wake_.notify_all();
        thread_.join();
        write("launcher closed");
        std::error_code ec;
        std::filesystem::remove(alive_, ec);
    }
    std::vector<std::string> drain() { std::lock_guard<std::mutex> g(mu_); std::vector<std::string> o; o.swap(lines_); return o; }  // for the launcher's own log

    static std::string stamp() {
        const std::time_t tt = std::time(nullptr);
        std::tm t{};
#ifdef _WIN32
        localtime_s(&t, &tt);
#else
        localtime_r(&tt, &t);
#endif
        char b[32];
        std::strftime(b, sizeof(b), "%Y-%m-%d %H:%M:%S", &t);
        return b;
    }

private:
    void run() {
        long long alive_due = 0, low_due = 0;
        for (;;) {
            {
                std::unique_lock<std::mutex> g(mu_);
                if (wake_.wait_for(g, std::chrono::milliseconds(250), [this] { return end_; })) return;
            }
            const long long now = watch_ms();
            for (const auto& l : logic_.tick(now)) say(l + "; " + memory_());
            if (now >= alive_due) {
                alive_due = now + 5000;
                const std::string mem = memory_();
                const char* step = engine.at ? engine.step.load() : "not connected";
                std::ofstream f(alive_, std::ios::binary | std::ios::trunc);
                f << stamp() << ", the engine at: " << step << "; " << mem;
                if (mem.find("LOW") != std::string::npos && now >= low_due) {
                    low_due = now + 60000;
                    say(mem);
                }
            }
        }
    }
    void say(const std::string& s) {
        write(s);
        std::lock_guard<std::mutex> g(mu_);
        if (lines_.size() < 50) lines_.push_back("Watchdog: " + s);
    }
    void write(const std::string& s) {
        std::ofstream f(file_, std::ios::binary | std::ios::app);
        f << stamp() << "  " << s << "\r\n";
    }
    void shorten() {  // the last 100 KB are plenty
        std::error_code ec;
        if (std::filesystem::file_size(file_, ec) <= 200000 || ec) return;
        std::string t;
        {
            std::ifstream f(file_, std::ios::binary);
            t.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        std::ofstream(file_, std::ios::binary | std::ios::trunc) << t.substr(t.size() - (std::min<size_t>)(t.size(), 100000));
    }

    std::filesystem::path file_, alive_;
    std::function<std::string()> memory_;
    WatchLogic logic_;
    std::thread thread_;
    std::mutex mu_;
    std::condition_variable wake_;
    bool end_ = false;
    std::vector<std::string> lines_;
};

}  // namespace re7mp
