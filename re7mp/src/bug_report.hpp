#pragma once
// (12.118) BUG REPORTS from the launcher: one zip per player with the note and the files the developer asks for, so nobody has to find
// reframework\data\re7mp by hand. The player who files it writes a note; their launcher tells the other player's launcher (kMsgBug, exe to exe,
// a short message: the report's id and the start of the note), and that launcher makes its own zip with the same id, so the two can be matched.
// The zips are "stored" (not compressed): the format is simple enough to write here without a library, and every unzip tool reads it.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "progress_bar.hpp"  // (13.66)
#include "report_clean.hpp"

namespace re7mp {

constexpr uint16_t kMsgBug = 65003;
constexpr uint16_t kBugSlot = 0xFFFF;  // (12.119) a FileBegin with this slot is a bug report's file, not a save

inline uint32_t crc32_of(const std::string& data) {
    static uint32_t table[256];
    static bool made = false;
    if (!made) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        made = true;
    }
    uint32_t c = 0xFFFFFFFFu;
    for (unsigned char b : data) c = table[(c ^ b) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

// Writes a zip with the entries stored as they are. Names must be plain (no folders). Returns false if the file could not be written.
inline bool write_stored_zip(const std::filesystem::path& out, const std::vector<std::pair<std::string, std::string>>& entries) {
    std::string zip, central;
    auto u16 = [](std::string& s, uint16_t v) { s.push_back(static_cast<char>(v & 0xFF)); s.push_back(static_cast<char>(v >> 8)); };
    auto u32 = [&](std::string& s, uint32_t v) { u16(s, static_cast<uint16_t>(v & 0xFFFF)); u16(s, static_cast<uint16_t>(v >> 16)); };
    uint16_t count = 0;
    for (const auto& e : entries) {
        if (e.second.size() > 0x7FFFFFFFu || zip.size() > 0x7FFFFFFFu) return false;
        const uint32_t crc = crc32_of(e.second);
        const uint32_t size = static_cast<uint32_t>(e.second.size());
        const uint32_t offset = static_cast<uint32_t>(zip.size());
        u32(zip, 0x04034b50u); u16(zip, 20); u16(zip, 0x0800); u16(zip, 0); u16(zip, 0); u16(zip, 0x21);  // UTF-8 names, stored, 1980-01-01
        u32(zip, crc); u32(zip, size); u32(zip, size); u16(zip, static_cast<uint16_t>(e.first.size())); u16(zip, 0);
        zip += e.first;
        zip += e.second;
        u32(central, 0x02014b50u); u16(central, 20); u16(central, 20); u16(central, 0x0800); u16(central, 0); u16(central, 0); u16(central, 0x21);
        u32(central, crc); u32(central, size); u32(central, size); u16(central, static_cast<uint16_t>(e.first.size()));
        u16(central, 0); u16(central, 0); u16(central, 0); u16(central, 0); u32(central, 0); u32(central, offset);
        central += e.first;
        ++count;
    }
    const uint32_t cd_at = static_cast<uint32_t>(zip.size());
    zip += central;
    u32(zip, 0x06054b50u); u16(zip, 0); u16(zip, 0); u16(zip, count); u16(zip, count);
    u32(zip, static_cast<uint32_t>(central.size())); u32(zip, cd_at); u16(zip, 0);
    std::ofstream f(out, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(zip.data(), static_cast<std::streamsize>(zip.size()));
    return static_cast<bool>(f);
}

// The note on one line, cut to fit a message ("bug|1|<id>|<note>"), never in the middle of a UTF-8 character.
inline std::string bug_message(const std::string& id, const std::string& note, size_t max_bytes) {
    std::string flat;
    for (char ch : note) {
        const auto c = static_cast<unsigned char>(ch);
        if (c == '\r') continue;
        if (c == '\n' || c == '\t') { if (!flat.empty() && flat.back() != ' ') flat += " / "; continue; }
        if (c < 0x20 || c == 0x7F) continue;
        flat.push_back(ch);
    }
    std::string msg = "bug|1|" + id + "|";
    size_t room = max_bytes > msg.size() ? max_bytes - msg.size() : 0;
    if (flat.size() > room) {
        size_t cut = room >= 3 ? room - 3 : 0;
        while (cut > 0 && (static_cast<unsigned char>(flat[cut]) & 0xC0) == 0x80) --cut;
        flat = flat.substr(0, cut) + "...";
    }
    return msg + flat;
}

inline bool parse_bug_message(const std::string& s, std::string& id, std::string& note) {
    static const char kHead[] = "bug|1|";
    const size_t hn = sizeof(kHead) - 1;
    if (s.size() <= hn || s.compare(0, hn, kHead) != 0) return false;
    const size_t bar = s.find('|', hn);
    if (bar == std::string::npos || bar == hn || bar - hn > 32) return false;
    id = s.substr(hn, bar - hn);
    for (char c : id) if (!((c >= '0' && c <= '9') || c == '-')) return false;
    note = s.substr(bar + 1);
    return true;
}

// ---- (13.66, the owner: "maybe put a progress bar for the bug report files getting sent") HOW FAR THE FILES OF A REPORT ARE, on either side. The launcher that sends them says first how many
// there are and how big, and at the end how many went ("bugfiles|1|<id>|<files>|<bytes>", "bugend|1|<id>|<files sent>", kMsgBug as well: a launcher from before 13.66 reads neither and ignores
// them). From such a launcher nothing says how much is coming: then files and bytes are counted, not guessed, and it is over when nothing more came for kQuietMs.
inline std::string bug_files_message(const std::string& id, int files, uint64_t bytes) { return "bugfiles|1|" + id + "|" + std::to_string(files) + "|" + std::to_string(bytes); }
inline std::string bug_end_message(const std::string& id, int sent) { return "bugend|1|" + id + "|" + std::to_string(sent); }
// Reads either; `end` tells which. False = neither.
inline bool parse_bug_count(const std::string& s, bool& end, std::string& id, int& files, uint64_t& bytes) {
    end = s.compare(0, 9, "bugend|1|") == 0;
    if (!end && s.compare(0, 11, "bugfiles|1|") != 0) return false;
    std::vector<std::string> f;
    for (size_t at = end ? 9 : 11; at <= s.size() && f.size() < 4;) {
        const size_t bar = std::min(s.find('|', at), s.size());
        f.push_back(s.substr(at, bar - at));
        at = bar + 1;
    }
    if (f.size() != (end ? 2u : 3u) || f[0].empty() || f[0].size() > 32) return false;
    for (char c : f[0]) if (!((c >= '0' && c <= '9') || c == '-')) return false;
    for (size_t i = 1; i < f.size(); ++i)
        if (f[i].empty() || f[i].size() > 12 || f[i].find_first_not_of("0123456789") != std::string::npos) return false;
    id = f[0];
    files = static_cast<int>(std::min(999LL, std::stoll(f[1])));
    bytes = end ? 0 : static_cast<uint64_t>(std::stoll(f[2]));
    return true;
}

struct BugView {
    enum State { None, Waiting, Moving, Done, Failed } state = None;
    uint64_t done = 0, total = 0;  // bytes; total 0 = not known
    int file = 0, files = 0;       // finished files; files 0 = not known
    int missing = 0;               // files that did not come (or go)
    bool link_down = false;
    std::string why;               // Failed
};
class BugProgress {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr int kAnswerMs = 45000, kGoneMs = 90000, kQuietMs = 10000;
    void ask(const std::string& id, Clock::time_point now) {  // a report was filed here and the other launcher is asked
        v_ = BugView{};
        v_.state = BugView::Waiting;
        id_ = id;
        heard_ = now;
        finished_ = part_ = 0;
    }
    void begin(const std::string& id, int files, uint64_t bytes, Clock::time_point now) {  // how much it is
        if (id_.empty() || id != id_ || v_.state == BugView::None || v_.state == BugView::Done) return;  // (only for the report that was asked for: anybody could make this window open folders)
        if (v_.state == BugView::Failed) ask(id, now);  // they answer after all
        v_.state = BugView::Moving;
        v_.files = files;
        v_.total = bytes;
        heard_ = now;
    }
    void part(uint64_t of_this_file, Clock::time_point now) {  // so much of the file that is under way
        if (v_.state == BugView::None) return;
        v_.state = BugView::Moving;
        v_.why.clear();
        part_ = of_this_file;
        heard_ = now;
    }
    void file_over(uint64_t size, bool ok, Clock::time_point now) {
        if (v_.state == BugView::None) return;
        finished_ += size;
        part_ = 0;
        if (ok) ++v_.file; else ++v_.missing;
        heard_ = now;
        if (v_.files && v_.file + v_.missing >= v_.files) finish();
    }
    void ended() {  // the sender said so
        if (v_.state != BugView::Moving && v_.state != BugView::Waiting) return;
        if (v_.files) v_.missing = std::max(v_.missing, v_.files - v_.file);
        finish();
    }
    void tick(Clock::time_point now, bool link_up) {
        if (v_.state != BugView::Waiting && v_.state != BugView::Moving) return;
        v_.link_down = !link_up;
        const auto quiet = std::chrono::duration_cast<std::chrono::milliseconds>(now - heard_).count();
        if (!link_up && quiet > kGoneMs) fail("the other player is gone");
        else if (link_up && v_.state == BugView::Waiting && quiet > kAnswerMs) fail("their launcher did not answer (it may be an old one)");
        else if (link_up && v_.state == BugView::Moving && !v_.files && part_ == 0 && v_.file > 0 && quiet > kQuietMs) finish();
        else if (link_up && v_.state == BugView::Moving && quiet > 200000) fail("nothing more came");  // (the sender gives up after 180 s without progress)
    }
    void clear() { v_ = BugView{}; }
    const std::string& id() const { return id_; }
    BugView view() const {
        BugView v = v_;
        v.done = finished_ + part_;
        if (v.total) v.done = std::min(v.done, v.total);
        return v;
    }

private:
    void finish() {
        if (v_.file == 0) fail(v_.missing ? "none of the files arrived whole" : "there were no files");
        else v_.state = BugView::Done;
    }
    void fail(const std::string& why) {
        v_.state = BugView::Failed;
        v_.why = why;
    }
    BugView v_;
    std::string id_;
    uint64_t finished_ = 0, part_ = 0;
    Clock::time_point heard_{};
};
// What the window goes by. When the link was stopped (Stop, a kick) the engine's last word stays "on its way" for ever: then it is over. `asked`: a report waits for the others' files.
inline BugView bug_view_now(BugView v, bool running, bool asked) {
    if (running || (v.state != BugView::Waiting && v.state != BugView::Moving && !(asked && v.state == BugView::None))) return v;
    v.state = BugView::Failed;
    v.why = "the connection was stopped before they were all across";
    return v;
}
// The words for the bar. `sending`: this launcher sends its files to `who`; else it gets theirs.
inline BarView bug_bar(const BugView& v, bool sending, const std::string& who) {
    const std::string what = sending ? "Sending your files to " + who : "Getting " + who + "'s files";
    switch (v.state) {
        case BugView::None: return {};
        case BugView::Waiting: return bar_moving(v.link_down ? "Waiting for " + who + " to be back..." : "Asking " + who + "'s launcher for their files...");
        case BugView::Moving: {
            if (v.link_down) return BarView{true, v.total ? static_cast<int>(v.done * 100 / v.total) : -1, what + ": the link is down, it goes on by itself"};
            BarView b = bar_of(what, v.done, v.total);
            if (!v.total) b.text = what + ": file " + std::to_string(v.file + 1) + ", " + bar_size(v.done) + " so far";
            return b;
        }
        case BugView::Done:
            if (sending) return bar_text("Done: your files were sent to " + who + (v.missing ? " (" + std::to_string(v.missing) + " did not go)" : "") + ".");
            return bar_text(v.missing ? "Done, but " + std::to_string(v.missing) + " of their files did not arrive. Send the report on now." : "Done: the report is ready to send on.");
        case BugView::Failed: return bar_text(sending ? "Your files did not reach " + who + ": " + v.why + "." : "ONLY YOUR OWN FILES: " + v.why + ".");
    }
    return {};
}

inline std::string bug_report_id() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y%m%d-%H%M%S", &tm);
    return buf;
}

inline std::string read_file_text(const std::filesystem::path& p, size_t max_bytes = 32u << 20) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return {};
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (s.size() > max_bytes) s.resize(max_bytes);
    return s;
}

// (13.15, 21 Dec, the owner: "re2frameworklog should be included in future bug reports from both players since they can detect crashes and deeper issues") REFramework's log, short enough to
// send across (a two-hour log is 2 MB): its start (versions, the game's build, what was hooked) and its end (what happened last). The reports are posted on a public Discord, so the Windows user name
// in the paths ("C:\Users\<name>\") is taken out.
inline std::string framework_log_for_report(const std::string& log, size_t head = 64u << 10, size_t tail = 960u << 10) {
    std::string s;
    if (log.size() <= head + tail) s = log;
    else s = log.substr(0, head) + "\r\n[... " + std::to_string((log.size() - head - tail) / 1024) + " KB left out by the launcher ...]\r\n" + log.substr(log.size() - tail);
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        static const char kUsers[] = "\\users\\";
        size_t k = 0;
        while (k < 7 && i + k < s.size()) {
            char ch = s[i + k];
            if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch + 32);
            if (ch == '/') ch = '\\';
            if (ch != kUsers[k]) break;
            ++k;
        }
        if (k < 7) { out.push_back(s[i++]); continue; }
        out.append(s, i, 7);
        i += 7;
        out += "(name)";
        while (i < s.size() && s[i] != '\\' && s[i] != '/' && s[i] != '\r' && s[i] != '\n' && s[i] != '"') ++i;
    }
    return out;
}

