// (13.55, 23 Dec) BioRand seeds: see biorand_seed.hpp and docs/BIORAND.md.
#include "biorand_seed.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>

#include <map>
#include <mutex>

#include "json_mini.hpp"
#include "lobby.hpp"  // lobby_parse_u64
#include "seed_share.hpp"  // (13.66) Sha256Stream
#include "zip_extract.hpp"

#ifdef _WIN32  // (13.60) for FolderLock, move_new and flush_file below, nothing else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace re7mp {

namespace {

constexpr uint64_t kMaxOneFile = 1024ull * 1024 * 1024;   // no seed is near this; a broken or hostile ZIP is stopped
constexpr uint64_t kMaxAll = 1536ull * 1024 * 1024;
constexpr size_t kMaxEntries = 4096;                       // (13.60) ... and one with a hundred thousand names
constexpr char kPart[] = ".re7mp-part";                    // a file on its way in
constexpr char kAside[] = ".re7mp-old";                    // (13.60) a script or settings file of a seed that somebody changed, kept when the seed is taken out
constexpr char kPakHead[] = "re_chunk_000.pak.patch_";
constexpr char kEntryScript[] = "reframework/autorun/BioRand7.lua";
constexpr char kModules[] = "reframework/autorun/BioRand7";
constexpr char kDataDir[] = "reframework/data/BioRand7";
constexpr char kConfig[] = "reframework/data/BioRand7/config.json";

// ------------------------------------------------------------------ SHA-256 (FIPS 180-4)

struct Sha256 {
    std::array<uint32_t, 8> h{0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au, 0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    uint8_t buf[64] = {};
    size_t used = 0;
    uint64_t total = 0;

    static uint32_t rot(uint32_t v, int n) { return (v >> n) | (v << (32 - n)); }

    void block(const uint8_t* p) {
        static const uint32_t k[64] = {
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu,
            0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau,
            0x5cb0a9dcu, 0x76f988dau, 0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u, 0x27b70a85u,
            0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
            0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u, 0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu,
            0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (static_cast<uint32_t>(p[i * 4]) << 24) | (static_cast<uint32_t>(p[i * 4 + 1]) << 16) | (static_cast<uint32_t>(p[i * 4 + 2]) << 8) | p[i * 4 + 3];
        for (int i = 16; i < 64; ++i) {
            const uint32_t a = rot(w[i - 15], 7) ^ rot(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t b = rot(w[i - 2], 17) ^ rot(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + a + w[i - 7] + b;
        }
        std::array<uint32_t, 8> s = h;
        for (int i = 0; i < 64; ++i) {
            const uint32_t e = rot(s[4], 6) ^ rot(s[4], 11) ^ rot(s[4], 25);
            const uint32_t t1 = s[7] + e + ((s[4] & s[5]) ^ (~s[4] & s[6])) + k[i] + w[i];
            const uint32_t a = rot(s[0], 2) ^ rot(s[0], 13) ^ rot(s[0], 22);
            const uint32_t t2 = a + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
            s = {t1 + t2, s[0], s[1], s[2], s[3] + t1, s[4], s[5], s[6]};
        }
        for (size_t i = 0; i < 8; ++i) h[i] += s[i];
    }
    void add(const uint8_t* p, size_t n) {
        total += n;
        while (n > 0) {
            if (used == 0 && n >= 64) {
                block(p);
                p += 64;
                n -= 64;
                continue;
            }
            const size_t take = std::min(n, sizeof(buf) - used);
            std::memcpy(buf + used, p, take);
            used += take;
            p += take;
            n -= take;
            if (used == 64) {
                block(buf);
                used = 0;
            }
        }
    }
    std::string done() {
        const uint64_t bits = total * 8;
        const uint8_t one = 0x80, zero = 0;
        add(&one, 1);
        while (used != 56) add(&zero, 1);
        uint8_t len[8];
        for (int i = 0; i < 8; ++i) len[i] = static_cast<uint8_t>(bits >> (56 - 8 * i));
        add(len, 8);
        static const char hex[] = "0123456789abcdef";
        std::string out;
        for (uint32_t v : h)
            for (int i = 28; i >= 0; i -= 4) out += hex[(v >> i) & 15];
        return out;
    }
};

std::string sha_text(const std::string& s) { return sha256_hex(reinterpret_cast<const uint8_t*>(s.data()), s.size()); }

// ------------------------------------------------------------------ small helpers

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool starts(const std::string& s, const std::string& head) { return s.size() >= head.size() && s.compare(0, head.size(), head) == 0; }
bool ends(const std::string& s, const std::string& tail) { return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0; }

bool read_text(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return !f.bad();
}
// (13.60) On the disk, not only in Windows' memory: after a power cut a file could have its right size and nothing in it. Best effort.
void flush_file(const fs::path& p) {
#ifdef _WIN32
    const HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    FlushFileBuffers(h);
    CloseHandle(h);
#else
    (void)p;
#endif
}
// (13.60) Gives a file its name, and fails when that name is taken (fs::rename replaces what is there: a file that appeared after the check would have been lost).
bool move_new(const fs::path& from, const fs::path& to) {
#ifdef _WIN32
    return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code ec;
    fs::create_hard_link(from, to, ec);
    if (ec) return false;
    fs::remove(from, ec);
    return true;
#endif
}
// (13.60) One launcher at a time: a second copy that was opened while the first one was writing saw a "half-way" install and took its files out again. The lock is an open file in the
// RE7 folder that Windows deletes when its owner closes it, also after a crash.
class FolderLock {
public:
    explicit FolderLock(const fs::path& game_dir) {
#ifdef _WIN32
        h_ = CreateFileW((game_dir / "re7mp_biorand.lock").c_str(), GENERIC_WRITE | DELETE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        held_ = h_ != INVALID_HANDLE_VALUE;
        busy_ = !held_ && GetLastError() == ERROR_SHARING_VIOLATION;
#else
        (void)game_dir;
        held_ = true;
#endif
    }
    ~FolderLock() {
#ifdef _WIN32
        if (held_) CloseHandle(h_);
#endif
    }
    FolderLock(const FolderLock&) = delete;
    FolderLock& operator=(const FolderLock&) = delete;
    bool held() const { return held_; }
    std::string why() const {
        return busy_ ? "Another copy of this launcher is working on the seed right now. Nothing was changed; try again in a moment."
                     : "Nothing can be written into the RE7 folder. Nothing was changed.";
    }

private:
    void* h_ = nullptr;
    bool held_ = false, busy_ = false;
};
bool write_bytes(const fs::path& p, const uint8_t* data, size_t n) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    if (n > 0) f.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(n));
    f.flush();
    const bool ok = f.good();
    f.close();
    if (ok) flush_file(p);
    std::error_code ec;
    return ok && fs::file_size(p, ec) == n && !ec;
}
fs::path under(const fs::path& game_dir, const std::string& rel) { return game_dir / fs::u8path(rel); }

std::string join(const std::vector<std::string>& v, const char* sep) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : sep) + x;
    return s;
}

std::string quote(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += c;
        } else if (static_cast<unsigned char>(c) < 32) {
            char b[8];
            std::snprintf(b, sizeof(b), "\\u%04x", static_cast<unsigned>(static_cast<unsigned char>(c)));
            o += b;
        } else {
            o += c;
        }
    }
    return o + "\"";
}
std::string quote_list(const std::vector<std::string>& v) {
    std::string s = "[";
    for (const auto& x : v) s += (s.size() > 1 ? "," : "") + quote(x);
    return s + "]";
}

// The number in "re_chunk_000.pak.patch_NNN.pak", or -1.
int pak_number(const std::string& name) {
    const std::string l = lower(name), head = kPakHead;
    if (l.size() != head.size() + 7 || !starts(l, head) || !ends(l, ".pak")) return -1;
    int v = 0;
    for (size_t i = head.size(); i < head.size() + 3; ++i) {
        if (l[i] < '0' || l[i] > '9') return -1;
        v = v * 10 + (l[i] - '0');
    }
    return v;
}

bool plain_file_name(const std::string& s, const char* ext) {
    if (!ends(s, ext) || s.size() <= std::strlen(ext) || s.size() > 80) return false;
    for (char c : s)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-' && c != '.') return false;
    const std::string stem = lower(s.substr(0, s.find('.')));  // (13.60) "nul.lua" is a device for Windows, not a file
    for (const char* device : {"con", "prn", "aux", "nul"}) if (stem == device) return false;
    if (stem.size() == 4 && (starts(stem, "com") || starts(stem, "lpt")) && std::isdigit(static_cast<unsigned char>(stem[3]))) return false;
    return s[0] != '.';
}

// The only names that are ever put into the game folder.
bool wanted_name(const std::string& n) {
    if (pak_number(n) >= 0 || n == kEntryScript) return true;
    const std::string mods = std::string(kModules) + "/", data = std::string(kDataDir) + "/";
    if (starts(n, mods)) return plain_file_name(n.substr(mods.size()), ".lua");
    if (starts(n, data)) return plain_file_name(n.substr(data.size()), ".json");
    return false;
}

