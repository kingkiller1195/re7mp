#pragma once
// (12.118) BUG REPORTS from the launcher: one zip per player with the note and the files the developer asks for, so nobody has to find
// reframework\data\re7mp by hand. The player who files it writes a note; their launcher tells the other player's launcher (kMsgBug, exe to exe,
// a short message: the report's id and the start of the note), and that launcher makes its own zip with the same id, so the two can be matched.
// The zips are "stored" (not compressed): the format is simple enough to write here without a library, and every unzip tool reads it.
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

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

}  // namespace re7mp
