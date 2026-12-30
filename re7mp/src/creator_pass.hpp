#pragma once
// (13.133, 29 Dec, the owner: "I also think I should have a special one, me being the creator") THE CREATOR'S PASS: re7mp_creator.txt beside the launcher holds a signature (ECDSA P-256, hex) over this
// account's Steam ID. Whoever sees the card checks it against the ID the Steam link itself reports, so a copied pass is worth nothing on another account. No Steam ID is in the code; the private key is
// with the creator only. Over an IP address there is no Steam ID to check: nobody is shown as the creator there but on their own screen.
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "lobby.hpp"  // lobby_parse_u64

namespace re7mp {

constexpr size_t kPassLen = 128;
inline bool pass_shape(const std::string& s) {
    if (s.size() != kPassLen) return false;
    for (const char c : s) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
// "own|1|<id of the player>|<pass>", launcher to launcher, with the rank cards and by their rules
constexpr uint16_t kMsgPass = 65010;
inline std::string pass_text(uint64_t id, const std::string& pass) { return "own|1|" + std::to_string(id) + "|" + pass; }
inline bool parse_pass(const std::string& s, uint64_t& id, std::string& pass) {
    if (s.compare(0, 6, "own|1|") != 0) return false;
    const size_t bar = s.find('|', 6);
    if (bar == std::string::npos || !lobby_parse_u64(s.substr(6, bar - 6), id) || id == 0 || !pass_shape(s.substr(bar + 1))) return false;
    pass = s.substr(bar + 1);
    return true;
}

// (13.134, the owner: "but anyone could use my name in the name section") IS THIS THE CREATOR'S NAME, or made to look like it? Capitals, signs between the letters, 1 for i or l, 3 for e and so on, the same letters
// of other alphabets, something before or after it, and one letter more, less or other. The first half alone is a name many people have: that one is free.
inline std::string name_bones(const std::string& name) {
    static const struct { uint32_t cp; char c; } alike[] = {{0x430, 'a'}, {0x410, 'a'}, {0x435, 'e'}, {0x415, 'e'}, {0x451, 'e'}, {0x456, 'i'}, {0x406, 'i'}, {0x43A, 'k'}, {0x41A, 'k'}, {0x138, 'k'}, {0x3BA, 'k'}, {0x39A, 'k'}, {0x3B9, 'i'}, {0x399, 'i'},
        {0x3B5, 'e'}, {0x395, 'e'}, {0x131, 'i'}, {0x142, 'i'}, {0x141, 'i'}, {0x4CF, 'i'}, {0x4C0, 'i'}, {0x43F, 'n'}, {0x578, 'n'}, {0x261, 'g'}, {0x455, 's'}, {0x433, 'r'}};
    std::string o;
    for (size_t i = 0; i < name.size();) {
        const auto b = static_cast<unsigned char>(name[i]);
        const size_t len = b < 0x80 ? 1 : b < 0xE0 ? 2 : b < 0xF0 ? 3 : 4;
        uint32_t cp = len == 1 ? b : b & (0x7Fu >> len);
        for (size_t k = 1; k < len && i + k < name.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(name[i + k]) & 0x3Fu);
        i += len;
        if (cp >= 0xFF01 && cp <= 0xFF5E) cp -= 0xFEE0;  // the wide letters
        if (cp >= 'A' && cp <= 'Z') cp += 32;
        char c = 0;
        if (cp < 0x80) c = static_cast<char>(cp);
        else if ((cp >= 0xE8 && cp <= 0xEB) || (cp >= 0xC8 && cp <= 0xCB)) c = 'e';
        else if ((cp >= 0xEC && cp <= 0xEF) || (cp >= 0xCC && cp <= 0xCF)) c = 'i';
        else if (cp == 0xF1 || cp == 0xD1) c = 'n';
        else for (const auto& a : alike) if (a.cp == cp) c = a.c;
        switch (c) {
            case 'l': case '1': case '|': case '!': c = 'i'; break;
            case '0': c = 'o'; break;
            case '3': c = 'e'; break;
            case '4': case '@': c = 'a'; break;
            case '5': case '$': c = 's'; break;
            default: break;
        }
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c;
    }
    return o;
}
inline bool creators_name(const std::string& name) {
    static const std::string real = name_bones("kingkiller1195");  // (it is in the window's credit line)
    const std::string n = name_bones(name);
    std::vector<int> row(real.size() + 1);  // the fewest changes from some part of the name to the real one
    for (size_t j = 0; j <= real.size(); ++j) row[j] = static_cast<int>(j);
    int best = row.back();
    for (const char c : n) {
        int left = row[0] = 0, over = 0;
        for (size_t j = 1; j <= real.size(); ++j) {
            const int up = row[j];
            left = row[j] = std::min({up + 1, left + 1, over + (c == real[j - 1] ? 0 : 1)});
            over = up;
        }
        best = std::min(best, row.back());
    }
    return best <= 1;
}

// (13.140, the owner to the maker of the RE8 co-op mod: "Do you want me to make one for 8 and give you one?") WHOSE PASS IS IT: 0 = not good for this account, 1 = the creator of this mod, 2 = the creator of RE8 co-op.
// The same private key signs both (tools/make_pass.py), over other words, so one can never pass for the other.
constexpr int kPassNone = 0, kPassCreator = 1, kPassRe8 = 2;
// (13.152, the owner: "I also want a custom tester role that gives the badges like mine does since I can give these to my testers") 3 = a tester: every badge and what the points open, a title and a silver star of its own.
// Not the Master tape, not the creator's name, not the locked characters. A launcher older than 13.152 does not know the kind and shows them like anybody else.
constexpr int kPassTester = 3;
inline bool pass_is_creator(int kind) { return kind == kPassCreator || kind == kPassRe8; }
bool signature_good(const std::string& public_hex, const std::string& text, const std::string& sig_hex);
int pass_kind(uint64_t steam_id, const std::string& pass);
inline bool pass_good(uint64_t steam_id, const std::string& pass) { return pass_kind(steam_id, pass) == kPassCreator; }  // who may use the creator's name
inline const char* pass_title(int kind) { return kind == kPassCreator ? "Creator" : kind == kPassRe8 ? "RE8 creator" : kind == kPassTester ? "Tester" : ""; }

}  // namespace re7mp