// (13.66) A PAK's head and its list of files, also of one that stays on the disk; `size` is the whole file's. The three questions below only need these bytes.
bool pak_front(const fs::path& p, std::vector<uint8_t>& d) {
    std::ifstream f(p, std::ios::binary);
    d.assign(16, 0);
    if (!f.read(reinterpret_cast<char*>(d.data()), 16)) return false;
    uint32_t n = 0;
    std::memcpy(&n, d.data() + 8, 4);
    std::error_code ec;
    const uint64_t size = fs::file_size(p, ec), want = 16 + static_cast<uint64_t>(n) * 48;
    if (ec || want > size || want > 256ull * 1024 * 1024) return true;  // (pak_whole says no)
    d.resize(static_cast<size_t>(want));
    f.read(reinterpret_cast<char*>(d.data() + 16), static_cast<std::streamsize>(want - 16));
    return static_cast<bool>(f);
}
// Is it a PAK of the kind the game takes (0x2513052 in re7.exe: "KPKA", version 4)?
bool is_pak(const std::vector<uint8_t>& d) { return d.size() >= 16 && std::memcmp(d.data(), "KPKA", 4) == 0 && d[4] == 4; }
// The keys of the files in a PAK (48 bytes a file after the 16 byte head, the key first). False when the table is packed in a way this does not read.
bool pak_keys(const std::vector<uint8_t>& d, std::set<uint64_t>& out) {
    if (!is_pak(d) || d[6] != 0 || d[7] != 0) return false;
    uint32_t n = 0;
    std::memcpy(&n, d.data() + 8, 4);
    if (16 + static_cast<uint64_t>(n) * 48 > d.size()) return false;
    for (uint32_t i = 0; i < n; ++i) {
        uint64_t k = 0;
        std::memcpy(&k, d.data() + 16 + static_cast<size_t>(i) * 48, 8);
        out.insert(k);
    }
    return true;
}

// (13.60) Does the list in a PAK stay inside the file? The game reads that list at its start, before anything of this mod runs, so a damaged one is refused here. (48 bytes a file: key 8, place 8,
// stored size 8, real size 8, flags 8, check 8.) A PAK of another layout is not judged.
bool pak_whole(const std::vector<uint8_t>& d, uint64_t size) {
    if (!is_pak(d)) return false;
    if (d[5] != 0 || d[6] != 0 || d[7] != 0) return true;
    uint32_t n = 0;
    std::memcpy(&n, d.data() + 8, 4);
    if (16 + static_cast<uint64_t>(n) * 48 > std::min<uint64_t>(size, d.size())) return false;
    for (uint32_t i = 0; i < n; ++i) {
        uint64_t at = 0, stored = 0;
        std::memcpy(&at, d.data() + 16 + static_cast<size_t>(i) * 48 + 8, 8);
        std::memcpy(&stored, d.data() + 16 + static_cast<size_t>(i) * 48 + 16, 8);
        if (at > size || stored > size - at) return false;
    }
    return true;
}

// The members of a JSON object as "key" -> its value as it is written (spaces between tokens left out), without the ones that say who made the seed: the same settings
// made by two people are the same settings. Those two are never shown, sent or kept either.
bool settings_text(const std::string& s, std::string& out) {
    std::map<std::string, std::string> m;
    size_t i = 0;
    const auto ws = [&] { while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i; };
    const auto str = [&](std::string& v) {
        if (i >= s.size() || s[i] != '"') return false;
        const size_t at = i++;
        while (i < s.size() && s[i] != '"') i += s[i] == '\\' ? 2 : 1;
        if (i >= s.size()) return false;
        v = s.substr(at, ++i - at);
        return true;
    };
    if (s.size() >= 3 && s.compare(0, 3, "\xEF\xBB\xBF") == 0) i = 3;
    ws();
    if (i >= s.size() || s[i] != '{') return false;
    ++i;
    for (;;) {
        ws();
        if (i < s.size() && s[i] == '}') break;
        std::string key, val;
        if (!str(key)) return false;
        ws();
        if (i >= s.size() || s[i++] != ':') return false;
        int depth = 0;
        for (;;) {
            ws();
            if (i >= s.size()) return false;
            const char c = s[i];
            if (c == '"') {
                std::string t;
                if (!str(t)) return false;
                val += t;
                continue;
            }
            if (depth == 0 && (c == ',' || c == '}')) break;
            if (c == '{' || c == '[') ++depth;
            if (c == '}' || c == ']') --depth;
            val += c;
            ++i;
        }
        if (key != "\"username\"" && key != "\"tags\"") m[key] = val;
        if (s[i] == ',') ++i;
    }
    out.clear();
    for (const auto& kv : m) out += kv.first + ":" + kv.second + "\n";
    return !m.empty();
}

// One line per file, sorted: the names of the PAKs are left out (this program may have to give them another number), so a seed put in by hand and the ZIP it came from agree.
std::string fingerprint_line(const std::string& path, uint64_t size, const std::string& sha, const std::string& config_text) {
    const std::string l = lower(path);
    if (pak_number(l) >= 0) return "pak|" + std::to_string(size) + "|" + sha;
    if (l == lower(kConfig)) {
        std::string t;
        return "settings|" + (settings_text(config_text, t) ? sha_text(t) : sha);
    }
    return l.substr(std::strlen("reframework/")) + "|" + std::to_string(size) + "|" + sha;
}
std::string fingerprint_of(std::vector<std::string> lines) {
    std::sort(lines.begin(), lines.end());
    return sha_text(join(lines, "\n")).substr(0, 16);
}

double number_of(const mini::Value& cfg, const char* key, double none) {
    const mini::Value* v = cfg.get(key);
    return v && v->type == mini::Value::Type::Num ? v->num : none;
}
bool yes(const mini::Value& cfg, const char* key) {
    const mini::Value* v = cfg.get(key);
    return v && v->type == mini::Value::Type::Bool && v->b;
}

// What the settings say. The names of the options were read in BioRand's RandomizerConfigurationDefinition.cs and default-profile.json (da783a32a1).
SeedAbout about_settings(const mini::Value& cfg, bool spawn_groups) {
    SeedAbout a;
    const auto add = [&](bool on, const char* what) { if (on) a.shuffles.push_back(what); };
    add(yes(cfg, "random-items"), "items");
    add(yes(cfg, "random-key-item-locations"), "key items");
    add(yes(cfg, "replace-weapons"), "where weapons lie");
    add(yes(cfg, "random-starting-inventory-ethan") || yes(cfg, "random-starting-inventory-mia"), "what you start with");
    add(yes(cfg, "recipes-add-new"), "crafting recipes");
    add(yes(cfg, "random-bird-cage-magnum") || yes(cfg, "random-bird-cage-drugs-coins"), "bird cages");
    add(yes(cfg, "random-enemy-drops"), "what enemies drop");
    add(yes(cfg, "weapon-mod-damage") || yes(cfg, "weapon-mod-ammo-capacity") || yes(cfg, "weapon-mod-reload-speed"), "weapon strength");
    add(yes(cfg, "enemy-random-health") || yes(cfg, "boss-random-health"), "enemy health");
    // not in co-op yet (docs/BIORAND.md, stage R2)
    if (yes(cfg, "random-enemies") || number_of(cfg, "extra-enemy-amount", 0) > 0 || number_of(cfg, "enemy-multiplier", 1) > 1 || spawn_groups)
        a.unsupported.push_back("swapped or extra enemies");
    if (yes(cfg, "random-events")) a.unsupported.push_back("random events");
    bool chapters = false;
    if (const mini::Value* v = cfg.get("start-chapter")) chapters = v->type == mini::Value::Type::Str && !v->str.empty() && v->str != "Normal";
    for (const auto& kv : cfg.obj)
        if (kv.first.find("chapter") != std::string::npos && kv.first.find("shuffl") != std::string::npos && kv.second.type == mini::Value::Type::Bool && kv.second.b) chapters = true;
    if (chapters) a.unsupported.push_back("shuffled chapters or another starting chapter");
    if (yes(cfg, "pause-inventory")) a.unsupported.push_back("the inventory that pauses the game");
    return a;
}

std::string seed_number(const mini::Value& cfg) {
    const mini::Value* v = cfg.get("biorand-seed");
    if (!v || v->type != mini::Value::Type::Num || v->num < 0 || v->num > 9007199254740991.0) return {};
    return std::to_string(static_cast<long long>(v->num));
}
bool has_groups(const std::string& json) {
    mini::Value v;
    if (!mini::parse(json, v)) return false;
    const mini::Value* g = v.get("groups");
    return g && g->type == mini::Value::Type::Arr && !g->arr.empty();
}
// Does this look like BioRand's settings (a ZIP without scripts has only the config.json beside its logs)?
bool biorand_settings(const mini::Value& cfg) {
    int n = 0;
    for (const char* k : {"random-items", "random-enemies", "random-key-item-locations", "recipes-randomization-mode", "random-enemy-drops", "biorand-seed"}) n += cfg.get(k) ? 1 : 0;
    return n >= 3;
}

// ------------------------------------------------------------------ the record

struct Record {
    std::string state;  // "installing", "in", "hand"
    std::string seed, fingerprint;
    SeedAbout about;
    std::vector<SeedFile> files;
    std::vector<std::string> dirs;
    std::string game;  // (13.60) game_mark() when it was put in
    bool bad = false;  // (13.60) the last full look found other contents than were put in: the game script then says "not checked"
};

// (13.60) The sizes of the game's two big files: they change when Steam updates the game, and a seed is made from the files of one version.
std::string game_mark(const fs::path& game_dir) {
    std::string s;
    for (const char* name : {"re7.exe", "re_chunk_000.pak"}) {
        std::error_code ec;
        const auto n = fs::file_size(game_dir / name, ec);
        s += (s.empty() ? "" : "/") + (ec ? std::string("?") : std::to_string(n));
    }
    return s;
}

