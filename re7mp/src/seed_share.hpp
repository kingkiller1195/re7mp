#pragma once
// (13.66) THE HOST'S SEED GOES TO THE OTHERS, launcher to launcher (the owner: "making people download the same and share it is too much for some people"). docs/BIORAND.md has the whole picture.
//
// The RECEIVER pulls: it asks for the next stretch, the host answers with exactly that. So one message is the request, the acknowledgement, the window, the way to resume (ask from where you
// are) and the proof that somebody clicked: a host never sends a byte of a file that was not asked for, and a receiver takes only the bytes it is waiting for.
//   * All files of the offer count as one long row of bytes; a position in it says everything. Pieces are kPiece bytes and end where a file ends.
//   * The window follows the DELAY: when an answer takes kTargetMs longer than the quickest one, less is asked for. What waits in a queue (Steam's, the router's) is what would make the game's own
//     packets late, so that wait is kept short at any speed. It also finds Steam's own limit by itself (guess: about 256 KB/s; never tried over real Steam).
//   * While somebody is in the game, the host sends kPlayingBytesPerS at most, to everybody together, in small pieces.
//   * The receiver writes into a folder of its own (names 0, 1, 2 ...), hashes while it writes, and compares each file with the offer as it ends. A piece has a checksum too.
// Packets are of a type of their own (PacketType::Seed). A launcher that does not know it drops them in its last "default:", and it gets none: a joiner says hello first, and only to a host that
// has said which seed it has (kMsgSeed), so to a launcher of 13.55 or later.
// Nothing here knows sockets, windows or threads (tests/core_tests.cpp, test_seed_share).
#include <chrono>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "biorand_seed.hpp"

namespace re7mp {

namespace seed_wire {
enum Op : uint8_t {
    Hello = 1,  // joiner -> host: "I can get a seed from you"
    Offer = 2,  // host -> joiner: the list (seed_offer_text), or nothing in it: no seed to give any more
    Get = 3,    // joiner -> host: offer, run, position, length, 1 = forget what I asked before
    Data = 4,   // host -> joiner: offer, run, position, checksum, bytes
    State = 5,  // joiner -> host: offer, run, what it is doing (SeedDoing), position
    Stop = 6,   // host -> joiner: offer, run, why (kStop...)
};
constexpr uint8_t kStopHost = 1, kStopGone = 2;  // the host pressed Stop / has another seed, or none, or its files changed
constexpr size_t kPiece = 8192, kPieceSmall = 2048;
struct Packet {
    uint8_t op = 0;
    uint32_t offer = 0, run = 0;
    uint64_t pos = 0;
    uint32_t len = 0;  // Get: how much; Data: the checksum
    uint8_t what = 0;  // Get: 1 = start over; State, Stop: the word
    const uint8_t* bytes = nullptr;
    size_t n = 0;
};
std::vector<uint8_t> encode(uint32_t session, const Packet& p);
bool decode(const void* data, size_t len, Packet& p);  // `bytes` points into `data`
}  // namespace seed_wire

// What a joiner is doing, for both windows.
enum class SeedDoing : uint8_t {
    Nothing = 0,
    Checking = 1,   // looking at what is there from an earlier try
    Getting = 2,
    Arrived = 3,    // all there, every file as offered; the window installs it
    WaitGame = 4,   // RE7 has to be closed first
    Installing = 5,
    Installed = 6,
    Cancelled = 7,
    Failed = 8,
    Stopped = 9,    // by the host
};

struct SeedGetView {  // the receiver's window
    std::shared_ptr<const SeedOffer> offer;  // null = the host offers nothing
    std::string refused;                     // an offer that was not taken, and why
    SeedDoing doing = SeedDoing::Nothing;
    std::string why;                         // Failed
    uint64_t have = 0, total = 0;
    int percent = 0, seconds_left = -1;      // -1 = not known yet
    bool waiting = false;                    // the link is down: it goes on by itself
    std::filesystem::path folder;            // Arrived: the files, "0", "1" ...
};
struct SeedSendView {  // the host's window, one per joiner
    uint64_t id = 0;
    bool can = false;  // its launcher said hello
    SeedDoing doing = SeedDoing::Nothing;
    int percent = 0, seconds_left = -1;
    bool sending = false;
};
std::string seed_time_left(int seconds);  // "about 2 min", "" for not known

using SeedClock = std::chrono::steady_clock;
using SeedSend = std::function<bool(uint64_t to, const std::vector<uint8_t>& packet)>;  // false = not now, tried again

class SeedSpeed {  // bytes per second over the last seconds
public:
    void add(SeedClock::time_point now, uint64_t have);
    void clear() { marks_.clear(); }
    int seconds_left(uint64_t have, uint64_t total) const;

private:
    std::deque<std::pair<SeedClock::time_point, uint64_t>> marks_;
};

class SeedSender {  // the host
public:
    void set_offer(std::shared_ptr<const SeedOffer> o, uint32_t session, const SeedSend& send);
    void hello(uint64_t from, uint32_t session, SeedClock::time_point now, const SeedSend& send);  // answered once in kHelloMs a player: the list can be 12 KB, and hellos cost their sender nothing
    void on_packet(uint64_t from, const seed_wire::Packet& p, SeedClock::time_point now);
    // At most `max_pieces` pieces, taking turns; `playing`: the slow lane. `room(id)`: may this player's link take more now?
    void pump(SeedClock::time_point now, uint32_t session, bool playing, int max_pieces, const std::function<bool(uint64_t)>& room, const SeedSend& send);
    void stop_all(uint32_t session, const SeedSend& send);
    void left(uint64_t id) { to_.erase(id); }
    void clear() { to_.clear(); }
    std::vector<SeedSendView> view(SeedClock::time_point now) const;
    bool busy() const;
    uint64_t bytes_sent() const { return sent_; }

