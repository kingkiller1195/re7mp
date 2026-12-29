#pragma once
// (13.133, 29 Dec, the owner: "I also think I should have a special one, me being the creator") THE CREATOR'S PASS: re7mp_creator.txt beside the launcher holds a signature (ECDSA P-256, hex) over this
// account's Steam ID. Whoever sees the card checks it against the ID the Steam link itself reports, so a copied pass is worth nothing on another account. No Steam ID is in the code; the private key is
// with the creator only. Over an IP address there is no Steam ID to check: nobody is shown as the creator there but on their own screen.
#include <cstdint>
#include <string>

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

bool pass_good(uint64_t steam_id, const std::string& pass);  // creator_pass.cpp; false where Windows' own crypto is not there

}  // namespace re7mp