bool save_record(const fs::path& game_dir, const Record& r) {
    std::string s = "{\"v\":1,\"state\":" + quote(r.state) + ",\"seed\":" + quote(r.seed) + ",\"fp\":" + quote(r.fingerprint) + ",\"shuffles\":" + quote_list(r.about.shuffles) +
                    ",\"game\":" + quote(r.game) + ",\"bad\":" + (r.bad ? "true" : "false") + ",\"unsupported\":" + quote_list(r.about.unsupported) + ",\"dirs\":" + quote_list(r.dirs) + ",\"files\":[";
    for (size_t i = 0; i < r.files.size(); ++i)
        s += (i ? ",\n" : "\n") + std::string("{\"p\":") + quote(r.files[i].path) + ",\"s\":" + std::to_string(r.files[i].size) + ",\"h\":" + quote(r.files[i].sha) + "}";
    s += "]}\n";
    const fs::path to = seed_record_path(game_dir), tmp = fs::path(to).concat(".tmp");
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    if (!write_bytes(tmp, reinterpret_cast<const uint8_t*>(s.data()), s.size())) return false;
    fs::rename(tmp, to, ec);
    return !ec;
}

bool load_record(const fs::path& game_dir, Record& r) {
    std::string s;
    mini::Value v;
    if (!read_text(seed_record_path(game_dir), s) || !mini::parse(s, v)) return false;
    const auto text = [](const mini::Value* x) { return x && x->type == mini::Value::Type::Str ? x->str : std::string(); };
    const auto list = [&](const char* key) {
        std::vector<std::string> out;
        if (const mini::Value* a = v.get(key)) for (const auto& x : a->arr) if (x.type == mini::Value::Type::Str) out.push_back(x.str);
        return out;
    };
    r.state = text(v.get("state"));
    r.seed = text(v.get("seed"));
    r.fingerprint = text(v.get("fp"));
    r.game = text(v.get("game"));
    if (const mini::Value* b = v.get("bad")) r.bad = b->type == mini::Value::Type::Bool && b->b;
    r.about.shuffles = list("shuffles");
    r.about.unsupported = list("unsupported");
    for (const auto& d : list("dirs"))  // only folders a seed can need are ever taken away again
        if (d == "reframework/autorun" || d == "reframework/data" || d == "reframework" || d == kModules || d == kDataDir) r.dirs.push_back(d);
    if (const mini::Value* a = v.get("files")) {
        for (const auto& e : a->arr) {
            SeedFile f;
            f.path = text(e.get("p"));
            f.sha = text(e.get("h"));
            if (const mini::Value* n = e.get("s")) f.size = static_cast<uint64_t>(std::max(0.0, n->num));
            // the record is a file anybody can edit: a name that is not a seed's is never deleted because of it
            if (zip_safe_name(f.path) == f.path && wanted_name(f.path) && f.sha.size() == 64) r.files.push_back(std::move(f));
        }
    }
    return r.state == "installing" || r.state == "in" || r.state == "hand";
}

void drop_dirs(const fs::path& game_dir, std::vector<std::string> dirs) {
    std::sort(dirs.begin(), dirs.end(), [](const std::string& a, const std::string& b) { return a.size() > b.size(); });  // the inner ones first
    std::error_code ec;
    for (const auto& d : dirs)
        if (fs::is_directory(under(game_dir, d), ec) && fs::is_empty(under(game_dir, d), ec)) fs::remove(under(game_dir, d), ec);
}

struct TakeOut {
    int gone = 0;
    std::vector<std::string> changed;  // not what was put in: left alone
    std::vector<std::string> stuck;    // could not be deleted (open in another program, no rights)
    std::vector<std::string> aside;    // (13.60) changed, and kept under another name
};
// (13.60) `set_aside`: a changed script or settings file gets another name. Left in place it was taken for a seed put in by hand: the next seed was refused, and the other players were told that
// this game has one. A changed PAK is somebody else's by now (Steam's, another mod's) and stays.
TakeOut take_out(const fs::path& game_dir, const Record& r, bool set_aside) {
    TakeOut t;
    std::error_code ec;
    const auto other = [&](const SeedFile& f, const fs::path& p) {
        std::error_code e2;
        if (set_aside && pak_number(f.path) < 0 && fs::is_regular_file(p, e2)) {
            for (int n = 1; n <= 20; ++n) {
                if (move_new(p, fs::path(p).concat(kAside + (n > 1 ? std::to_string(n) : std::string())))) {
                    t.aside.push_back(f.path);
                    return;
                }
            }
        }
        t.changed.push_back(f.path);
    };
    for (const auto& f : r.files) {
        const fs::path p = under(game_dir, f.path);
        fs::remove(fs::path(p).concat(kPart), ec);
        if (!fs::exists(p, ec)) {
            if (ec) t.stuck.push_back(f.path);  // (13.60) "cannot tell" is not "gone": the list would have been thrown away
            continue;
        }
        std::string sha;
        uint64_t size = 0;
        if (!fs::is_regular_file(p, ec) || fs::file_size(p, ec) != f.size) {
            other(f, p);
        } else if (!sha256_file(p, sha, size)) {
            t.stuck.push_back(f.path);
        } else if (sha != f.sha) {
            other(f, p);
        } else if (!fs::remove(p, ec) || ec) {
            t.stuck.push_back(f.path);
        } else {
            ++t.gone;
        }
    }
    if (t.stuck.empty()) drop_dirs(game_dir, r.dirs);
    return t;
}

// 0 absent, 1 there but empty, 2 there with something in it
int pak_there(const fs::path& game_dir, int n) {
    std::error_code ec;
    const fs::path p = game_dir / pak_patch_name(n);
    if (!fs::exists(p, ec)) return ec ? 2 : 0;  // (13.60) cannot tell: not a free place
    const auto size = fs::file_size(p, ec);
    return ec || size > 0 ? 2 : 1;
}

const char kRunning[] = "Resident Evil 7 is running. Close it first: the game reads these files while it runs.";

}  // namespace

// ------------------------------------------------------------------ public

// (13.66; seed_share.hpp)
Sha256Stream::Sha256Stream() : s_(std::make_shared<Sha256>()) {}
void Sha256Stream::add(const uint8_t* p, size_t n) { static_cast<Sha256*>(s_.get())->add(p, n); }
std::string Sha256Stream::done() { return static_cast<Sha256*>(s_.get())->done(); }

std::string sha256_hex(const uint8_t* data, size_t n) {
    Sha256 s;
    s.add(data, n);
    return s.done();
}

bool sha256_file(const fs::path& p, std::string& hex, uint64_t& size) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    Sha256 s;
    std::vector<char> buf(1 << 20);
    size = 0;
    while (f) {
        f.read(buf.data(), static_cast<std::streamsize>(buf.size()));
        const auto got = f.gcount();
        if (got <= 0) break;
        s.add(reinterpret_cast<const uint8_t*>(buf.data()), static_cast<size_t>(got));
        size += static_cast<uint64_t>(got);
    }
    if (f.bad()) return false;
    hex = s.done();
    return true;
}

// (13.66) For looking at what is in the folder: a file whose size and time are those of the last time is not read again. One look read the whole seed twice (the check, then the offer for the
// others), and so did every click on the BioRand tab. Never used for what came from the host, nor before a file is deleted; a new start of the launcher reads everything again.
static bool sha256_seen(const fs::path& p, std::string& hex, uint64_t& size) {
    struct Seen { uint64_t size; fs::file_time_type when; std::string sha; };
    static std::mutex mu;
    static std::map<fs::path, Seen> seen;
    std::error_code e1, e2;
    const auto n = fs::file_size(p, e1);
    const auto when = fs::last_write_time(p, e2);
    if (!e1 && !e2) {
        std::lock_guard<std::mutex> g(mu);
        const auto it = seen.find(p);
        if (it != seen.end() && it->second.size == n && it->second.when == when) {
            hex = it->second.sha;
            size = n;
            return true;
        }
    }
    if (!sha256_file(p, hex, size)) return false;
    if (!e1 && !e2 && size == n && fs::last_write_time(p, e2) == when && !e2) {  // (not one that was written meanwhile)
        std::lock_guard<std::mutex> g(mu);
        if (seen.size() > 256) seen.clear();
        seen[p] = {n, when, hex};
    }
    return true;
}

std::string pak_patch_name(int number) {
    char b[48];
    std::snprintf(b, sizeof(b), "%s%03d.pak", kPakHead, number);
    return b;
}

fs::path seed_record_path(const fs::path& game_dir) { return game_dir / "reframework" / "data" / "re7mp_biorand.json"; }