    static constexpr uint64_t kPlayingBytesPerS = 64 * 1024;
    static constexpr uint64_t kMaxAsked = 1024 * 1024;  // per joiner: more is not remembered
    static constexpr int kHelloMs = 1500;                  // (an honest joiner says hello every 8 s, asks for 8 KB or more at a time, and has 48 requests open at most)
    static constexpr uint32_t kMinGet = 4096;
    static constexpr size_t kMaxGets = 64;

private:
    struct One {
        uint32_t run = 0, dead_run = 0;
        std::deque<std::pair<uint64_t, uint64_t>> asked;  // from, to
        uint64_t asked_bytes = 0, pos = 0;
        SeedDoing doing = SeedDoing::Nothing;
        SeedSpeed speed;
        SeedClock::time_point heard{}, wait_until{}, told{};
        uint64_t block_at = UINT64_MAX;  // the stretch of a file that was read last
        std::vector<uint8_t> block;
    };
    void tell(uint64_t to, uint32_t session, const SeedSend& send);  // the list
    bool read(One& o, uint64_t pos, size_t want, std::vector<uint8_t>& out);  // false = the file is not what was offered any more
    std::shared_ptr<const SeedOffer> offer_;
    std::map<uint64_t, One> to_;
    uint64_t next_ = 0;  // whose turn it is
    double budget_ = 0;
    SeedClock::time_point budget_at_{};
    uint64_t sent_ = 0;
};

struct SeedGetHooks {
    std::function<uint64_t(const std::filesystem::path&)> free_space;  // tests; empty = the drive is asked
};

class SeedGetter {  // everybody else
public:
    void on_offer(const std::string& text);
    // The click. `parent` is on the game's drive; a folder of this offer in it is gone on with, folders of other offers are deleted.
    bool start(const std::filesystem::path& parent, uint32_t run, const SeedGetHooks& hooks, SeedClock::time_point now);
    void cancel();
    void say(SeedDoing d, const std::string& why = "");  // the window's words after Arrived; one that does not follow from where we are is dropped (a Cancel that came first wins)
    void on_packet(const seed_wire::Packet& p, uint32_t session, SeedClock::time_point now, const SeedSend& send, uint64_t host);
    void pump(SeedClock::time_point now, uint32_t session, bool connected, uint64_t host, const SeedSend& send);
    // Another host, or this PC hosts now: the offer is over, also one that is here and waits for RE7 to close. What came stays on the disk (asked for again, it is not sent again). Only an install
    // that has begun is let finish. True = something was dropped that the player was waiting for.
    bool host_gone();
    SeedGetView view() const;
    size_t window() const { return static_cast<size_t>(window_); }

