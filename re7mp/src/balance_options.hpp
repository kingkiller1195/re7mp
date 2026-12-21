#pragma once
// "Co-op balancing" (13.23, EXPERIMENTAL): the choices on re7mp.exe's balancing page, written to re7mp_balance.json in the game's reframework/data folder:
//   {"on":true,"enemies":1,"bosses":2,"seq":1731310000123}
//   on        false: the game's own numbers, whatever the others say
//   enemies   0 Normal, 1 Hard, 2 Very hard; bosses: the same, used while a boss is near one of the players
// The script (CFG.bal) reads it every 2 s and applies it when "seq" is new. Only the host's file counts. Same way of writing as death_options.hpp.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "death_options.hpp"  // death_options_seq_now
#include "json_mini.hpp"

namespace re7mp {

constexpr const char* kBalanceSteps[] = {"Normal", "Hard", "Very hard"};

struct BalanceOptions {
    bool on = false;
    int enemies = 1;
    int bosses = 1;
    bool operator==(const BalanceOptions& o) const { return on == o.on && enemies == o.enemies && bosses == o.bosses; }
};

inline BalanceOptions balance_clean(BalanceOptions o) {
    if (o.enemies < 0 || o.enemies > 2) o.enemies = 0;
    if (o.bosses < 0 || o.bosses > 2) o.bosses = 0;
    return o;
}

inline std::filesystem::path balance_file(const std::filesystem::path& data_dir) { return data_dir / "re7mp_balance.json"; }

inline bool read_balance(const std::filesystem::path& data_dir, BalanceOptions& o, uint64_t& seq) {
    std::ifstream f(balance_file(data_dir), std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    mini::Value v;
    if (!mini::parse(ss.str(), v) || v.type != mini::Value::Type::Obj) return false;
    const auto* on = v.get("on");
    if (!on || on->type != mini::Value::Type::Bool) return false;
    auto num = [&](const char* key) { const auto* n = v.get(key); return n && n->type == mini::Value::Type::Num ? n->num : 0.0; };
    o = balance_clean(BalanceOptions{on->b, static_cast<int>(num("enemies")), static_cast<int>(num("bosses"))});
    seq = num("seq") > 0 ? static_cast<uint64_t>(num("seq")) : 0;
    return true;
}

// Makes the file say this; nothing is written when it already does. False: the folder can't be written.
inline bool sync_balance(const std::filesystem::path& data_dir, const BalanceOptions& raw, bool* wrote = nullptr) {
    if (wrote) *wrote = false;
    const BalanceOptions want = balance_clean(raw);
    BalanceOptions have;
    uint64_t old_seq = 0;
    const bool had = read_balance(data_dir, have, old_seq);
    if (had && have == want) return true;
    uint64_t seq = death_options_seq_now();
    if (had && seq <= old_seq) seq = old_seq + 1;
    std::error_code ec;
    std::filesystem::create_directories(data_dir, ec);
    const auto tmp = data_dir / "re7mp_balance.tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        char buf[120];
        std::snprintf(buf, sizeof(buf), "{\"on\":%s,\"enemies\":%d,\"bosses\":%d,\"seq\":%llu}\n", want.on ? "true" : "false", want.enemies, want.bosses, static_cast<unsigned long long>(seq));
        f << buf;
        if (!f) return false;
    }
    std::filesystem::rename(tmp, balance_file(data_dir), ec);
    if (ec) return false;
    if (wrote) *wrote = true;
    return true;
}

}  // namespace re7mp