// The second half of the check, the same for a ZIP and (13.66) for files that came from the host: is it a seed, what is in it, its check code.
static SeedPack finish_seed(SeedPack out, bool fluffy, const std::string& root_config, const std::string& data_config, const std::string& groups, const std::string& log_seed) {
    const auto fail = [&](std::string why) {
        out.err = std::move(why);
        out.files.clear();
        return out;
    };
    uint64_t all = 0;
    for (const auto& f : out.files) all += f.size;
    std::vector<size_t> paks;
    for (size_t i = 0; i < out.files.size(); ++i) {
        if (pak_number(out.files[i].path) >= 0) paks.push_back(i);
        if (out.files[i].path == kEntryScript) out.has_scripts = true;
    }
    if (paks.empty())
        return fail(fluffy ? "This is the version for Fluffy Mod Manager. On BioRand's page take the other download, the one called \"Patch\"."
                           : "This is not a BioRand 7 seed: it has no patch file for the game in it.");
    mini::Value cfg;
    const std::string& text = data_config.empty() ? root_config : data_config;
    if (text.empty() || !mini::parse(text, cfg) || !biorand_settings(cfg)) return fail("This is not a BioRand 7 seed: BioRand's settings (config.json) are not in it.");
    if (out.has_scripts && data_config.empty()) return fail("Part of this seed is missing (reframework/data/BioRand7/config.json). Download it again.");

    out.seed = seed_number(cfg);
    if (out.seed.empty()) out.seed = log_seed;
    out.about = about_settings(cfg, has_groups(groups));
    std::vector<std::string> lines;
    for (const auto& f : out.files) lines.push_back(fingerprint_line(f.path, f.size, f.sha, data_config));
    if (data_config.empty()) lines.push_back(fingerprint_line(kConfig, 0, "", root_config));  // a seed without scripts: its settings count as well
    out.fingerprint = fingerprint_of(lines);
    std::set<uint64_t> keys;
    size_t count = 0;
    for (size_t i : paks) {
        std::set<uint64_t> k;
        std::vector<uint8_t> front;
        if (!out.files[i].from.empty()) pak_front(out.files[i].from, front);
        if (!pak_keys(out.files[i].from.empty() ? out.files[i].data : front, k)) { out.paks_apart = false; break; }
        count += k.size();
        keys.insert(k.begin(), k.end());
    }
    if (out.paks_apart && keys.size() != count) out.paks_apart = false;
    const auto rank = [](const SeedFile& f) { const int n = pak_number(f.path); return n < 0 ? 1000 : n; };  // the PAKs first, in the order of their numbers
    std::stable_sort(out.files.begin(), out.files.end(), [&](const SeedFile& x, const SeedFile& y) { return rank(x) < rank(y); });
    out.bytes = all;
    out.ok = true;
    return out;
}

SeedPack read_seed_zip(const std::vector<uint8_t>& zip) {
    SeedPack out;
    const auto fail = [&](std::string why) {
        out.err = std::move(why);
        out.files.clear();
        return out;
    };
    std::vector<ZipEntry> entries;
    std::string err;
    if (!zip_list(zip, entries, err)) return fail("This file cannot be used: " + err + ".");
    if (entries.size() > kMaxEntries) return fail("This ZIP has far more files than a seed can have, so nothing was taken from it.");

    // Names: every one is checked, also the ones that would be left out. A ZIP that was packed again inside one folder is taken too.
    std::vector<std::string> names;
    std::string top;
    bool one_top = true;
    for (const auto& e : entries) {
        const std::string n = zip_safe_name(e.name);
        if (n.empty()) return fail("This ZIP has a file name that is not safe, so nothing was taken from it. Download the seed again from BioRand.");
        names.push_back(n);
        const size_t slash = n.find('/');
        const std::string first = slash == std::string::npos ? "" : n.substr(0, slash);
        if (e.is_dir && slash == std::string::npos) continue;  // the folder's own entry
        if (first.empty() || (!top.empty() && first != top)) one_top = false;
        if (top.empty()) top = first;
    }
    if (one_top && !top.empty() && lower(top) != "reframework" && lower(top) != "natives") {
        for (auto& n : names) n = n.size() > top.size() + 1 ? n.substr(top.size() + 1) : std::string();
    }

    bool fluffy = false;
    std::string root_config, data_config, groups, log_seed;
    std::set<std::string> seen;
    uint64_t all = 0;
    for (size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        const std::string& n = names[i];
        if (e.is_dir || n.empty()) continue;
        const std::string l = lower(n);
        if (starts(l, "natives/") || l == "modinfo.ini") fluffy = true;
        if (!wanted_name(n)) {
            if (starts(l, "reframework/")) return fail("This ZIP brings a file this launcher does not know (" + n + "), so it was not installed. Your launcher may be too old for this seed.");
            if ((l == "config.json" && root_config.empty()) || (l.find('/') == std::string::npos && ends(l, ".log") && log_seed.empty())) {
                std::vector<uint8_t> d;
                if (e.size < 64u * 1024 * 1024 && zip_read(zip, e, d, 64u * 1024 * 1024, err)) {
                    const std::string t(d.begin(), d.end());
                    if (l == "config.json") {
                        root_config = t;
                    } else {
                        const size_t at = t.find("Seed = ");  // the head of BioRand's logs
                        for (size_t k = at; at != std::string::npos && k + 7 < t.size() && std::isdigit(static_cast<unsigned char>(t[k + 7])) && log_seed.size() < 12; ++k) log_seed += t[k + 7];
                    }
                }
            }
            out.left_out.push_back(n);
            continue;
        }
        if (!seen.insert(l).second) return fail("This ZIP has the same file twice (" + n + "), so nothing was taken from it.");
        all += e.size;
        if (e.size > kMaxOneFile || all > kMaxAll) return fail("This ZIP is far bigger than a seed can be, so nothing was taken from it.");
        SeedFile f;
        f.path = n;
        if (!zip_read(zip, e, f.data, kMaxOneFile, err)) return fail("The ZIP is damaged (" + n + ": " + err + "). Download the seed again.");
        f.size = f.data.size();
        if (pak_number(n) >= 0 && !is_pak(f.data)) return fail(n + " in this ZIP is not a file Resident Evil 7 (the RT version) can read.");
        if (pak_number(n) >= 0 && !pak_whole(f.data, f.data.size())) return fail("The ZIP is damaged (" + n + ": its list of files does not fit). Download the seed again.");
        f.sha = sha256_hex(f.data.data(), f.data.size());
        if (n == kConfig) data_config.assign(f.data.begin(), f.data.end());
        if (n == std::string(kDataDir) + "/spawn_groups.json") groups.assign(f.data.begin(), f.data.end());
        out.files.push_back(std::move(f));
    }

    return finish_seed(std::move(out), fluffy, root_config, data_config, groups, log_seed);
}

// ------------------------------------------------------------------ (13.66) offered by the host, received by the others

namespace {
// SHA-256 (the first 128 bits) of BioRand's script files as they were in its repository between 1 Oct and 5 Nov 2026 (up to da783a32a1; its "live" branch has the same ones). Only the
// numbers are kept here, none of its text. A version made later is "not known", which is said, not refused. tools: docs/BIORAND.md, "When BioRand changes".
struct KnownScript { const char* name; const char* sha; };
const KnownScript kKnownScripts[] = {
    {"BioRand7.lua", "c16f1f5c1d7ebcc184356b493b0d1768"},
    {"BioRand7.lua", "709088daae83162a62ddc4cb3132e922"},
    {"BioRand7.lua", "850e7239d641c18cb19672011039e899"},
    {"BioRand7.lua", "261a758f7684b51c2482852c60395655"},
    {"BioRand7.lua", "ae6701b07fe88ba3b91ee168ce714b92"},
    {"BioRand7/config.lua", "839daaf847ec9ee1fde37fa41f46be5b"},
    {"BioRand7/context.lua", "60a3ffa517e1c715a5982832c3e696e8"},
    {"BioRand7/crafting.lua", "d2692d58260038c43499f71e2a41a750"},
    {"BioRand7/data.lua", "5594f32b31f60c213e14e793512f4338"},
    {"BioRand7/data.lua", "945f1c6b65366a8d0f7949e035cc5348"},
    {"BioRand7/data.lua", "4114779268570532abbcf20b8bcadc15"},
    {"BioRand7/em3300_explosions.lua", "2206424042d8c5f884185e18612a6a6b"},
    {"BioRand7/em3300_explosions.lua", "1196b61cc29c24fc9fa7ac1588c2af4b"},
    {"BioRand7/em3300_explosions.lua", "03717bd1435988b1b328381db548c58d"},
    {"BioRand7/em8000_knee_down.lua", "ac5065757a41e78e211e79b7aa7e65ff"},
    {"BioRand7/enemy_drops.lua", "cb745cd76cd7f784ce2866ae1d35cbb4"},
    {"BioRand7/game.lua", "1c474082c25b6d232a8d25b863c7b531"},
    {"BioRand7/inventory.lua", "6dc8b2a76a60a9a4c499c28c02c47027"},
    {"BioRand7/inventory.lua", "eaac58b5c2cce75ef8f0b3ea995b71d4"},
    {"BioRand7/inventory.lua", "9bb1bb61c5b3b8a21aaccf42d3231516"},
    {"BioRand7/inventory_pause.lua", "4ded84de20f0c2730021b078743eb352"},
    {"BioRand7/logger.lua", "c6e0300f3275244362c8965b9dbb7df5"},
    {"BioRand7/madhouse_saves.lua", "8f66f05f67ce2c944bd8623a1d2ea947"},
    {"BioRand7/mia_opening_damage.lua", "44a9bd738b582b7e0a9314772484e883"},
    {"BioRand7/object_cache.lua", "d79f91f140a7548c1235f2b7c158aa9c"},
    {"BioRand7/random_events.lua", "5b9b942f08262bf74007d037eb0f6668"},
    {"BioRand7/reload_speed.lua", "9cc997517045052043c3e886bd03eb7d"},
    {"BioRand7/rng.lua", "554c8c149d860368b52afd87a3234b7a"},
    {"BioRand7/spawn_group_engine.lua", "d3ccaef5e25ffcf17d200f48c823f0ac"},
    {"BioRand7/spawn_group_engine.lua", "e888f8c2d8a9059b8cc0b7ba92f02e57"},
    {"BioRand7/spawn_group_engine.lua", "1069f72024c88aec9d45e0fe35134180"},
    {"BioRand7/spawn_group_static.lua", "acb3bcb2faad4b6f354f8168c36ca232"},
    {"BioRand7/spawn_groups.lua", "c1372b40dce69eaaea479cb44889ae3b"},
    {"BioRand7/spawn_groups.lua", "7192cc2c91c295ae06fd425fb8d2a47b"},
    {"BioRand7/static_mia.lua", "e95091ad181a8631d8f9ccb2d1f7fa4b"},
    {"BioRand7/static_mia.lua", "2115ff1ab1c106bbe860f5fa31f80e11"},
    {"BioRand7/ui.lua", "4700e5cf5adac7d6fbcd66558086238f"},
};

// The settings without the two that say who made the seed.
bool nameless_settings(const std::string& raw, std::string& out) {
    std::string lines;
    if (!settings_text(raw, lines)) return false;
    out = "{";
    for (size_t at = 0; at < lines.size();) {
        const size_t end = lines.find('\n', at);
        out += (at ? "," : "") + lines.substr(at, end - at);
        at = end + 1;
    }
    out += "}";
    mini::Value v;
    return mini::parse(out, v);
}
constexpr size_t kMaxOfferFiles = 64;
}  // namespace

