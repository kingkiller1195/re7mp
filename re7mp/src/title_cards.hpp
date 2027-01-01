#pragma once
// (13.182, 1 Jan, the owner: "put the rank cards of the players in the lobby in the bottom left of the main menu") re7mp_cards.json: who is in the lobby and what their card looks like, for the game's script, which draws
// small cassettes on RE7's title screen (CFG.titlecards). Only what the lobby shows everybody anyway. No Windows in here: tests/rank_card_tests.hpp.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "rank_card.hpp"

namespace re7mp {

inline std::string card_escape(const std::string& s) {  // (a name is other people's text)
    std::string o;
    for (const char c : s) {
        if (static_cast<unsigned char>(c) < 0x20) continue;
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o;
}
// rows: "name (you)\tHost\t12 h", the way the launcher lists them; cards in the same order. The line without its time, so that a change can be told.
inline std::string title_cards_list(const std::vector<std::string>& rows, const std::vector<ShownCard>& cards) {
    std::string s = "[";
    for (size_t i = 0; i < rows.size() && i < 4; ++i) {
        const size_t tab = rows[i].find('\t');
        std::string name = rows[i].substr(0, tab);
        const std::string you = " (you)";
        if (name.size() > you.size() && name.compare(name.size() - you.size(), you.size(), you) == 0) name.resize(name.size() - you.size());
        const bool host = tab != std::string::npos && rows[i].compare(tab + 1, 4, "Host") == 0;
        const ShownCard c = i < cards.size() ? cards[i] : ShownCard{};
        std::string rank = c.have ? rank_name(c.rank) : "";
        if (c.have)
            for (const auto& k : c.worn)
                for (const auto& b : badges())
                    if (k == b.key) { rank += std::string(", ") + b.name; break; }
        s += std::string(i ? "," : "") + "{\"name\":\"" + card_escape(name) + "\",\"host\":" + (host ? "true" : "false") + ",\"rank\":\"" + card_escape(rank) + "\",\"body\":" + std::to_string(c.tape.body) +
             ",\"label\":" + std::to_string(c.tape.label) + ",\"stripe\":" + std::to_string(c.tape.stripe) + "}";
    }
    return s + "]";
}
// Written beside it and then put in its place: the script never reads half of it.
inline bool write_title_cards(const std::filesystem::path& file, const std::string& list, int64_t unix_seconds) {
    std::error_code ec;
    std::filesystem::path part = file;
    part += ".part";
    {
        std::ofstream f(part, std::ios::binary | std::ios::trunc);
        f << "{\"time\":" << unix_seconds << ",\"cards\":" << list << "}\n";
        if (!f.good()) return false;
    }
    std::filesystem::rename(part, file, ec);
    if (ec) std::filesystem::remove(part, ec);
    return !ec;
}

}  // namespace re7mp