    static constexpr double kTargetMs = 80, kMinWindow = 16 * 1024, kMaxWindow = 384 * 1024;  // (Steam's own queue holds 512 KB for one player, the game's packets included)
    static constexpr int kStallMs = 4000;

private:
    void set_doing(SeedDoing d, const std::string& why = "");
    void fail(const std::string& why);
    void ask(SeedClock::time_point now, uint32_t session, uint64_t host, const SeedSend& send);
    bool open_next();   // the file `file_` for writing on
    bool end_file();    // compares it; false = failed
    void rehash();      // Checking: a stretch of what is there
    std::shared_ptr<const SeedOffer> offer_;
    std::string refused_, why_;
    SeedDoing doing_ = SeedDoing::Nothing;
    bool orphan_ = false;        // its host went while it was being put in
    std::filesystem::path dir_;
    uint32_t run_ = 0;
    size_t file_ = 0;            // the file being written
    uint64_t file_start_ = 0;    // where it begins in the row
    uint64_t have_ = 0, asked_ = 0;
    std::map<size_t, int> again_;  // a file that came wrong is asked for once more
    struct Sha;                    // (biorand_seed.cpp's SHA-256, carried on from piece to piece)
    std::shared_ptr<Sha> sha_;
    std::shared_ptr<std::ofstream> out_;
    std::shared_ptr<std::ifstream> old_;
    struct Asked { uint64_t pos; SeedClock::time_point at; };
    std::deque<Asked> waiting_;
    double window_ = 64 * 1024, best_ms_ = 1e9;
    uint64_t settle_ = 0;
    bool rising_ = true, link_ = true, start_over_ = true;
    SeedClock::time_point heard_{}, told_{};
    SeedDoing told_doing_ = SeedDoing::Nothing;
    SeedSpeed speed_;
};

// (13.66, the safety review) WHEN THE WINDOW MAY PUT A SEED IN: only the very list the player said yes to (its whole text: the short id in the packets can be made the same for two lists), once
// for each yes, and only after the engine has confirmed "Installing" (so a Cancel, or a host that left, wins).
class SeedInstallGate {
public:
    enum Do { Nothing, SayWait, AskInstall, Start, Drop };  // Drop: it is not what was agreed to
    void agree(const SeedOffer& shown) { *this = SeedInstallGate{}; agreed_ = seed_offer_text(shown); }
    Do next(const SeedGetView& v, bool i_am_host, const std::function<bool()>& game_there);

private:
    std::string agreed_;
    bool asked_ = false, started_ = false;
};
// What is left of downloads that were not finished (`stage` = the folder given to start()). Only folders and files with our own names, never through a link. older_than 0: whatever its age.
void clear_seed_stage(const std::filesystem::path& stage, std::chrono::hours older_than);

// The SHA-256 of biorand_seed.cpp for bytes that come in pieces.
class Sha256Stream {
public:
    Sha256Stream();
    void add(const uint8_t* p, size_t n);
    std::string done();

private:
    std::shared_ptr<void> s_;
};

// ---- words for the windows
std::string seed_get_question(const SeedOffer& o, const std::string& host, bool have_one, bool known_host);  // the question before anything is fetched
bool seed_scripts_known(const SeedOffer& o);
std::string seed_get_text(const SeedGetView& v, const std::string& host, const SeedNote& mine);  // one or two lines for a joiner; "" = nothing to say
std::string seed_send_text(const SeedSendView& v, SeedMatch match, const std::string& who, bool too_old);  // one line per joiner for the host

}  // namespace re7mp