bool SeedOffer::has_scripts() const {
    return std::any_of(files.begin(), files.end(), [](const SeedFile& f) { return ends(f.path, ".lua"); });
}

std::string seed_offer_text(const SeedOffer& o) {
    std::string s = "seedoffer|1|" + o.seed + "|" + o.fingerprint + "\n";
    for (const auto& f : o.files) s += std::to_string(f.size) + "|" + f.sha + "|" + f.path + "\n";
    return s;
}

static uint32_t offer_id(const std::string& text) { return static_cast<uint32_t>(std::stoul(sha_text(text).substr(0, 8), nullptr, 16)) | 1u; }  // (never 0)

bool parse_seed_offer(const std::string& text, SeedOffer& out, std::string& why) {
    out = SeedOffer{};
    why = "The host's launcher offered a seed in a way this one does not understand. Both of you need the same version of the launcher.";
    const auto hex = [](const std::string& s, size_t n) { return s.size() == n && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c) != 0 || (c >= 'a' && c <= 'f'); }); };
    if (text.size() > 12000 || !starts(text, "seedoffer|1|") || text.back() != '\n') return false;
    std::set<std::string> seen;
    size_t paks = 0;
    bool first = true;
    for (size_t at = 0; at < text.size();) {
        const size_t end = text.find('\n', at);
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        if (first) {
            first = false;
            const size_t bar = line.find('|', 12);
            if (bar == std::string::npos) return false;
            out.seed = line.substr(12, bar - 12);
            out.fingerprint = line.substr(bar + 1);
            if (out.seed.size() > 20 || !std::all_of(out.seed.begin(), out.seed.end(), [](unsigned char c) { return std::isdigit(c) != 0; }) || !hex(out.fingerprint, 16)) return false;
            continue;
        }
        const size_t a = line.find('|'), b = a == std::string::npos ? a : line.find('|', a + 1);
        if (b == std::string::npos) return false;
        SeedFile f;
        if (!lobby_parse_u64(line.substr(0, a), f.size)) return false;
        f.sha = line.substr(a + 1, b - a - 1);
        f.path = line.substr(b + 1);
        if (!hex(f.sha, 64)) return false;
        if (zip_safe_name(f.path) != f.path || !wanted_name(f.path) || !seen.insert(lower(f.path)).second) {
            why = "The offered seed has a file in it that a seed may not have, so it is not taken. (Your launcher may also be too old for this seed.)";
            return false;
        }
        if (f.size == 0 || f.size > kMaxOneFile || out.bytes + f.size > kMaxAll || out.files.size() >= kMaxOfferFiles) {
            why = "The offered seed is far bigger than a seed can be, so it is not taken.";
            return false;
        }
        // a script or a settings file of many megabytes is none
        if (pak_number(f.path) < 0 && f.size > 32ull * 1024 * 1024) return false;
        out.bytes += f.size;
        paks += pak_number(f.path) >= 0 ? 1 : 0;
        out.files.push_back(std::move(f));
    }
    if (paks == 0) return false;
    out.id = offer_id(text);
    why.clear();
    return true;
}

bool offer_of_installed(const fs::path& game_dir, SeedOffer& out, std::string& why) {
    out = SeedOffer{};
    Record r;
    std::error_code ec;
    if (!load_record(game_dir, r) || r.state != "in" || r.fingerprint.empty()) {
        why = "only a seed that this launcher put in can be sent";
        return false;
    }
    if (!fs::exists(under(game_dir, kConfig), ec) && std::none_of(r.files.begin(), r.files.end(), [](const SeedFile& f) { return ends(f.path, ".lua"); })) {
        why = "this seed has no scripts and no settings file, and without those the others could not check it";
        return false;
    }
    out.seed = r.seed;
    out.fingerprint = r.fingerprint;
    int pak = 0;
    for (const auto& f : r.files) {
        SeedFile t;
        t.path = pak_number(f.path) >= 0 ? pak_patch_name(++pak) : f.path;  // (as BioRand numbers them: their places are the receiver's own business)
        const fs::path p = under(game_dir, f.path);
        const auto when = fs::last_write_time(p, ec);
        if (ec || !sha256_seen(p, t.sha, t.size) || t.sha != f.sha || t.size != f.size) {
            why = f.path + " is not what was put in any more (or cannot be read now)";
            return false;
        }
        t.from = p;
        if (f.path == kConfig) {
            std::string raw, clean;
            if (!read_text(p, raw) || !nameless_settings(raw, clean)) {
                why = "its settings could not be read";
                return false;
            }
            t.data.assign(clean.begin(), clean.end());
            t.size = t.data.size();
            t.sha = sha_text(clean);
            t.from.clear();
        }
        out.when.push_back(when);
        out.files.push_back(std::move(t));
    }
    SeedOffer back;
    const std::string text = seed_offer_text(out);
    if (!parse_seed_offer(text, back, why)) return false;
    out.id = back.id;
    out.bytes = back.bytes;
    return true;
}

std::vector<std::string> unknown_seed_scripts(const std::vector<SeedFile>& files, int& scripts) {
    std::vector<std::string> out;
    scripts = 0;
    const std::string root = "reframework/autorun/";
    for (const auto& f : files) {
        if (!ends(f.path, ".lua")) continue;
        ++scripts;
        const std::string name = f.path.substr(root.size());
        if (std::none_of(std::begin(kKnownScripts), std::end(kKnownScripts), [&](const KnownScript& k) { return name == k.name && starts(f.sha, k.sha); })) out.push_back(name);
    }
    return out;
}

SeedPack read_seed_folder(const fs::path& dir, const SeedOffer& offer) {
    SeedPack out;
    const auto fail = [&](std::string why) {
        out.err = std::move(why);
        out.files.clear();
        return out;
    };
    SeedOffer checked;  // (whoever calls: the list is judged again here)
    std::string why, config, groups;
    if (!parse_seed_offer(seed_offer_text(offer), checked, why)) return fail(why);
    std::error_code ec;
    for (size_t i = 0; i < checked.files.size(); ++i) {
        SeedFile f = checked.files[i];
        f.from = dir / std::to_string(i);
        std::string sha;
        uint64_t size = 0;
        if (!fs::is_regular_file(f.from, ec) || !sha256_file(f.from, sha, size) || size != f.size || sha != f.sha) return fail(f.path + " did not arrive as it was sent. Nothing was installed; get the seed again.");
        if (pak_number(f.path) >= 0) {
            std::vector<uint8_t> front;
            if (!pak_front(f.from, front) || !is_pak(front) || !pak_whole(front, size)) return fail(f.path + " from the host is not a file Resident Evil 7 (the RT version) can read. Nothing was installed.");
        }
        if (f.path == kConfig && !read_text(f.from, config)) return fail("The settings of the seed could not be read.");
        if (f.path == std::string(kDataDir) + "/spawn_groups.json") read_text(f.from, groups);
        out.files.push_back(std::move(f));
    }
    out = finish_seed(std::move(out), false, "", config, groups, "");
    if (out.ok && (out.fingerprint != checked.fingerprint || (!checked.seed.empty() && out.seed != checked.seed))) return SeedPack{false, "What arrived is not the seed that was offered. Nothing was installed.", "", "", {}, {}};
    return out;
}