// (13.49, 22 Dec, the owner: "I want you to build a report a bug feature for re8 ...") THE RESIDENT EVIL 8 REPORT, from the folder with re8.exe; nothing is asked of the other player.
// (13.98, 25 Dec, the owner gave the text a player reads and what goes in: kRe8ReportNotice) the note, re2_framework_log.txt, reframework\data\coopnet_status.txt and, after a crash, reframework_crash.dmp.
// The files go in AS THEY ARE, with names, Steam IDs and the folder path in them: the notice says so before anything is made, and the zip stays on this computer until the player sends it.
// The note's end lists each file with its time, or that it was not there. Empty, with `why` in plain words, when there is no log to send.
constexpr const char* kFrameworkLogName = "re2_framework_log.txt";
constexpr const char* kCoopNetStatusName = "coopnet_status.txt";
constexpr const char* kCrashDumpName = "reframework_crash.dmp";
constexpr const char* kRe8ReportNotice =
    "If the game crashes, please send reframework_crash.dmp from the game folder before you start it again.\r\n\r\n"
    "Back up your saves first, as with every test build. Send re2_framework_log.txt and reframework\\data\\coopnet_status.txt with any report. They show the players' Steam names and "
    "SteamIDs, and your game folder's full path (which can include your Windows user name).\r\n\r\n"
    "This report puts these files into one zip for you.";
