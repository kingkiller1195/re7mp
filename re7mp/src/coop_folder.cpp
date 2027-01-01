#include "coop_folder.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>

#include "json_mini.hpp"
#include "packet.hpp"  // crc32
#include "save_sync.hpp"

namespace fs = std::filesystem;

namespace re7mp {
namespace {

constexpr const char* kReady = "re7mp_ready.txt";
constexpr const char* kTmp = ".re7mp_tmp";

// data00-1.bin ... data00-92.bin: options, unlocks and the DLCs' files
bool is_system_file(const std::string& n) {
    if (n.size() < 12 || n.compare(0, 7, "data00-") != 0 || n.compare(n.size() - 4, 4, ".bin") != 0) return false;
    return std::all_of(n.begin() + 7, n.end() - 4, [](unsigned char c) { return std::isdigit(c) != 0; });
}
int row_slot(const std::string& n) { return n == slot_filename(0) ? 0 : parse_slot(n); }  // -1: not a save

bool read_all(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return !f.bad();
}

// Copies under another name, reads it back, then gives it its real name: a copy that was cut short never looks like a save.
bool copy_checked(const fs::path& from, const fs::path& to, std::string& why) {
    const std::string name = from.filename().u8string();
    std::string data, back;
    if (!read_all(from, data)) { why = name + " could not be read"; return false; }
    fs::path tmp = to;
    tmp += kTmp;
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f.write(data.data(), static_cast<std::streamsize>(data.size()));
        f.close();
        if (!f) { why = name + " could not be copied (is the disk full?)"; return false; }
    }
    std::error_code ec;
    if (!read_all(tmp, back) || back != data) {
        fs::remove(tmp, ec);
        why = "the copy of " + name + " is not the same as the original";
        return false;
    }
    const auto when = fs::last_write_time(from, ec);
    if (!ec) fs::last_write_time(tmp, when, ec);
    fs::rename(tmp, to, ec);
    if (ec) { why = "the copy of " + name + " could not be given its name"; return false; }
    return true;
}

}  // namespace

fs::path coop_dir_for(const fs::path& save_dir) {
    if (account_of_save_dir(save_dir) == 0) return {};
    fs::path d = save_dir;
    if (d.filename().empty()) d = d.parent_path();  // "...\\win64_save\\"
    return d.parent_path() / "win64_save_coop";
}

bool coop_dir_ready(const fs::path& coop_dir) {
    std::error_code ec;
    return !coop_dir.empty() && fs::is_regular_file(coop_dir / kReady, ec);
}

std::vector<SaveRow> save_rows(const fs::path& dir) {
    std::vector<SaveRow> out;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        SaveRow r;
        r.file = it->path().filename().u8string();
        r.slot = row_slot(r.file);
        std::error_code e2;
        if (r.slot < 0 || !it->is_regular_file(e2)) continue;
        r.when = fs::last_write_time(it->path(), e2);
        out.push_back(std::move(r));
    }
    std::sort(out.begin(), out.end(), [](const SaveRow& a, const SaveRow& b) { return a.slot < b.slot; });
    return out;
}

int manual_saves(const fs::path& dir) {
    const auto rows = save_rows(dir);
    return static_cast<int>(std::count_if(rows.begin(), rows.end(), [](const SaveRow& r) { return r.slot > 0; }));
}
int room_for_saves(const fs::path& dir) { return std::max(0, kMaxSlot - manual_saves(dir)); }
std::vector<std::string> saves_past_limit(const fs::path& dir) {
    std::vector<std::string> out;
    for (const auto& r : save_rows(dir)) if (r.slot > kMaxSlot) out.push_back(r.file);
    return out;
}

CopyOutcome prepare_coop_dir(const fs::path& save_dir, const std::vector<std::string>& ticked) {
    const fs::path co = coop_dir_for(save_dir);
    if (co.empty()) { CopyOutcome r; r.why = "this is not a Steam save folder of RE7"; return r; }
    return prepare_saves_dir(save_dir, co, ticked);
}