fs::path find_seed_zip(const fs::path& dir, const std::string& not_this_seed) {
    fs::path best;
    fs::file_time_type best_at{};
    std::error_code ec;
    int looked = 0;
    for (fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end && looked < 20000; it.increment(ec), ++looked) {
        std::string n;
        try {
            n = lower(it->path().filename().u8string());
        } catch (const std::exception&) {
            continue;
        }
        const std::string head = "biorand-re7-";  // BioRand's own name for the download; "-mod" is the one for Fluffy Mod Manager
        if (!starts(n, head) || !ends(n, ".zip") || n.find("-mod") != std::string::npos) continue;
        size_t at = head.size();
        while (at < n.size() && std::isdigit(static_cast<unsigned char>(n[at]))) ++at;
        if (at == head.size() || n.substr(head.size(), at - head.size()) == not_this_seed) continue;
        std::error_code e2;
        const auto size = it->file_size(e2);
        const auto when = it->last_write_time(e2);
        if (e2 || size < 1000 || size > kMaxOneFile || (!best.empty() && when <= best_at)) continue;
        std::ifstream f(it->path(), std::ios::binary);  // the list of names is at the end of a ZIP
        const uint64_t tail = std::min<uint64_t>(size, 128 * 1024);
        std::string t(static_cast<size_t>(tail), '\0');
        f.seekg(static_cast<std::streamoff>(size - tail));
        if (!f.read(&t[0], static_cast<std::streamsize>(tail))) continue;
        if (t.find("PK\x05\x06") == std::string::npos || t.find(kPakHead) == std::string::npos || t.find("config.json") == std::string::npos) continue;
        best = it->path();
        best_at = when;
    }
    return best;
}

PakSlots choose_pak_slots(const fs::path& game_dir, size_t count, bool paks_apart, const std::vector<std::string>& going) {
    PakSlots s;
    const auto there = [&](int n) { return std::find(going.begin(), going.end(), pak_patch_name(n)) != going.end() ? 0 : pak_there(game_dir, n); };
    for (int n = 0; n < 100; ++n) {
        if (there(n) == 2) {
            s.why = pak_patch_name(n) + " is in the RE7 folder already: another mod, a seed that was put in by hand, or a newer version of the game. Only one can be used at a time. "
                    "If you or a mod program put it there, take it out the same way, then add the seed again. If not, leave it: it belongs to the game.";
            return s;
        }
    }
    const auto free_at = [&](int n) { return there(n) == 0; };
    bool in_a_row = count > 0;  // 001, 002 ... as the ZIP has them
    for (int n = 1; n <= static_cast<int>(count); ++n) in_a_row = in_a_row && free_at(n);
    if (in_a_row) {
        for (int n = 1; n <= static_cast<int>(count); ++n) s.numbers.push_back(n);
    } else if (count == 1 && free_at(0)) {
        s.numbers = {0};  // (an empty 001 of the game: the game reads 000 and stops there)
    } else if (count == 2 && free_at(1) && free_at(0) && paks_apart) {
        s.numbers = {1, 0};  // the empty 002 is the game's own: see the head of biorand_seed.hpp
    } else {
        s.why = count == 2 && !paks_apart
                    ? "The two patch files of this seed hold the same game file, and the game's own (empty) patch 002 is in the place the second one needs. This launcher does not overwrite files of the game."
                    : "There is no free place for this seed's patch files: the game's own empty patch files are in the way, and this launcher does not overwrite files of the game.";
        return s;
    }
    s.ok = true;
    return s;
}

InstalledSeed installed_seed(const fs::path& game_dir, bool deep) {
    InstalledSeed s;
    std::error_code ec;
    Record r;
    const bool have = load_record(game_dir, r);
    if (have && r.state != "hand") {
        s.seed = r.seed;
        s.fingerprint = r.fingerprint;
        s.about = r.about;
        s.files = r.files;
        s.dirs = r.dirs;
        std::vector<std::string> bad;
        for (const auto& f : r.files) {
            const fs::path p = under(game_dir, f.path);
            if (!fs::exists(p, ec) || fs::file_size(p, ec) != f.size) bad.push_back(f.path);
        }
        // (13.60) sizes alone do not show a file that was exchanged, or one that a power cut left empty inside: the full look compares the contents too
        if (deep && r.state == "in" && bad.empty()) {
            for (const auto& f : r.files) {
                std::string sha;
                uint64_t size = 0;
                if (sha256_seen(under(game_dir, f.path), sha, size) && sha != f.sha) bad.push_back(f.path);  // (one that cannot be read now, the game has it open: not judged)
            }
        }
        for (int n = 0; n < 100 && s.foreign_pak.empty(); ++n) {
            const std::string pak = pak_patch_name(n);
            if (pak_there(game_dir, n) == 2 && std::none_of(r.files.begin(), r.files.end(), [&](const SeedFile& f) { return f.path == pak; })) s.foreign_pak = pak;
        }
        if (deep && r.state == "in" && r.bad != (!bad.empty() || !s.foreign_pak.empty())) {  // for the game script and for the quick looks
            const FolderLock lock(game_dir);
            Record again;
            if (lock.held() && load_record(game_dir, again) && again.state == "in" && again.fingerprint == r.fingerprint) {
                r.bad = again.bad = !r.bad;
                save_record(game_dir, again);
            }
        }
        const std::string name = s.seed.empty() ? std::string("A seed") : "Seed " + s.seed;
        if (r.state == "installing") {
            s.state = SeedState::Broken;
            s.text = name + " was only put in half-way. Press " + seed_remove_button() + ".";
        } else if (!bad.empty()) {
            s.state = SeedState::Broken;
            s.text = name + " is not complete any more: " + bad.front() + (bad.size() > 1 ? " and " + std::to_string(bad.size() - 1) + " more are" : " is") +
                     " missing or changed. Press " + seed_remove_button() + " and add the seed again.";
        } else if (!deep && r.bad && s.foreign_pak.empty()) {
            s.state = SeedState::Broken;
            s.text = name + " is not as it was put in any more. Press " + seed_remove_button() + " and add the seed again.";
        } else {
            s.state = SeedState::Ours;
            s.text = name + " is installed.";
            if (!s.foreign_pak.empty()) s.text += " But " + s.foreign_pak + " is there as well (another mod, or a newer version of the game): the game may not be what the seed made it.";
            if (!r.game.empty() && r.game != game_mark(game_dir))
                s.text += " Resident Evil 7 itself was updated or changed since then, and the seed was made for the version before. If the game does not start or looks wrong, press " + seed_remove_button() + ".";
        }
        return s;
    }

    // Put in by hand or by another program?
    std::vector<int> paks;
    for (int n = 0; n < 100; ++n) if (pak_there(game_dir, n) == 2) paks.push_back(n);
    std::string config;
    const bool scripts = fs::exists(under(game_dir, kEntryScript), ec);
    const bool settings = read_text(under(game_dir, kConfig), config);
    if (!scripts && !settings) {
        if (!paks.empty()) s.foreign_pak = pak_patch_name(paks.front());
        s.text = paks.empty() ? "No seed is installed." : "No seed that this launcher knows is installed, but " + s.foreign_pak + " is there: another mod, or a seed without scripts put in by hand.";
        if (have) fs::remove(seed_record_path(game_dir), ec);  // the note about a seed by hand that is gone again
        return s;
    }
    s.state = SeedState::ByHand;
    mini::Value cfg;
    if (settings && mini::parse(config, cfg)) {
        std::string groups;
        read_text(under(game_dir, std::string(kDataDir) + "/spawn_groups.json"), groups);
        s.seed = seed_number(cfg);
        s.about = about_settings(cfg, has_groups(groups));
    }
    s.text = (s.seed.empty() ? std::string("A BioRand seed") : "Seed " + s.seed) +
             " is in the game folder, put there by hand or by another program. This launcher checks it, but only takes out what it put in itself.";
    if (!deep) {
        if (have && r.seed == s.seed) s.fingerprint = r.fingerprint;
        return s;
    }
    std::vector<std::string> lines;
    bool readable = !paks.empty() && settings;
    const auto add = [&](const std::string& rel) {
        std::string sha;
        uint64_t size = 0;
        if (!sha256_seen(under(game_dir, rel), sha, size)) readable = false;
        else lines.push_back(fingerprint_line(rel, size, sha, config));
    };
    for (int n : paks) add(pak_patch_name(n));
    if (scripts) add(kEntryScript);
    for (const char* dir : {kModules, kDataDir}) {
        for (fs::directory_iterator it(under(game_dir, dir), ec), end; !ec && it != end; it.increment(ec)) {
            const std::string rel = std::string(dir) + "/" + it->path().filename().u8string();
            if (wanted_name(rel)) add(rel);
        }
        ec.clear();
    }
    if (readable) s.fingerprint = fingerprint_of(lines);
    const FolderLock lock(game_dir);  // (13.60) another launcher may have begun to put a seed in while this one was reading
    Record again;
    if (load_record(game_dir, again) && again.state != "hand") return installed_seed(game_dir, false);
    if (!lock.held()) return s;
    Record note;
    note.state = "hand";
    note.seed = s.seed;
    note.fingerprint = s.fingerprint;
    note.about = s.about;
    save_record(game_dir, note);  // for the game script; there is no list of files in it, so nothing is ever deleted because of it
    return s;
}

