// (13.66) The host's seed goes to the others: see seed_share.hpp and docs/BIORAND.md.
#include "seed_share.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>

#include "packet.hpp"

namespace fs = std::filesystem;

namespace re7mp {

// ------------------------------------------------------------------ on the wire

namespace seed_wire {
#pragma pack(push, 1)
struct Fixed {
    Header h;
    uint8_t op;
    uint8_t what;
    uint32_t offer, run;
    uint64_t pos;
    uint32_t len;
};
#pragma pack(pop)

std::vector<uint8_t> encode(uint32_t session, const Packet& p) {
    Fixed f{};
    f.h = make_header(PacketType::Seed, session);
    f.op = p.op;
    f.what = p.what;
    f.offer = p.offer;
    f.run = p.run;
    f.pos = p.pos;
    f.len = p.len;
    std::vector<uint8_t> out(sizeof(f) + p.n);
    std::memcpy(out.data(), &f, sizeof(f));
    if (p.n) std::memcpy(out.data() + sizeof(f), p.bytes, p.n);
    return out;
}

bool decode(const void* data, size_t len, Packet& p) {
    if (len < sizeof(Fixed) || peek_type(data, len) != static_cast<int>(PacketType::Seed)) return false;
    Fixed f;
    std::memcpy(&f, data, sizeof(f));
    p.op = f.op;
    p.what = f.what;
    p.offer = f.offer;
    p.run = f.run;
    p.pos = f.pos;
    p.len = f.len;
    p.bytes = static_cast<const uint8_t*>(data) + sizeof(f);
    p.n = len - sizeof(f);
    if (p.op < Hello || p.op > Stop) return false;
    if (p.op == Data ? (p.n == 0 || p.n > kPiece) : p.op == Offer ? p.n > 12000 : p.n != 0) return false;
    return true;
}
}  // namespace seed_wire

using seed_wire::Packet;

namespace {
// Which file a position lies in, and where that file begins.
bool file_at(const SeedOffer& o, uint64_t pos, size_t& file, uint64_t& start) {
    start = 0;
    for (file = 0; file < o.files.size(); ++file) {
        if (pos < start + o.files[file].size) return true;
        start += o.files[file].size;
    }
    return false;
}
constexpr uint64_t kBlock = 256 * 1024;  // read from the disk at once: a file is never kept open (the seed could not be taken out while somebody gets it)
constexpr char kNote[] = "offer.txt";
}  // namespace

// ------------------------------------------------------------------ speed

void SeedSpeed::add(SeedClock::time_point now, uint64_t have) {
    if (!marks_.empty() && (have < marks_.back().second)) marks_.clear();
    if (marks_.empty() || now - marks_.back().first >= std::chrono::milliseconds(250)) marks_.emplace_back(now, have);
    while (marks_.size() > 2 && now - marks_.front().first > std::chrono::seconds(8)) marks_.pop_front();
}
int SeedSpeed::seconds_left(uint64_t have, uint64_t total) const {
    if (marks_.size() < 3) return -1;
    const double s = std::chrono::duration<double>(marks_.back().first - marks_.front().first).count();
    const double bytes = static_cast<double>(marks_.back().second - marks_.front().second);
    if (s < 0.9 || bytes <= 0) return -1;
    return static_cast<int>(std::min(359999.0, static_cast<double>(total - std::min(have, total)) / (bytes / s) + 0.5));
}
std::string seed_time_left(int s) {
    if (s < 0) return {};
    if (s < 60) return "about " + std::to_string(std::max(1, (s + 4) / 5 * 5)) + " s";
    if (s < 5400) return "about " + std::to_string((s + 30) / 60) + " min";
    return "about " + std::to_string((s + 1800) / 3600) + " h";
}

// ------------------------------------------------------------------ the host

void SeedSender::set_offer(std::shared_ptr<const SeedOffer> o, uint32_t session, const SeedSend& send) {
    if ((offer_ ? offer_->id : 0) == (o ? o->id : 0)) {
        offer_ = std::move(o);
        return;
    }
    Packet stop;
    stop.op = seed_wire::Stop;
    stop.what = seed_wire::kStopGone;
    stop.offer = offer_ ? offer_->id : 0;
    offer_ = std::move(o);
    for (auto& kv : to_) {
        One& one = kv.second;
        if (one.run != 0) {
            stop.run = one.run;
            send(kv.first, seed_wire::encode(session, stop));
        }
        one = One{};
        tell(kv.first, session, send);
    }
}

void SeedSender::hello(uint64_t from, uint32_t session, SeedClock::time_point now, const SeedSend& send) {
    One& o = to_[from];
    if (o.told != SeedClock::time_point{} && now - o.told < std::chrono::milliseconds(kHelloMs)) return;
    o.told = now;
    tell(from, session, send);
}

void SeedSender::tell(uint64_t from, uint32_t session, const SeedSend& send) {
    Packet p;
    p.op = seed_wire::Offer;
    std::string text;
    if (offer_) text = seed_offer_text(*offer_);
    p.offer = offer_ ? offer_->id : 0;
    p.bytes = reinterpret_cast<const uint8_t*>(text.data());
    p.n = text.size();
    send(from, seed_wire::encode(session, p));
}

void SeedSender::on_packet(uint64_t from, const Packet& p, SeedClock::time_point now) {
    const auto it = to_.find(from);
    if (it == to_.end() || !offer_ || p.offer != offer_->id || p.run == 0) return;
    One& o = it->second;
    if (p.run == o.dead_run) return;  // stopped here: only a new click there begins again
    if (p.op == seed_wire::State) {
        if (p.what > static_cast<uint8_t>(SeedDoing::Stopped)) return;
        o.doing = static_cast<SeedDoing>(p.what);
        o.heard = now;
        if (o.doing != SeedDoing::Getting && o.doing != SeedDoing::Checking) {
            o.asked.clear();
            o.asked_bytes = 0;
            o.block.clear();
            o.block.shrink_to_fit();
            o.block_at = UINT64_MAX;
        }
        return;
    }
    if (p.op != seed_wire::Get) return;
    if (p.run != o.run || p.what == 1) {
        if (p.run != o.run) o.speed.clear();
        o.run = p.run;
        o.asked.clear();
        o.asked_bytes = 0;
        o.wait_until = {};
    }
    o.heard = now;
    o.doing = SeedDoing::Getting;
    if (p.len == 0 || p.pos >= offer_->bytes || o.asked_bytes + p.len > kMaxAsked || o.asked.size() >= kMaxGets) return;
    if (p.len < kMinGet && p.pos + p.len < offer_->bytes) return;  // (each may cost a stretch read from the disk)
    const uint64_t to = std::min<uint64_t>(offer_->bytes, p.pos + p.len);
    o.asked.emplace_back(p.pos, to);
    o.asked_bytes += to - p.pos;
}

bool SeedSender::read(One& o, uint64_t pos, size_t want, std::vector<uint8_t>& out) {
    size_t i = 0;
    uint64_t start = 0;
    if (!file_at(*offer_, pos, i, start)) return false;
    const SeedFile& f = offer_->files[i];
    const uint64_t in = pos - start;
    want = static_cast<size_t>(std::min<uint64_t>(want, f.size - in));
    if (!f.data.empty()) {
        out.assign(f.data.begin() + static_cast<std::ptrdiff_t>(in), f.data.begin() + static_cast<std::ptrdiff_t>(in + want));
        return true;
    }
    const uint64_t b = in / kBlock * kBlock;
    if (o.block_at != start + b) {
        std::error_code ec;
        // only what is still the file that was compared with the list
        if (fs::file_size(f.from, ec) != f.size || ec || i >= offer_->when.size() || fs::last_write_time(f.from, ec) != offer_->when[i] || ec) return false;
        std::ifstream r(f.from, std::ios::binary);
        o.block.resize(static_cast<size_t>(std::min<uint64_t>(kBlock, f.size - b)));
        r.seekg(static_cast<std::streamoff>(b));
        if (!r.read(reinterpret_cast<char*>(o.block.data()), static_cast<std::streamsize>(o.block.size()))) {
            o.block_at = UINT64_MAX;
            return false;
        }
        o.block_at = start + b;
    }
    const size_t at = static_cast<size_t>(in - b);
    want = std::min(want, o.block.size() - at);
    out.assign(o.block.begin() + static_cast<std::ptrdiff_t>(at), o.block.begin() + static_cast<std::ptrdiff_t>(at + want));
    return true;
}

void SeedSender::pump(SeedClock::time_point now, uint32_t session, bool playing, int max_pieces, const std::function<bool(uint64_t)>& room, const SeedSend& send) {
    if (!offer_ || to_.empty()) return;
    const double since = std::min(1.0, std::chrono::duration<double>(now - budget_at_).count());
    budget_at_ = now;
    budget_ = playing ? std::min<double>(4 * seed_wire::kPieceSmall, budget_ + since * static_cast<double>(kPlayingBytesPerS)) : 0;
    const size_t piece = playing ? seed_wire::kPieceSmall : seed_wire::kPiece;
    if (playing) max_pieces = 1;
    size_t idle = 0;
    auto it = to_.upper_bound(next_);
    while (max_pieces > 0 && idle < to_.size()) {
        if (it == to_.end()) it = to_.begin();
        const uint64_t id = it->first;
        One& o = it->second;
        ++it;
        ++idle;
        if (o.asked.empty() || now < o.wait_until || (playing && budget_ < static_cast<double>(piece)) || !room(id)) continue;
        std::vector<uint8_t> d;
        auto& a = o.asked.front();
        Packet p;
        p.offer = offer_->id;
        p.run = o.run;
        if (!read(o, a.first, static_cast<size_t>(std::min<uint64_t>(piece, a.second - a.first)), d)) {
            // changed under our hands, or it cannot be read now: said to this player, who can click again; the window makes a new offer when it looks at the seed again
            p.op = seed_wire::Stop;
            p.what = seed_wire::kStopGone;
            send(id, seed_wire::encode(session, p));
            o.dead_run = o.run;
            o.run = 0;
            o.asked.clear();
            o.asked_bytes = 0;
            o.doing = SeedDoing::Failed;
            continue;
        }
        p.op = seed_wire::Data;
        p.pos = a.first;
        p.len = crc32(d.data(), d.size());
        p.bytes = d.data();
        p.n = d.size();
        next_ = id;
        if (!send(id, seed_wire::encode(session, p))) {
            o.wait_until = now + std::chrono::milliseconds(100);  // (Steam: its queue is full) the same piece again a little later
            continue;
        }
        idle = 0;
        --max_pieces;
        sent_ += d.size();
        budget_ -= static_cast<double>(std::max(piece, d.size()));  // (a small one costs as much: a packet, and a look at the disk)
        a.first += d.size();
        o.asked_bytes -= d.size();
        o.pos = a.first;
        o.speed.add(now, o.pos);
        if (a.first >= a.second) o.asked.pop_front();
    }
}

void SeedSender::stop_all(uint32_t session, const SeedSend& send) {
    for (auto& kv : to_) {
        One& o = kv.second;
        if (o.run == 0 || (o.doing != SeedDoing::Getting && o.doing != SeedDoing::Checking)) continue;
        Packet p;
        p.op = seed_wire::Stop;
        p.what = seed_wire::kStopHost;
        p.offer = offer_ ? offer_->id : 0;
        p.run = o.run;
        send(kv.first, seed_wire::encode(session, p));
        o.dead_run = o.run;
        o.run = 0;
        o.asked.clear();
        o.asked_bytes = 0;
        o.doing = SeedDoing::Stopped;
    }
}

bool SeedSender::busy() const {
    return std::any_of(to_.begin(), to_.end(), [](const auto& kv) { return kv.second.run != 0 && (kv.second.doing == SeedDoing::Getting || kv.second.doing == SeedDoing::Checking); });
}

std::vector<SeedSendView> SeedSender::view(SeedClock::time_point now) const {
    std::vector<SeedSendView> out;
    for (const auto& kv : to_) {
        SeedSendView v;
        v.id = kv.first;
        v.can = true;
        v.doing = kv.second.doing;
        if (offer_ && offer_->bytes) v.percent = static_cast<int>(kv.second.pos * 100 / offer_->bytes);
        v.sending = v.doing == SeedDoing::Getting && now - kv.second.heard < std::chrono::seconds(15);
        v.seconds_left = v.sending && offer_ ? kv.second.speed.seconds_left(kv.second.pos, offer_->bytes) : -1;
        out.push_back(v);
    }
    return out;
}

// ------------------------------------------------------------------ everybody else

struct SeedGetter::Sha {
    Sha256Stream s;
};

void SeedGetter::on_offer(const std::string& text) {
    if (doing_ == SeedDoing::Installing) return;  // (it is told again by the next hello)
    if (text.empty()) {
        refused_.clear();
        set_doing(SeedDoing::Nothing);  // (also one that is here and waits for RE7 to close: the host does not play with it any more)
        offer_.reset();
        return;
    }
    SeedOffer o;
    std::string why;
    if (!parse_seed_offer(text, o, why)) {
        if (doing_ == SeedDoing::Getting || doing_ == SeedDoing::Checking || doing_ == SeedDoing::Arrived || doing_ == SeedDoing::WaitGame) set_doing(SeedDoing::Stopped);
        offer_.reset();
        refused_ = why;
        return;
    }
    refused_.clear();
    if (offer_ && seed_offer_text(*offer_) == text) return;  // (the text, not the id: two lists can be made to have the same one)
    out_.reset();
    old_.reset();
    waiting_.clear();
    doing_ = SeedDoing::Nothing;
    why_.clear();
    have_ = asked_ = 0;
    offer_ = std::make_shared<const SeedOffer>(std::move(o));
}

void SeedGetter::fail(const std::string& why) {
    set_doing(SeedDoing::Failed, why);
}

void SeedGetter::set_doing(SeedDoing d, const std::string& why) {
    doing_ = d;
    why_ = why;
    if (d != SeedDoing::Getting && d != SeedDoing::Checking) {
        out_.reset();
        old_.reset();
        waiting_.clear();
        speed_.clear();
    }
}

void SeedGetter::cancel() {
    if (doing_ == SeedDoing::Getting || doing_ == SeedDoing::Checking || doing_ == SeedDoing::Arrived || doing_ == SeedDoing::WaitGame) set_doing(SeedDoing::Cancelled);
}

bool SeedGetter::host_gone() {
    refused_.clear();
    if (doing_ == SeedDoing::Installing) {
        orphan_ = true;
        return false;
    }
    const bool waited = doing_ == SeedDoing::Getting || doing_ == SeedDoing::Checking || doing_ == SeedDoing::Arrived || doing_ == SeedDoing::WaitGame;
    set_doing(SeedDoing::Nothing);
    offer_.reset();
    return waited;
}

void SeedGetter::say(SeedDoing d, const std::string& why) {
    const bool here = doing_ == SeedDoing::Arrived || doing_ == SeedDoing::WaitGame;
    if (d == SeedDoing::Cancelled) {
        cancel();
    } else if ((d == SeedDoing::WaitGame && doing_ == SeedDoing::Arrived) || (d == SeedDoing::Installing && here)) {
        set_doing(d);
    } else if ((d == SeedDoing::Installed || d == SeedDoing::Failed) && doing_ == SeedDoing::Installing) {
        set_doing(d, why);
        if (orphan_) {  // the one it came from is not the host any more: nothing of it is shown under another name
            orphan_ = false;
            set_doing(SeedDoing::Nothing);
            offer_.reset();
        }
    }
}

SeedInstallGate::Do SeedInstallGate::next(const SeedGetView& v, bool i_am_host, const std::function<bool()>& game_there) {
    const bool here = v.doing == SeedDoing::Arrived || v.doing == SeedDoing::WaitGame;
    if (started_ || !v.offer || (!here && v.doing != SeedDoing::Installing)) return Nothing;
    if (here && (i_am_host || asked_)) return Nothing;
    if (agreed_.empty() || seed_offer_text(*v.offer) != agreed_) return here ? Drop : Nothing;
    if (!here) {
        if (!asked_) return Nothing;
        started_ = true;
        return Start;
    }
    if (game_there()) return v.doing == SeedDoing::Arrived ? SayWait : Nothing;
    asked_ = true;
    return AskInstall;
}

void clear_seed_stage(const fs::path& stage, std::chrono::hours older_than) {
    std::error_code ec;
    const auto real_dir = [](const fs::path& p) {  // (a link or a junction is another type)
        std::error_code e;
        return fs::symlink_status(p, e).type() == fs::file_type::directory;
    };
    const auto all_of = [](const std::string& s, const char* set) { return !s.empty() && s.find_first_not_of(set) == std::string::npos; };
    if (!real_dir(stage)) return;
    std::vector<fs::path> dirs;
    for (fs::directory_iterator it(stage, ec), end; !ec && it != end; it.increment(ec)) dirs.push_back(it->path());
    for (const auto& d : dirs) {
        const std::string name = d.filename().u8string();
        if (name.size() != 8 || !all_of(name, "0123456789abcdef") || !real_dir(d)) continue;
        std::vector<fs::path> files;
        auto newest = fs::file_time_type::min();
        ec.clear();
        for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().u8string();
            std::error_code e;
            if ((n != kNote && !all_of(n, "0123456789")) || fs::symlink_status(it->path(), e).type() != fs::file_type::regular) continue;
            files.push_back(it->path());
            const auto when = fs::last_write_time(it->path(), e);
            if (!e) newest = std::max(newest, when);
        }
        if (older_than.count() > 0 && !files.empty() && newest > fs::file_time_type::clock::now() - older_than) continue;
        for (const auto& f : files) fs::remove(f, ec);
        fs::remove(d, ec);  // (stays when something else is in it)
    }
    fs::remove(stage, ec);
}