CopyOutcome prepare_saves_dir(const fs::path& save_dir, const fs::path& co, const std::vector<std::string>& ticked) {
    CopyOutcome r;
    std::error_code ec;
    fs::create_directories(co, ec);
    if (!fs::is_directory(co, ec)) { r.why = "the folder for the co-op saves could not be made"; return r; }
    std::vector<std::pair<fs::path, std::string>> todo;  // from, and the name it gets
    std::vector<fs::path> high;                          // (13.181) saves numbered above 15
    std::set<int> taken;
    int in_all = 0;
    for (const auto& s : save_rows(co)) if (s.slot > 0) taken.insert(s.slot), ++in_all;
    for (fs::directory_iterator it(save_dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string n = it->path().filename().u8string();
        const int slot = row_slot(n);
        if (!is_system_file(n) && (slot < 0 || std::find(ticked.begin(), ticked.end(), n) == ticked.end())) continue;
        if (slot > kMaxSlot) { high.push_back(it->path()); continue; }
        if (slot > 0 && !taken.insert(slot).second) continue;  // a co-op save that is there stays
        if (slot > 0) ++in_all;
        todo.push_back({it->path(), n});
    }
    if (ec) { r.why = "the save folder could not be listed"; return r; }
    std::sort(high.begin(), high.end());
    for (const auto& p : high) {
        int to = 1;
        while (taken.count(to)) ++to;
        taken.insert(to), ++in_all;
        todo.push_back({p, slot_filename(to)});
    }
    if (in_all > kMaxSlot) {  // (13.181) before anything is copied
        r.why = "RE7 shows at most " + std::to_string(kMaxSlot) + " saves, and this would make " + std::to_string(in_all) + ": tick " + std::to_string(in_all - kMaxSlot) + " fewer";
        return r;
    }
    for (const auto& [p, name] : todo) {
        const fs::path to = co / name;
        fs::path left = to;
        left += kTmp;
        fs::remove(left, ec);
        if (fs::exists(to, ec)) continue;  // a co-op file that is there stays
        if (!copy_checked(p, to, r.why)) return r;
    }
    std::ofstream f(co / kReady, std::ios::trunc);
    f << "RE7 co-op saves of Molded Together. Your single-player saves are in the folder win64_save beside this one and are never changed by co-op.\n";
    f.close();
    if (!f) { r.why = "the folder for the co-op saves could not be written"; return r; }
    r.ok = true;
    return r;
}

CopyOutcome copy_to_coop(const fs::path& save_dir, int slot) {
    CopyOutcome r;
    const fs::path co = coop_dir_for(save_dir), from = save_dir / slot_filename(slot);
    std::error_code ec;
    if (co.empty() || !fs::is_directory(co, ec)) { r.why = "there is no folder for co-op saves yet"; return r; }
    if (slot < 1 || !fs::is_regular_file(from, ec)) { r.why = "that save is not there any more"; return r; }
    auto is_free = [&](int n) { std::error_code e; return !fs::exists(co / slot_filename(n), e); };
    if (room_for_saves(co) == 0) {  // (13.181) counted, not only looked for a free number: files put in by hand count too
        r.why = "there are " + std::to_string(manual_saves(co)) + " co-op saves already, and RE7 shows at most " + std::to_string(kMaxSlot) + ": delete one in the game first";
        return r;
    }
    int to = slot <= kMaxSlot && is_free(slot) ? slot : -1;
    for (int n = 1; to < 0 && n <= kMaxSlot; ++n) if (is_free(n)) to = n;
    if (to < 0) { r.why = "all " + std::to_string(kMaxSlot) + " co-op slots are taken: delete one in the game first"; return r; }
    if (!copy_checked(from, co / slot_filename(to), r.why)) return r;
    r.ok = true;
    r.placed = to;
    return r;
}

fs::path keep_before_delete(const fs::path& coop_dir, int slot, const fs::path& into, std::string& why) {
    std::error_code ec;
    if (coop_dir.filename().u8string().rfind("win64_save_coop", 0) != 0) return why = "this is not the co-op folder", fs::path();
    const auto rows = save_rows(coop_dir);
    const auto it = std::find_if(rows.begin(), rows.end(), [&](const SaveRow& r) { return r.slot == slot; });
    if (it == rows.end()) return why = "it is not there any more", fs::path();
    const auto read = [](const fs::path& p, std::string& out) {
        std::ifstream f(p, std::ios::binary);
        if (!f) return false;
        out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        return !f.bad();
    };
    std::string a, b;
    if (!read(coop_dir / it->file, a)) return why = "it could not be read", fs::path();
    fs::create_directories(into, ec);
    const fs::path to = into / it->file;
    if (fs::exists(to, ec)) return why = "a copy of that name is there already", fs::path();
    fs::copy_file(coop_dir / it->file, to, ec);
    if (ec || !read(to, b) || a != b) {
        std::error_code e2;
        fs::remove(to, e2);
        return why = "no copy of it could be kept", fs::path();
    }
    fs::last_write_time(to, it->when, ec);
    return to;
}

std::vector<std::string> saves_steam_misses(const fs::path& coop_dir) {
    std::string list;
    read_all(coop_dir.parent_path().parent_path() / "remotecache.vdf", list);  // none: everything is missing
    std::vector<std::string> out;
    std::error_code ec;
    for (fs::directory_iterator it(coop_dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string n = it->path().filename().u8string();
        if (!is_system_file(n) && row_slot(n) < 0) continue;
        if (row_slot(n) > kMaxSlot) continue;  // (13.181) RE7 would never show it: see saves_past_limit
        if (list.find("\"" + coop_dir.filename().u8string() + "/" + n + "\"") == std::string::npos) out.push_back(n);
    }
    return out;
}

fs::path coop_notes_file(const fs::path& data_dir, const fs::path& coop_dir) {
    return data_dir / ("re7mp_coop_folder_" + std::to_string(account_of_save_dir(coop_dir.parent_path() / "win64_save")) + ".json");
}

int carry_partners(const CoopManifest& older, const fs::path& coop_dir, CoopManifest& notes) {
    int added = 0;
    for (const auto& r : save_rows(coop_dir)) {
        CoopEntry mine;
        for (const auto& e : notes.entries()) if (e.slot == r.slot) mine = e;
        if (!mine.partner.empty()) continue;
        std::error_code ec;
        const uint64_t size = fs::file_size(coop_dir / r.file, ec);
        std::string data;
        for (const auto& o : older.entries()) {
            const std::string& who = o.partner.empty() ? o.from : o.partner;
            if (ec || who.empty() || o.size != size) continue;
            if (data.empty() && !read_all(coop_dir / r.file, data)) break;
            if (crc32(data.data(), data.size()) != o.crc) continue;
            mine = o;
            mine.slot = r.slot;
            mine.partner = who;
            mine.role = "with";
            notes.upsert(mine);
            ++added;
            break;
        }
    }
    return added;
}

std::vector<int> strayed_saves(const CoopManifest& older, const fs::path& save_dir, const fs::path& coop_dir) {
    std::vector<int> out;
    std::error_code ec;
    std::vector<std::pair<uint64_t, uint32_t>> there;
    for (const auto& r : save_rows(coop_dir)) {
        std::string data;
        if (r.slot > 0 && read_all(coop_dir / r.file, data)) there.push_back({data.size(), crc32(data.data(), data.size())});
    }
    for (const auto& r : save_rows(save_dir)) {
        if (r.slot < 1) continue;  // (the autosave has no place of its own to go to)
        for (const auto& e : older.entries()) {
            if (e.slot != r.slot || (e.partner.empty() && e.from.empty()) || e.size != fs::file_size(save_dir / r.file, ec) || ec) continue;
            std::string data;
            if (!read_all(save_dir / r.file, data) || crc32(data.data(), data.size()) != e.crc) continue;
            if (std::find(there.begin(), there.end(), std::make_pair(static_cast<uint64_t>(e.size), e.crc)) == there.end()) out.push_back(r.slot);
            break;
        }
    }
    return out;
}

SavedInfo read_saved_info(const fs::path& file) {
    SavedInfo i;
    std::error_code ec;
    i.at = fs::last_write_time(file, ec);
    std::ifstream f(file, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    mini::Value v;
    if (ec || !mini::parse(ss.str(), v) || v.type != mini::Value::Type::Obj) return i;
    const auto *b = v.get("bal"), *r = v.get("run"), *d = v.get("diff"), *s = v.get("seed");
    // (13.138) the seed counts by itself: saved with nobody connected, the balancing is not known, the seed is. "none", or digits;16 hex digits
    if (s && s->str.size() <= 40 && (s->str == "none" || (s->str.find(';') != std::string::npos && s->str.find_first_not_of("0123456789abcdefABCDEF;") == std::string::npos))) i.seed = s->str, i.have = true;
    if (!b || b->str.empty() || b->str.size() > 60 || (r && r->str.size() > 600)) return i;  // (an older script says only that it saved)
    i.balance = b->str;
    i.run = r ? r->str : "";
    i.difficulty = d && d->num >= 0 && d->num <= 2 ? static_cast<int>(d->num) : -1;
    i.have = true;
    return i;
}
// (13.117) the cast: the release's compiler (zig, libc++) counts file times in 128 bits, for which there is no to_string: "ambiguous", the release build failed. 64 bits hold the value.
std::string save_stamp(const SaveRow& row) { return std::to_string(static_cast<long long>(row.when.time_since_epoch().count())); }
bool note_saved_info(const SavedInfo& info, const std::vector<SaveRow>& rows, CoopManifest& notes) {
    if (!info.have) return false;
    bool any = false;
    for (const auto& r : rows) {
        const auto apart = r.when > info.at ? r.when - info.at : info.at - r.when;
        if (apart > std::chrono::seconds(kSavedWithinS)) continue;
        for (const auto& e : notes.entries()) {
            if (e.slot != r.slot || e.stamp == save_stamp(r)) continue;
            CoopEntry n = e;
            n.balance = info.balance, n.run = info.run, n.seed = info.seed, n.difficulty = info.difficulty, n.stamp = save_stamp(r);
            notes.upsert(n);
            any = true;
            break;  // (upsert changed the list)
        }
    }
    return any;
}
const CoopEntry* tracked(const CoopManifest& notes, const SaveRow& row) {
    for (const auto& e : notes.entries()) if (e.slot == row.slot && !e.stamp.empty() && e.stamp == save_stamp(row)) return &e;
    return nullptr;
}
std::string played_on(const CoopEntry* e) {
    if (e == nullptr || e->balance.empty()) return "";
    static const char* const names[] = {"Easy", "Normal", "Madhouse"};
    return (e->balance == "Off" ? std::string("No balancing") : e->balance) + (e->difficulty >= 0 && e->difficulty <= 2 ? std::string(", ") + names[e->difficulty] : "");
}
std::string seed_of_save(const CoopEntry* e) {
    if (e == nullptr || e->seed.empty() || e->seed == "none") return "";
    const std::string n = e->seed.substr(0, e->seed.find(';'));
    return n.empty() ? "BioRand" : "BioRand seed " + n;
}

bool write_coop_labels(const fs::path& data_dir, const fs::path& coop_dir, const CoopManifest& notes) {
    const auto file_now = fs::file_time_type::clock::now();
    const auto now = std::chrono::system_clock::now();
    std::string out = "{\"rows\":[";
    bool first = true;
    for (const auto& r : save_rows(coop_dir)) {
        const std::time_t t = std::chrono::system_clock::to_time_t(now + std::chrono::duration_cast<std::chrono::system_clock::duration>(r.when - file_now));
        char when[32] = "";
        if (const std::tm* l = std::localtime(&t)) std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", l);
        std::string who;
        for (const auto& e : notes.entries()) if (e.slot == r.slot) who = e.partner;
        const auto clean = [](const std::string& t) {  // the game reads <...> as a text tag, and a quote or a backslash would break the JSON
            std::string safe;
            for (unsigned char c : t) if (c >= 32 && c != '<' && c != '>' && c != '"' && c != '\\') safe += static_cast<char>(c);
            return safe;
        };
        const std::string safe = clean(who);
        const CoopEntry* on = tracked(notes, r);  // (13.114)
        out += std::string(first ? "" : ",") + "{\"slot\":" + std::to_string(r.slot) + ",\"with\":\"" + safe + "\",\"time\":\"" + when + "\"" +
               (on && !on->seed.empty() ? ",\"seed\":\"" + clean(on->seed) + "\"" : std::string()) +  // (13.138)
               (on && !on->balance.empty() ? ",\"on\":\"" + clean(played_on(on)) + "\",\"bal\":\"" + clean(on->balance == "Off" ? "No balancing" : on->balance) + "\",\"run\":\"" + clean(on->run) + "\"" : std::string()) + "}";
        first = false;
    }
    out += "]}\n";
    std::error_code ec;
    const fs::path tmp = data_dir / "re7mp_coop_labels.tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f << out;
        f.close();
        if (!f) return false;
    }
    fs::rename(tmp, data_dir / "re7mp_coop_labels.json", ec);
    return !ec;
}

bool write_saveset_flag(const fs::path& data_dir, bool coop, int64_t unix_seconds) {
    std::error_code ec;
    fs::create_directories(data_dir, ec);
    const fs::path tmp = data_dir / "re7mp_saveset.tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f << "{\"coop\":" << (coop ? "true" : "false") << ",\"time\":" << unix_seconds << "}\n";
        f.close();
        if (!f) return false;
    }
    fs::rename(tmp, data_dir / "re7mp_saveset.json", ec);  // fails while the script reads it; the next one is 5 s away
    return !ec;
}

int save_folder_answer(const std::string& json) {
    mini::Value v;
    if (!mini::parse(json, v) || v.type != mini::Value::Type::Obj) return -1;
    const mini::Value *coop = v.get("coop"), *waiting = v.get("waiting");
    if (waiting && waiting->type == mini::Value::Type::Bool && waiting->b) return -1;
    if (!coop || coop->type != mini::Value::Type::Bool) return -1;
    return coop->b ? 1 : 0;
}

}  // namespace re7mp