namespace {
constexpr uint64_t kSpare = 64ull * 1024 * 1024;
uint64_t free_on(const fs::path& game_dir, const SeedHooks& hooks) {
    if (hooks.free_space) return hooks.free_space(game_dir);
    std::error_code ec;
    const auto s = fs::space(game_dir, ec);
    return ec ? UINT64_MAX : s.available;
}
// (13.66) What an install really writes: a file that came from the host gets a second name (a hard link) and needs nothing. Asking for its size again refused seeds that fit.
uint64_t space_needed(const fs::path& game_dir, const SeedPack& pack, const SeedHooks& hooks) {
    uint64_t n = 0, linked = 0;
    const fs::path* one = nullptr;
    for (const auto& f : pack.files) {
        (f.from.empty() ? n : linked) += f.size;
        if (!f.from.empty()) one = &f.from;
    }
    if (one) {  // can this drive do it?
        std::error_code ec;
        const fs::path probe = game_dir / "reframework" / "data" / "re7mp_linktest";
        fs::create_directories(probe.parent_path(), ec);
        fs::remove(probe, ec);
        bool ok = !hooks.no_links;
        if (ok) {
            fs::create_hard_link(*one, probe, ec);
            ok = !ec;
            fs::remove(probe, ec);
        }
        if (!ok) n += linked;
    }
    return n + kSpare;
}
std::string no_space(uint64_t need) { return "There is not enough free space on the game's drive for this seed (" + std::to_string(need / (1024 * 1024) + 1) + " MB)."; }
}  // namespace

SeedResult replace_seed(const fs::path& game_dir, SeedPack& pack, const SeedHooks& hooks) {
    const InstalledSeed old = installed_seed(game_dir, false);
    if (old.state != SeedState::Ours && old.state != SeedState::Broken) return install_seed(game_dir, pack, hooks);
    SeedResult out;
    // (13.66) the old seed was taken out first and only then was it found that the new one does not fit: the player had none
    const auto keep = [&](const std::string& why) {
        out.message = why + " Nothing was changed: the seed you had is still in.";
        return out;
    };
    if (!pack.ok || pack.files.empty()) return keep(pack.err.empty() ? "There is no checked seed to install." : pack.err);
    std::error_code ec;
    std::vector<std::string> going;
    uint64_t freed = 0;
    size_t paks = 0;
    for (const auto& f : old.files) {
        going.push_back(f.path);
        const auto n = fs::file_size(under(game_dir, f.path), ec);
        if (!ec && n == f.size) freed += n;
    }
    for (const auto& f : pack.files) {
        if (pak_number(f.path) >= 0) ++paks;
        else if (std::find(going.begin(), going.end(), f.path) == going.end() && fs::exists(under(game_dir, f.path), ec)) return keep(f.path + " is in the RE7 folder already.");
    }
    const PakSlots slots = choose_pak_slots(game_dir, paks, pack.paks_apart, going);
    if (!slots.ok) return keep(slots.why);
    const uint64_t need = space_needed(game_dir, pack, hooks), room = free_on(game_dir, hooks);
    if (room < need && need - room > freed) return keep(no_space(need));

    const SeedResult gone = remove_seed(game_dir, hooks);
    if (!gone.ok) return gone;
    out = install_seed(game_dir, pack, hooks);
    if (!out.ok) out.message += " THE SEED YOU HAD BEFORE IS OUT NOW as well: to play with it again, add it again.";
    out.lines.insert(out.lines.begin(), gone.lines.begin(), gone.lines.end());
    return out;
}

SeedResult install_seed(const fs::path& game_dir, SeedPack& pack, const SeedHooks& hooks) {
    SeedResult out;
    const auto no = [&](std::string why) {
        out.message = std::move(why);
        return out;
    };
    std::error_code ec;
    if (!pack.ok || pack.files.empty()) return no(pack.err.empty() ? "There is no checked seed to install." : pack.err);
    if (!fs::exists(game_dir / "re7.exe", ec)) return no("The RE7 folder is not set (press the gear at the top right).");
    if (hooks.game_running && hooks.game_running()) return no(kRunning);
    const FolderLock lock(game_dir);  // (13.60)
    if (!lock.held()) return no(lock.why());
    const InstalledSeed now = installed_seed(game_dir, false);
    if (now.state == SeedState::Ours || now.state == SeedState::Broken) return no("A seed is installed already. Take it out first.");
    if (now.state == SeedState::ByHand) return no("There is a BioRand seed in the game folder already, put there by hand or by another program. Take it out the same way first.");

    size_t paks = 0;
    for (const auto& f : pack.files) paks += pak_number(f.path) >= 0 ? 1 : 0;
    const PakSlots slots = choose_pak_slots(game_dir, paks, pack.paks_apart);
    if (!slots.ok) return no(slots.why);

    Record r;
    r.state = "installing";
    r.seed = pack.seed;
    r.fingerprint = pack.fingerprint;
    r.about = pack.about;
    r.game = game_mark(game_dir);
    std::set<std::string> dirs;
    size_t k = 0;
    for (const auto& f : pack.files) {
        SeedFile t;
        t.path = pak_number(f.path) >= 0 ? pak_patch_name(slots.numbers[k++]) : f.path;
        t.size = f.size;
        t.sha = f.sha;
        if (fs::exists(under(game_dir, t.path), ec)) return no(t.path + " is in the RE7 folder already. Nothing was changed.");
        for (size_t at = t.path.rfind('/'); at != std::string::npos; at = t.path.rfind('/', at - 1)) {
            const std::string d = t.path.substr(0, at);
            if (!fs::exists(under(game_dir, d), ec)) dirs.insert(d);
            if (at == 0) break;  // (never: no path here starts with '/')
        }
        r.files.push_back(std::move(t));
    }
    r.dirs.assign(dirs.begin(), dirs.end());
    const uint64_t need = space_needed(game_dir, pack, hooks);
    if (free_on(game_dir, hooks) < need) return no(no_space(need));
    if (!save_record(game_dir, r)) return no("Nothing can be written into the RE7 folder (reframework\\data). Nothing was changed.");

    std::string why;
    for (size_t i = 0; i < r.files.size() && why.empty(); ++i) {
        const fs::path to = under(game_dir, r.files[i].path), part = fs::path(to).concat(kPart);
        if (hooks.fail_after >= 0 && i >= static_cast<size_t>(hooks.fail_after)) {
            why = "a test stopped it";
            if (hooks.die_after_fail) return no("stopped");
            break;
        }
        if (hooks.game_running && hooks.game_running()) { why = "Resident Evil 7 was started meanwhile"; break; }
        fs::create_directories(to.parent_path(), ec);
        fs::remove(part, ec);
        if (!pack.files[i].from.empty()) {  // (13.66) it lies on the disk already: a second name for the same file (no copy, never over a file that is there), so an install that is undone loses nothing
            flush_file(pack.files[i].from);  // (13.60's care for power cuts, for these too: the record must not say "in" about bytes that are only in memory)
            if (hooks.no_links) ec = std::make_error_code(std::errc::operation_not_supported);
            else fs::create_hard_link(pack.files[i].from, to, ec);
            if (!ec) continue;
            if (fs::exists(to, ec)) { why = r.files[i].path + " appeared meanwhile"; break; }
            if (free_on(game_dir, hooks) < pack.files[i].size + kSpare) { why = "there is not enough free space on the game's drive"; break; }
            fs::copy_file(pack.files[i].from, part, ec);  // (a drive that has no such links)
            if (ec) { why = r.files[i].path + " could not be written"; break; }
            flush_file(part);
        } else if (!write_bytes(part, pack.files[i].data.data(), pack.files[i].data.size())) { why = r.files[i].path + " could not be written"; break; }
        if (fs::exists(to, ec)) { why = r.files[i].path + " appeared meanwhile"; break; }
        if (!move_new(part, to)) { why = r.files[i].path + " could not be put in place"; break; }
        std::vector<uint8_t>().swap(pack.files[i].data);
    }
    if (why.empty()) {
        r.state = "in";
        if (!save_record(game_dir, r)) why = "the list of files could not be written";
    }
    if (!why.empty()) {  // back to how it was
        const TakeOut t = take_out(game_dir, r, false);
        if (t.stuck.empty() && t.changed.empty()) fs::remove(seed_record_path(game_dir), ec);
        return no("The seed was not installed: " + why + ". " + (t.stuck.empty() && t.changed.empty() ? "What was written has been taken out again." : "Some files could not be taken out again; press " + seed_remove_button() + " when the game is closed."));
    }
    out.ok = true;
    out.message = (pack.seed.empty() ? std::string("The seed") : "Seed " + pack.seed) + " is installed. Start a NEW GAME for it: saves of another seed, or of the normal game, do not fit.";
    out.lines.push_back("BioRand: seed " + (pack.seed.empty() ? "(no number)" : pack.seed) + " put in, " + std::to_string(r.files.size()) + " files, check code " + pack.fingerprint + ".");
    std::vector<std::string> pn;
    for (const auto& f : r.files) if (pak_number(f.path) >= 0) pn.push_back(f.path);
    out.lines.push_back("BioRand: patch files " + join(pn, ", ") + " (the game's own files were not touched).");
    return out;
}