bool SeedGetter::start(const fs::path& parent, uint32_t run, const SeedGetHooks& hooks, SeedClock::time_point now) {
    if (!offer_ || run == 0 || doing_ == SeedDoing::Getting || doing_ == SeedDoing::Checking || doing_ == SeedDoing::Installing) return false;
    set_doing(SeedDoing::Checking);
    run_ = run;
    char name[16];
    std::snprintf(name, sizeof(name), "%08x", static_cast<unsigned>(offer_->id));
    dir_ = parent / name;
    std::error_code ec;
    for (fs::directory_iterator it(parent, ec), end; !ec && it != end; it.increment(ec)) {  // an earlier seed that was not finished
        std::error_code e2;
        if (it->path().filename() != fs::path(name)) fs::remove_all(it->path(), e2);
    }
    fs::create_directories(dir_, ec);
    const std::string text = seed_offer_text(*offer_);
    {   // what lies there belongs to this very list, or it is thrown away
        std::ifstream f(dir_ / kNote, std::ios::binary);
        const std::string was((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        f.close();
        if (was != text) {
            fs::remove_all(dir_, ec);
            fs::create_directories(dir_, ec);
            std::ofstream w(dir_ / kNote, std::ios::binary);
            w << text;
            if (!w.flush()) {
                fail("Nothing can be written into the RE7 folder.");
                return false;
            }
        }
    }
    uint64_t there = 0;
    for (size_t i = 0; i < offer_->files.size(); ++i) {
        const auto n = fs::file_size(dir_ / std::to_string(i), ec);
        if (!ec) there += std::min<uint64_t>(n, offer_->files[i].size);
    }
    uint64_t space = 0;
    if (hooks.free_space) {
        space = hooks.free_space(dir_);
    } else {
        const auto s = fs::space(dir_, ec);
        space = ec ? UINT64_MAX : s.available;
    }
    const uint64_t need = offer_->bytes - std::min(there, offer_->bytes) + 64ull * 1024 * 1024;
    if (space < need) {
        fail("There is not enough free space on the game's drive: " + std::to_string(need / (1024 * 1024) + 1) + " MB are needed.");
        return false;
    }
    file_ = 0;
    file_start_ = have_ = asked_ = 0;
    again_.clear();
    sha_ = std::make_shared<Sha>();
    out_.reset();
    old_.reset();
    waiting_.clear();
    window_ = 64 * 1024;
    best_ms_ = 1e9;
    rising_ = start_over_ = true;
    settle_ = 0;
    heard_ = now;
    told_doing_ = SeedDoing::Nothing;
    return true;
}

// The files that are there from an earlier try are hashed again, a megabyte per pass; the first one that is short or missing is where it goes on.
void SeedGetter::rehash() {
    std::error_code ec;
    const uint64_t size = offer_->files[file_].size;
    if (!old_) {
        const fs::path p = dir_ / std::to_string(file_);
        const auto n = fs::file_size(p, ec);
        if (ec || n == 0 || n > size) {
            fs::remove(p, ec);
            for (size_t i = file_ + 1; i < offer_->files.size(); ++i) fs::remove(dir_ / std::to_string(i), ec);
            asked_ = have_;
            set_doing(SeedDoing::Getting);
            return;
        }
        old_ = std::make_shared<std::ifstream>(p, std::ios::binary);
    }
    std::vector<uint8_t> b(1 << 20);
    old_->read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(b.size()));
    const size_t got = static_cast<size_t>(std::max<std::streamsize>(0, old_->gcount()));
    sha_->s.add(b.data(), got);
    have_ += got;
    if (got == b.size() && have_ < file_start_ + size) return;
    old_.reset();
    if (have_ < file_start_ + size) {  // this one was being written
        asked_ = have_;
        set_doing(SeedDoing::Getting);
        return;
    }
    if (!end_file()) return;
    if (file_ >= offer_->files.size()) set_doing(SeedDoing::Arrived);
}

bool SeedGetter::open_next() {
    if (out_) return true;
    const fs::path p = dir_ / std::to_string(file_);
    const bool on = have_ > file_start_;
    out_ = std::make_shared<std::ofstream>(p, std::ios::binary | (on ? std::ios::app : std::ios::trunc));
    if (*out_) return true;
    out_.reset();
    fail("Nothing can be written into the RE7 folder.");
    return false;
}

bool SeedGetter::end_file() {
    if (out_) {
        out_->flush();
        const bool ok = out_->good();
        out_.reset();
        if (!ok) {
            fail("The files could not be written (is the drive full?).");
            return false;
        }
    }
    const SeedFile& f = offer_->files[file_];
    const bool same = sha_->s.done() == f.sha;
    sha_ = std::make_shared<Sha>();
    if (!same) {
        std::error_code ec;
        fs::remove(dir_ / std::to_string(file_), ec);
        if (++again_[file_] > 1) {
            fail(f.path + " did not arrive as the host offered it. Nothing was installed.");
            return false;
        }
        have_ = asked_ = file_start_;  // once more from its beginning
        waiting_.clear();
        start_over_ = true;
        if (doing_ == SeedDoing::Checking) set_doing(SeedDoing::Getting);
        return true;
    }
    file_start_ += f.size;
    ++file_;
    return true;
}

void SeedGetter::on_packet(const Packet& p, uint32_t session, SeedClock::time_point now, const SeedSend& send, uint64_t host) {
    if (p.op == seed_wire::Offer) {
        on_offer(std::string(reinterpret_cast<const char*>(p.bytes), p.n));
        return;
    }
    if (!offer_ || p.offer != offer_->id || p.run != run_) return;
    if (p.op == seed_wire::Stop) {
        if (doing_ == SeedDoing::Getting || doing_ == SeedDoing::Checking) set_doing(SeedDoing::Stopped);
        return;
    }
    if (p.op != seed_wire::Data || doing_ != SeedDoing::Getting) return;
    const SeedFile& f = offer_->files[file_];
    if (p.pos != have_ || p.n > file_start_ + f.size - have_) return;  // a piece of an earlier request, or none that was asked for
    if (p.pos + p.n > asked_) return;
    if (crc32(p.bytes, p.n) != p.len) {  // damaged on its way
        start_over_ = true;
        asked_ = have_;
        waiting_.clear();
        ask(now, session, host, send);
        return;
    }
    // the delay: from asking for a stretch to its first piece
    while (!waiting_.empty() && waiting_.front().pos < p.pos) waiting_.pop_front();
    if (!waiting_.empty() && waiting_.front().pos == p.pos) {
        const double ms = std::chrono::duration<double, std::milli>(now - waiting_.front().at).count();
        waiting_.pop_front();
        best_ms_ = std::min(best_ms_, ms);
        if (p.pos >= settle_) {  // (answers to what was asked before the last change still tell of the old window)
            if (ms - best_ms_ > kTargetMs) {
                rising_ = false;
                window_ *= std::max(0.3, (best_ms_ + kTargetMs * 0.7) / ms);  // what the line carries in that time
                settle_ = asked_;
            } else if (rising_) {
                window_ *= 1.5;
                settle_ = asked_;
            } else {
                window_ += 4 * 1024;
            }
        }
        window_ = std::min<double>(kMaxWindow, std::max<double>(kMinWindow, window_));
    }
    heard_ = now;
    if (!open_next()) return;
    out_->write(reinterpret_cast<const char*>(p.bytes), static_cast<std::streamsize>(p.n));
    if (!*out_) {
        fail("The files could not be written (is the drive full?).");
        return;
    }
    sha_->s.add(p.bytes, p.n);
    have_ += p.n;
    speed_.add(now, have_);
    if (have_ == file_start_ + f.size) {
        if (!end_file()) return;
        if (file_ >= offer_->files.size()) {
            set_doing(SeedDoing::Arrived);
            return;
        }
    }
    ask(now, session, host, send);
}

void SeedGetter::ask(SeedClock::time_point now, uint32_t session, uint64_t host, const SeedSend& send) {
    if (doing_ != SeedDoing::Getting || !link_) return;
    const uint32_t step = static_cast<uint32_t>(std::min(65536.0, std::max(8192.0, window_ / 4)));
    while (asked_ < offer_->bytes && asked_ - have_ < static_cast<uint64_t>(window_)) {
        Packet p;
        p.op = seed_wire::Get;
        p.offer = offer_->id;
        p.run = run_;
        p.pos = asked_;
        p.len = static_cast<uint32_t>(std::min<uint64_t>(step, offer_->bytes - asked_));
        p.what = start_over_ ? 1 : 0;
        if (!send(host, seed_wire::encode(session, p))) return;
        start_over_ = false;
        waiting_.push_back({asked_, now});
        asked_ += p.len;
    }
}

void SeedGetter::pump(SeedClock::time_point now, uint32_t session, bool connected, uint64_t host, const SeedSend& send) {
    if (doing_ == SeedDoing::Checking) rehash();
    if (connected && !link_) {  // back: go on from what is here
        start_over_ = true;
        asked_ = have_;
        waiting_.clear();
        heard_ = now;
        speed_.clear();
    }
    link_ = connected;
    if (!connected || !offer_ || run_ == 0) return;
    if (doing_ == SeedDoing::Getting) {
        if (now - heard_ > std::chrono::milliseconds(kStallMs)) {  // nothing for a while: a lost request, or a host that restarted
            start_over_ = true;
            asked_ = have_;
            waiting_.clear();
            heard_ = now;
            window_ = kMinWindow;
        }
        ask(now, session, host, send);
    }
    if (doing_ != SeedDoing::Nothing && (doing_ != told_doing_ || now - told_ > std::chrono::seconds(5)) && doing_ != SeedDoing::Getting) {
        Packet p;
        p.op = seed_wire::State;
        p.offer = offer_->id;
        p.run = run_;
        p.what = static_cast<uint8_t>(doing_);
        p.pos = have_;
        if (send(host, seed_wire::encode(session, p))) {
            told_ = now;
            told_doing_ = doing_;
        }
    }
    if (doing_ == SeedDoing::Getting) told_doing_ = doing_;
}

SeedGetView SeedGetter::view() const {
    SeedGetView v;
    v.offer = offer_;
    v.refused = refused_;
    v.doing = doing_;
    v.why = why_;
    v.have = have_;
    v.total = offer_ ? offer_->bytes : 0;
    v.percent = v.total ? static_cast<int>(have_ * 100 / v.total) : 0;
    v.seconds_left = doing_ == SeedDoing::Getting && link_ ? speed_.seconds_left(have_, v.total) : -1;
    v.waiting = doing_ == SeedDoing::Getting && !link_;
    if (doing_ == SeedDoing::Arrived || doing_ == SeedDoing::WaitGame || doing_ == SeedDoing::Installing) v.folder = dir_;
    return v;
}

// ------------------------------------------------------------------ words

bool seed_scripts_known(const SeedOffer& o) {
    int n = 0;
    return unknown_seed_scripts(o.files, n).empty();
}

static std::string size_words(uint64_t bytes) { return std::to_string(std::max<uint64_t>(1, (bytes + 512 * 1024) / (1024 * 1024))) + " MB"; }
static std::string seed_words(const std::string& seed) { return seed.empty() ? std::string("a BioRand seed") : "BioRand seed " + seed; }

std::string seed_get_question(const SeedOffer& o, const std::string& host, bool have_one, bool known_host) {
    int scripts = 0;
    const std::vector<std::string> strange = unknown_seed_scripts(o.files, scripts);
    std::string s = "Get " + seed_words(o.seed) + " (" + size_words(o.bytes) + ") from " + host + " and install it?\n\n";
    if (have_one) s += "The seed you have in now is taken out first.\n\n";
    if (scripts > 0) {
        s += "A SEED CONTAINS SCRIPTS THAT RUN IN YOUR GAME. Only take one from somebody you trust.\n";
        if (strange.empty()) {
            s += "This one's " + std::to_string(scripts) + " scripts are BioRand's own, unchanged (compared with the versions this launcher knows).\n\n";
        } else {
            s += "WARNING: " + std::to_string(strange.size()) + " of its " + std::to_string(scripts) + " scripts are NOT ones this launcher knows (" + strange.front() + (strange.size() > 1 ? ", ..." : "") +
                 "). They can be from a newer BioRand, or changed by somebody. This launcher cannot tell which.\n\n";
        }
    } else {
        s += "This seed has no scripts, only changed game files. Only take one from somebody you trust.\n\n";
    }
    if (!known_host) s += "You have not taken a seed from " + host + " before.\n\n";
    s += "No file of the game or of another mod is replaced, and \"" + seed_remove_button() + "\" on the BioRand 7 page takes it out again. RE7 has to be closed to finish. You all need a NEW GAME for it.";
    return s;
}

std::string seed_get_text(const SeedGetView& v, const std::string& host, const SeedNote& mine) {
    const std::string left = seed_time_left(v.seconds_left);
    switch (v.doing) {
        case SeedDoing::Checking: return "Looking at what is here from the last time: " + std::to_string(v.percent) + "%";
        case SeedDoing::Getting:
            if (v.waiting) return "The link to " + host + " is down. It goes on by itself at " + std::to_string(v.percent) + "%.";
            return "Getting the seed from " + host + ": " + std::to_string(v.percent) + "%" + (left.empty() ? "" : ", " + left + " left");
        case SeedDoing::Arrived:
        case SeedDoing::Installing: return "The seed is here. Checking it and putting it in...";
        case SeedDoing::WaitGame: return "The seed is here. CLOSE RE7 TO FINISH.";
        case SeedDoing::Failed: return "It did not work: " + v.why;
        default: break;
    }
    if (!v.refused.empty()) return v.refused;
    if (!v.offer) return {};
    if (mine.state == "in" && mine.fingerprint == v.offer->fingerprint) return "Ready, you have the same seed as " + host + ".";
    std::string s = v.doing == SeedDoing::Stopped ? "It was stopped by " + host + ". " : v.doing == SeedDoing::Cancelled ? "Cancelled. " : "";
    return s + host + " plays with " + seed_words(v.offer->seed) + ". Get it from them? (" + size_words(v.offer->bytes) + ")";
}

std::string seed_send_text(const SeedSendView& v, SeedMatch match, const std::string& who, bool too_old) {
    if (match == SeedMatch::NoSeeds) return {};
    if (match == SeedMatch::Same) return who + " has your seed.";
    const std::string left = seed_time_left(v.seconds_left);
    if (v.can) {
        switch (v.doing) {
            case SeedDoing::Checking: return who + " is getting it.";
            case SeedDoing::Getting:
                return v.sending ? who + " is getting it: " + std::to_string(v.percent) + "%" + (left.empty() ? "" : ", " + left + " left") : who + " was getting it (" + std::to_string(v.percent) + "%); the link is down.";
            case SeedDoing::Arrived:
            case SeedDoing::Installing: return who + " has it and is putting it in.";
            case SeedDoing::WaitGame: return who + " has it and must close RE7 to finish.";
            case SeedDoing::Installed: return who + " has put it in.";
            case SeedDoing::Cancelled: return who + " cancelled it.";
            case SeedDoing::Failed: return who + ": it did not work. They can press the button again.";
            case SeedDoing::Stopped: return who + ": stopped by you. They can ask again.";
            default: return who + " was asked and has not answered yet.";
        }
    }
    return too_old ? who + "'s launcher is too old to get the seed from you: they need to update it (Check now), or add the same ZIP themselves." : who + " is being asked...";
}

}  // namespace re7mp