constexpr uintmax_t kRe8FileMax = 64u << 20;  // a bigger file is named in the note, not put in
inline std::vector<std::pair<std::string, std::string>> re8_bug_files(const std::filesystem::path& game_dir, const std::string& note_text, std::string& why) {
    why.clear();
    std::error_code ec;
    if (game_dir.empty() || !std::filesystem::exists(game_dir / "re8.exe", ec)) {
        why = "the Resident Evil 8 folder is not known (the folder with re8.exe)";
        return {};
    }
    std::vector<std::pair<std::string, std::string>> out = {{"note.txt", ""}};
    std::string list = "\r\nFiles in this report:\r\n";
    const std::pair<const char*, std::filesystem::path> want[] = {{kFrameworkLogName, game_dir / kFrameworkLogName},
                                                                  {kCoopNetStatusName, game_dir / "reframework" / "data" / kCoopNetStatusName},
                                                                  {kCrashDumpName, game_dir / kCrashDumpName}};
    for (const auto& [name, path] : want) {
        std::error_code e1;
        const uintmax_t size = std::filesystem::file_size(path, e1);
        if (e1 || size == 0) {
            if (name == kFrameworkLogName) {
                why = std::string("there is no ") + kFrameworkLogName + " in the Resident Evil 8 folder yet (REFramework writes it when the game starts with the mod)";
                return {};
            }
            list += std::string("  ") + name + (name == kCrashDumpName ? ": none (no crash was written down)\r\n" : ": not there\r\n");
            continue;
        }
        if (size > kRe8FileMax) {
            list += std::string("  ") + name + ": too big for this report (" + std::to_string(size >> 20) + " MB), please send it by itself\r\n";
            continue;
        }
        std::string body;
        {
            std::ifstream f(path, std::ios::binary);
            if (f) body.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        std::error_code e2;
        const auto age = std::filesystem::file_time_type::clock::now() - std::filesystem::last_write_time(path, e2);
        const long long min = e2 ? -1 : std::chrono::duration_cast<std::chrono::minutes>(age).count();
        list += std::string("  ") + name + ": " + std::to_string(body.size() / 1024) + " KB" +
                (min < 0 ? std::string() : min < 120 ? ", written " + std::to_string(min) + " minutes ago" : ", written " + std::to_string(min / 60) + " hours ago") + "\r\n";
        out.emplace_back(name, std::move(body));
    }
    out[0].second = note_text + list;
    return out;
}

}  // namespace re7mp