static SeedResult remove_locked(const fs::path& game_dir, const SeedHooks& hooks) {  // (the caller has the lock)
    SeedResult out;
    std::error_code ec;
    Record r;
    if (!load_record(game_dir, r) || r.state == "hand") {
        out.message = "This launcher has not put a seed in, so there is nothing for it to take out.";
        return out;
    }
    if (hooks.game_running && hooks.game_running()) {
        out.message = kRunning;
        return out;
    }
    const TakeOut t = take_out(game_dir, r, r.state == "in");
    out.lines.push_back("BioRand: " + std::to_string(t.gone) + " of " + std::to_string(r.files.size()) + " files taken out.");
    for (const auto& c : t.changed) out.lines.push_back("BioRand: " + c + " was changed since it was put in, so it was left there.");
    for (const auto& c : t.aside) out.lines.push_back("BioRand: " + c + " was changed since it was put in, so it was kept beside it (its name ends in " + kAside + ").");
    for (const auto& c : t.stuck) out.lines.push_back("BioRand: " + c + " could not be deleted (is another program using it?).");
    if (!t.stuck.empty()) {  // the list is kept, so it can be tried again
        out.message = "Some files could not be deleted. Close the game and other mod programs and press " + seed_remove_button() + " again.";
        return out;
    }
    fs::remove(seed_record_path(game_dir), ec);
    out.ok = true;
    const size_t kept = t.changed.size() + t.aside.size();
    out.message = kept == 0 ? "The seed was taken out. The game is as it was before; its saves are still there, but they belong to that seed."
                                    : "The seed was taken out, except for " + std::to_string(kept) + " file(s) that something else had changed (the log has the names).";
    return out;
}

SeedResult remove_seed(const fs::path& game_dir, const SeedHooks& hooks) {
    const FolderLock lock(game_dir);  // (13.60)
    if (lock.held()) return remove_locked(game_dir, hooks);
    SeedResult out;
    out.message = lock.why();
    return out;
}

bool recover_seed(const fs::path& game_dir, const SeedHooks& hooks, SeedResult& out) {
    Record r;
    if (!load_record(game_dir, r) || r.state != "installing") return false;
    if (hooks.game_running && hooks.game_running()) return false;  // the next start of the launcher does it
    const FolderLock lock(game_dir);  // (13.60) held by somebody else: nothing was cut off, another launcher is putting it in right now
    Record now;
    if (!lock.held() || !load_record(game_dir, now) || now.state != "installing") return false;
    out = remove_locked(game_dir, hooks);
    out.lines.insert(out.lines.begin(), "BioRand: a seed was only put in half-way the last time; it is taken out again.");
    return true;
}

// ------------------------------------------------------------------ comparing

SeedNote note_of(const InstalledSeed& s) {
    if (s.state == SeedState::None) return {"none", "", ""};
    if (s.state == SeedState::Broken || s.fingerprint.empty() || (s.state == SeedState::Ours && !s.foreign_pak.empty())) return {"unread", s.seed, ""};
    return {"in", s.seed, s.fingerprint};
}

SeedMatch compare_seeds(const SeedNote& a, const SeedNote& b) {
    const bool i = a.state == "in" || a.state == "unread", they = b.state == "in" || b.state == "unread";
    if (b.state.empty()) return i ? SeedMatch::Unknown : SeedMatch::NoSeeds;
    if (!i && !they) return SeedMatch::NoSeeds;
    if (!they) return SeedMatch::OnlyMe;
    if (!i) return SeedMatch::OnlyThem;
    if (!a.seed.empty() && !b.seed.empty() && a.seed != b.seed) return SeedMatch::OtherSeed;
    if (a.fingerprint.empty() || b.fingerprint.empty()) return SeedMatch::NotChecked;
    return a.fingerprint == b.fingerprint ? SeedMatch::Same : SeedMatch::OtherFiles;
}

bool seeds_clash(SeedMatch m) { return m == SeedMatch::OnlyMe || m == SeedMatch::OnlyThem || m == SeedMatch::OtherSeed || m == SeedMatch::OtherFiles; }

std::string seed_match_text(SeedMatch m, const std::string& who, const SeedNote& a, const SeedNote& b) {
    const auto num = [](const SeedNote& n) { return n.seed.empty() ? std::string("a seed") : "seed " + n.seed; };
    switch (m) {
        case SeedMatch::NoSeeds: return {};
        case SeedMatch::Same: return who + " has the same BioRand seed as you (" + num(a) + ").";
        case SeedMatch::OnlyMe: return who + " has NO BioRand seed, you have " + num(a) + ". The host adds the seed; the others get it from the host with one click.";
        case SeedMatch::OnlyThem: return who + " has a BioRand seed (" + num(b) + ") and you have NONE. The others get it from the host with one click.";
        case SeedMatch::OtherSeed: return who + " has ANOTHER BioRand seed (" + num(b) + ", yours is " + num(a) + "). Both of you need the same ZIP.";
        case SeedMatch::OtherFiles: return who + " has the same seed number as you, but OTHER FILES (made with other settings or another BioRand version). Both of you need the same ZIP.";
        case SeedMatch::NotChecked: return "The BioRand seeds of you and " + who + " could not be compared. Make sure you both used the same ZIP.";
        case SeedMatch::Unknown: return who + "'s launcher has not said which BioRand seed they have (it may be too old for that). Make sure you both used the same ZIP.";
    }
    return {};
}

std::string seed_row_note(SeedMatch m) {
    switch (m) {
        case SeedMatch::Same: return "same seed";
        case SeedMatch::OnlyMe: return "NO SEED";
        case SeedMatch::OnlyThem: return "HAS A SEED, YOU DON'T";
        case SeedMatch::OtherSeed:
        case SeedMatch::OtherFiles: return "OTHER SEED";
        case SeedMatch::NotChecked:
        case SeedMatch::Unknown: return "seed unknown";
        case SeedMatch::NoSeeds: break;
    }
    return {};
}

std::string seed_msg_text(uint64_t whose, const SeedNote& n) { return "seed|1|" + std::to_string(whose) + "|" + n.state + "|" + n.seed + "|" + n.fingerprint; }

bool parse_seed_msg(const std::string& s, uint64_t& whose, SeedNote& n) {
    if (s.size() > 100 || !starts(s, "seed|1|")) return false;
    std::vector<std::string> f;
    for (size_t at = 7;;) {
        const size_t bar = s.find('|', at);
        f.push_back(s.substr(at, bar == std::string::npos ? std::string::npos : bar - at));
        if (bar == std::string::npos) break;
        at = bar + 1;
    }
    if (f.size() != 4 || !lobby_parse_u64(f[0], whose) || whose == 0) return false;
    if (f[1] != "none" && f[1] != "in" && f[1] != "unread") return false;
    if (f[2].size() > 20 || !std::all_of(f[2].begin(), f[2].end(), [](unsigned char c) { return std::isdigit(c) != 0; })) return false;
    if ((!f[3].empty() && f[3].size() != 16) || !std::all_of(f[3].begin(), f[3].end(), [](unsigned char c) { return std::isxdigit(c) != 0; })) return false;
    if (f[1] == "in" && f[3].empty()) return false;
    n = {f[1], f[2], f[3]};
    return true;
}

// ------------------------------------------------------------------ words

std::string seed_page_heading() { return "BioRand 7 randomizer (EXPERIMENTAL)"; }
std::string seed_page_text() {
    return "BioRand 7 shuffles the items of Resident Evil 7. It is made by the BioRand team, not by us. "
           "Playing a seed in co-op has NOT been played through yet, so expect problems and back up your saves. BioRand says it needs the game's DLC.";
}
std::string seed_site_button() { return "1. Get a seed (opens BioRand 7)"; }
std::string seed_site_note() {
    return "Only the HOST does steps 1 and 2. On the site, switch OFF: random enemies, extra enemies and random events. Then take the \"Patch\" ZIP.";
}
std::string seed_add_button() { return "2. Add seed ZIP..."; }
std::string seed_add_note() { return "Or drop the ZIP onto this window. RE7 has to be closed for it."; }
std::string seed_others_note() {
    return "3. The others get it from you: press Start, and their launchers ask them. One click there is all. Then EVERYBODY starts a NEW GAME (saves of the normal game do not fit a seed).";
}
std::string seed_remove_button() { return "Remove seed"; }

std::string seed_confirm_text(const SeedPack& p, const InstalledSeed& now) {
    std::string s = "Install BioRand " + (p.seed.empty() ? std::string("seed (the ZIP does not say its number)") : "seed " + p.seed) + "?\n\n";
    if (now.state == SeedState::Ours || now.state == SeedState::Broken) s += "The seed that is in now" + (now.seed.empty() ? std::string() : " (" + now.seed + ")") + " is taken out first.\n\n";
    s += "It shuffles: " + (p.about.shuffles.empty() ? std::string("(nothing this launcher knows)") : join(p.about.shuffles, ", ")) + ".\n";
    if (!p.about.unsupported.empty())
        s += "\nNOT SUPPORTED IN CO-OP YET, and this seed uses it: " + join(p.about.unsupported, "; ") + ". Your two games will differ there. Better: make a seed with that switched off.\n";
    s += "\n" + std::to_string(p.files.size()) + " files (" + std::to_string(p.bytes / (1024 * 1024) + 1) + " MB) go into your RE7 folder. No file of the game or of another mod is replaced, and \"" +
         seed_remove_button() + "\" takes them out again.\n\nA seed contains scripts that run in the game: only use one from BioRand's site or from somebody you trust.\n\n"
         "Everyone you play with needs this same seed: when you host, their launchers offer to get it from you. You all need a new game.";
    return s;
}
std::string seed_remove_text(const InstalledSeed& now) {
    return "Take " + (now.seed.empty() ? std::string("the seed") : "seed " + now.seed) +
           " out of your RE7 folder?\n\nOnly the files this launcher put in are deleted. Saves made with the seed stay, but they only fit that seed.";
}

}  // namespace re7mp
