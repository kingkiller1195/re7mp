#include "local_coop.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>

#include "character.hpp"

namespace re7mp {
namespace fs = std::filesystem;
namespace {

const char* const kMarker = "molded_together_player_copy.txt";
// (13.199: not re7mp_char.json, the character: each player has their own, sync_local_character)
const char* const kOptions[] = {"re7mp_death.json", "re7mp_healthbars.json", "re7mp_bossbar.json", "re7mp_speedrun.json", "re7mp_story.json", "re7mp_enemysync.json", "re7mp_balance.json", "re7mp_channel.json"};

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

enum class How { Skip, Link, Copy, CopyOnce };
How how_top(const fs::path& f) {
    const std::string n = lower(f.filename().u8string()), e = lower(f.extension().u8string());
    if (e == ".pak" || n == "re7.exe") return How::Link;
    if (e == ".md" || e == ".cmd" || e == ".ps1" || e == ".bat" || e == ".dmp" || e == ".bak" || e == ".log" || e == ".hpp") return How::Skip;
    if (starts(n, "re2_framework_log") || starts(n, "reframework_") || n == "il2cpp_dump.json" || n == "steam_appid.txt") return How::Skip;
    if (n == "openvr_api.dll" || n == "openxr_loader.dll" || starts(n, "delete_openvr")) return How::Skip;  // no VR in local co-op
    if (n == "re7_config.ini" || e == ".ini" || e == ".cache2" || n == "re2_fw_config.txt") return How::CopyOnce;  // the copy's own from then on
    return How::Copy;
}

struct Work {
    LocalPrepared& r;
    bool fail(const std::string& what, const fs::path& f, const std::error_code& ec) {
        r.why = what + " " + f.filename().u8string() + (ec ? " (" + ec.message() + ")" : std::string());
        return false;
    }
    bool link(const fs::path& from, const fs::path& to) {
        std::error_code ec;
        if (fs::exists(to, ec) && fs::equivalent(from, to, ec) && !ec) return true;
        ec.clear();
        fs::remove(to, ec);
        if (ec) return fail("could not replace", to, ec);
        fs::create_hard_link(from, to, ec);
        if (ec) return fail("could not link", from, ec);
        ++r.linked;
        return true;
    }
    bool copy(const fs::path& from, const fs::path& to, bool once) {
        std::error_code ec, e2;
        const bool there = fs::exists(to, ec);
        const bool linked = there && fs::equivalent(from, to, ec);  // (never written through)
        if (there && once && !linked) return true;
        const auto when = fs::last_write_time(from, ec);
        if (there && !linked && fs::file_size(from, ec) == fs::file_size(to, e2) && fs::last_write_time(to, e2) == when) return true;
        ec.clear();
        fs::remove(to, ec);
        if (ec) return fail("could not replace", to, ec);
        fs::copy_file(from, to, ec);
        if (ec) return fail("could not copy", from, ec);
        fs::last_write_time(to, when, e2);
        ++r.copied;
        return true;
    }
    // everything under `from`, and nothing else: what is gone there goes here too
    bool mirror(const fs::path& from, const fs::path& to, bool links, const std::set<std::string>& skip = {}) {
        std::error_code ec;
        if (!fs::is_directory(from, ec)) {
            ec.clear();
            fs::remove_all(to, ec);
            return true;
        }
        fs::create_directories(to, ec);
        if (ec) return fail("could not make the folder", to, ec);
        std::set<std::string> want;
        for (const auto& e : fs::directory_iterator(from, ec)) {
            const std::string n = lower(e.path().filename().u8string());
            if (skip.count(n)) continue;
            want.insert(n);
            const fs::path t = to / e.path().filename();
            if (e.is_directory()) {
                if (!mirror(e.path(), t, links, skip)) return false;
            } else if (e.is_regular_file()) {
                if (!(links ? link(e.path(), t) : copy(e.path(), t, false))) return false;
            }
        }
        if (ec) return fail("could not read the folder", from, ec);
        std::vector<fs::path> gone;
        for (const auto& e : fs::directory_iterator(to, ec))
            if (!want.count(lower(e.path().filename().u8string()))) gone.push_back(e.path());
        for (const auto& p : gone) {
            fs::remove_all(p, ec);
            if (!ec) ++r.removed;
        }
        return true;
    }
};

std::string read_whole(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

bool write_text(const fs::path& p, const std::string& t) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << t;
    f.close();
    return static_cast<bool>(f);
}

}  // namespace

double page_file_growth_gb(double ram, double page_file, double drive, double drive_free) {
    const double most = (std::min)(3.0 * ram, drive / 8.0);
    return (std::max)(0.0, (std::min)(most - page_file, drive_free - 4.0));  // (the drive is not filled to the brim)
}

fs::path local_copy_dir(const fs::path& game, int player) {
    fs::path g = game;
    if (g.filename().empty()) g = g.parent_path();
    return g.parent_path() / ("RE7 Molded Together - player " + std::to_string(player));
}

std::string local_save_name(int player) { return "win64_save_local" + std::to_string(player); }

LocalPrepared prepare_local_copy(const fs::path& game, int player) {
    LocalPrepared r;
    std::error_code ec;
    if (player < 1 || player > kLocalMax) { r.why = "there is no player " + std::to_string(player); return r; }
    if (!fs::is_regular_file(game / "re7.exe", ec)) { r.why = "re7.exe is not in the RE7 folder"; return r; }
    const fs::path dir = local_copy_dir(game, player);
    if (fs::exists(dir, ec)) {
        if (!fs::is_regular_file(dir / kMarker, ec)) {
            r.why = "the folder \"" + dir.filename().u8string() + "\" was not made by this launcher, so it is left alone. Move or rename it";
            return r;
        }
    } else {
        fs::create_directories(dir, ec);
        if (ec) { r.why = "could not make the folder " + dir.u8string() + " (" + ec.message() + ")"; return r; }
        if (!write_text(dir / kMarker, "Made by the Molded Together Launcher for local co-op (player " + std::to_string(player) +
                                           ").\r\nThe big files are shared with the real game's folder. This whole folder can be deleted: the real game stays as it is.\r\n")) {
            r.why = "could not write into " + dir.u8string();
            return r;
        }
        r.made = true;
    }
    Work w{r};
    std::set<std::string> paks;
    for (const auto& e : fs::directory_iterator(game, ec)) {
        if (!e.is_regular_file()) continue;
        const How how = how_top(e.path());
        const fs::path to = dir / e.path().filename();
        if (how == How::Skip) continue;
        if (how == How::Link) {
            paks.insert(lower(e.path().filename().u8string()));
            if (!w.link(e.path(), to)) {
                r.why += ". Local co-op needs the RE7 folder on a normal Windows drive (NTFS)";
                return r;
            }
        } else if (!w.copy(e.path(), to, how == How::CopyOnce)) return r;
    }
    if (ec) { r.why = "could not read the RE7 folder (" + ec.message() + ")"; return r; }
    {  // a .pak that is gone from the real folder (a BioRand seed that was taken out)
        std::vector<fs::path> gone;
        for (const auto& e : fs::directory_iterator(dir, ec))
            if (lower(e.path().extension().u8string()) == ".pak" && !paks.count(lower(e.path().filename().u8string()))) gone.push_back(e.path());
        for (const auto& p : gone) if (fs::remove(p, ec)) ++r.removed;
    }
    if (!w.mirror(game / "natives", dir / "natives", true)) return r;
    if (!w.mirror(game / "dlc", dir / "dlc", true)) return r;  // (13.95) Banned Footage and the others: without it the copies had no Extra Content
    if (!w.mirror(game / "D3D12", dir / "D3D12", false)) return r;
    const fs::path rf = game / "reframework", rt = dir / "reframework";
    if (!w.mirror(rf / "autorun", rt / "autorun", false, {"re7mp_probe.lua", "re7mp_vr.lua"})) return r;
    if (!w.mirror(rf / "plugins", rt / "plugins", false)) return r;
    if (!w.mirror(rf / "fonts", rt / "fonts", false)) return r;
    const fs::path df = rf / "data", dt = rt / "data";
    fs::create_directories(dt / "re7mp", ec);
    for (const char* n : kOptions)
        if (fs::is_regular_file(df / n, ec) && !w.copy(df / n, dt / n, false)) return r;
    for (const auto& e : fs::directory_iterator(df / "re7mp", ec)) {
        const std::string n = lower(e.path().filename().u8string());
        const bool ours = n == "defaults.json" || n == "models.json" || n == "model_status.json" || n == "motion_banks.json" || n == "motlists.json" || n == "enemy_clips.json" ||
                          n == "modpack.json" || starts(n, "rest_");
        if (!e.is_regular_file() || (!ours && n != "settings.json")) continue;
        if (!w.copy(e.path(), dt / "re7mp" / e.path().filename(), n == "settings.json")) return r;
    }
    if (!write_text(dir / "steam_appid.txt", "418370")) { r.why = "could not write steam_appid.txt"; return r; }
    // the copy's own graphics settings: a plain window that can be put anywhere; low textures only the first time, so a player can raise them
    std::ifstream in(dir / "re7_config.ini", std::ios::binary);
    if (in) {
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();
        std::map<std::string, std::string> v = {{"NormalWindowResolution", "(1280.000000,720.000000)"}, {"WindowMode", "Normal"}, {"FullScreenMode", "false"}, {"VSync", "false"}, {"FramerateSetting", "FIX60"}};
        if (r.made) {
            for (const char* k : {"TextureQuality", "MeshQuality", "ShadowQuality", "TransparentBufferQuality"}) v[k] = "LOW";
            v["ShadowCacheEnable"] = "false";
            v["StreamingVRAMSizeLow"] = "262144000";
            v["RayTracingQuality"] = v["RayTracingAOSetting"] = "OFF";
        }
        const std::string now = set_ini_keys(text, v);
        if (now != text && !write_text(dir / "re7_config.ini", now)) { r.why = "could not write the copy's re7_config.ini"; return r; }
    }
    {  // REFramework opens its menu at every start unless it "remembers": it would lie over both games and take their input. Insert still opens it.
        const fs::path cfg = dir / "re2_fw_config.txt";
        std::string text = read_whole(cfg);
        const std::map<std::string, std::string> v = {{"REFrameworkConfig_RememberMenuState", "true"}, {"REFrameworkConfig_MenuOpen", "false"}};
        std::string now = set_ini_keys(text, v);
        for (const auto& kv : v)
            if (now.find(kv.first + "=") == std::string::npos) now += (now.empty() || now.back() == '\n' ? "" : "\n") + kv.first + "=" + kv.second + "\n";
        if (now != text && !write_text(cfg, now)) { r.why = "could not write the copy's re2_fw_config.txt"; return r; }
    }
    r.ok = true;
    return r;
}

void refresh_local_options(const fs::path& game, int player) {
    const fs::path dir = local_copy_dir(game, player);
    if (!is_local_copy(dir)) return;
    std::error_code ec;
    LocalPrepared r;
    Work w{r};
    for (const char* n : kOptions) {
        const fs::path from = game / "reframework" / "data" / n;
        if (fs::is_regular_file(from, ec)) w.copy(from, dir / "reframework" / "data" / n, false);  // (a file the script reads right now is tried again next time)
    }
}

std::vector<int> local_report_copies(const fs::path& game, int local_players, bool online) {
    std::vector<int> out;
    if (local_players > 0) {
        for (int p = 1; p <= std::min(local_players, kLocalMax); ++p) out.push_back(p);
        return out;
    }
    if (online) return out;
    const auto written = [](const fs::path& dir) {
        std::error_code ec;
        const auto t = fs::last_write_time(dir / "reframework" / "data" / "re7mp" / "debug.json", ec);
        return ec ? fs::file_time_type::min() : t;
    };
    auto newest = fs::file_time_type::min();
    fs::file_time_type at[kLocalMax + 1];
    for (int p = 1; p <= kLocalMax; ++p) newest = std::max(newest, at[p] = is_local_copy(local_copy_dir(game, p)) ? written(local_copy_dir(game, p)) : fs::file_time_type::min());
    if (newest == fs::file_time_type::min() || newest <= written(game)) return out;
    for (int p = 1; p <= kLocalMax; ++p) if (at[p] != fs::file_time_type::min() && newest - at[p] < std::chrono::minutes(15)) out.push_back(p);
    return out;
}

bool sync_local_character(const fs::path& game, int player, const std::string& key, bool creator, const std::string& mine, bool* wrote) {
    if (wrote) *wrote = false;
    const fs::path dir = local_copy_dir(game, player);
    return is_local_copy(dir) && sync_character_choice(dir / "reframework" / "data", key, wrote, creator, mine);
}

bool is_local_copy(const fs::path& dir) {
    std::error_code ec;
    return fs::is_regular_file(dir / kMarker, ec);
}

std::string set_ini_keys(const std::string& text, const std::map<std::string, std::string>& values) {
    std::string out;
    size_t at = 0;
    while (at < text.size()) {
        size_t end = text.find('\n', at);
        const bool nl = end != std::string::npos;
        if (!nl) end = text.size();
        std::string line = text.substr(at, end - at);
        const bool cr = !line.empty() && line.back() == '\r';
        if (cr) line.pop_back();
        const size_t eq = line.find('=');
        if (eq != std::string::npos) {
            const auto it = values.find(line.substr(0, eq));
            if (it != values.end()) line = it->first + "=" + it->second;
        }
        out += line;
        if (cr) out += '\r';
        if (nl) out += '\n';
        at = end + 1;
    }
    return out;
}

// (13.95, the owner, 24 Dec: "the host/player one has the bigger window with vertical/horizontal so the space doesnt get wasted") Three: player 1 has half, 2 and 3 a quarter each.
// (13.995, the owner, 25 Dec: "4 players must be equally divided amongst the screen") Four: a quarter each, 1 and 2 above, 3 and 4 below, whichever way the split is set. The last one in a row or column takes the odd pixels.
std::vector<LocalRect> local_rects(LocalLayout layout, const std::vector<LocalRect>& screens, int players) {
    std::vector<LocalRect> out;
    if (screens.empty() || players < 1) return out;
    const auto row = [&out](const LocalRect& s, int n, bool down) {  // n equal ones, below or beside each other
        for (int i = 0; i < n; ++i) {
            const int a = (down ? s.h : s.w) * i / n, b = (down ? s.h : s.w) * (i + 1) / n;
            out.push_back(down ? LocalRect{s.x, s.y + a, s.w, b - a} : LocalRect{s.x + a, s.y, b - a, s.h});
        }
    };
    const auto share = [&](const LocalRect& s, int n, bool top) {
        if (n <= 2) return row(s, n, top);
        const int big = (top ? s.h : s.w) / 2;
        if (n == 4) {
            row(LocalRect{s.x, s.y, s.w, s.h / 2}, 2, false);
            return row(LocalRect{s.x, s.y + s.h / 2, s.w, s.h - s.h / 2}, 2, false);
        }
        out.push_back(top ? LocalRect{s.x, s.y, s.w, big} : LocalRect{s.x, s.y, big, s.h});
        row(top ? LocalRect{s.x, s.y + big, s.w, s.h - big} : LocalRect{s.x + big, s.y, s.w - big, s.h}, n - 1, !top);
    };
    if (layout == LocalLayout::Screens && screens.size() > 1) {  // player 1 keeps a screen alone; the others have one each while there are enough, then they share, side by side
        out.push_back(screens[0]);
        const int others = players - 1, n = static_cast<int>(screens.size()) - 1;
        std::vector<LocalRect> put(static_cast<size_t>(others > 0 ? others : 0));
        for (int s = 0; s < n && s < others; ++s) {
            out.resize(1);
            row(screens[static_cast<size_t>(s) + 1], (others - s + n - 1) / n, false);
            for (size_t k = 1; k < out.size(); ++k) put[static_cast<size_t>(s) + (k - 1) * static_cast<size_t>(n)] = out[k];
        }
        out.resize(1);
        out.insert(out.end(), put.begin(), put.end());
        return out;
    }
    share(screens[0], players, layout == LocalLayout::TopBottom);
    return out;
}

std::string local_word(const fs::path& file, const std::string& word, int player, int64_t since) {
    std::ifstream in(file, std::ios::binary);
    const std::string t((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto after = [&](const std::string& key) -> std::string {  // the value behind "key":, without quotes
        size_t at = t.find("\"" + key + "\"");
        if (at == std::string::npos || (at = t.find(':', at)) == std::string::npos) return {};
        at = t.find_first_not_of(" \t\r\n\"", at + 1);
        if (at == std::string::npos) return {};
        return t.substr(at, t.find_first_of("\",}\r\n ", at) - at);
    };
    if (std::atoll(after("time").c_str()) < since || std::atoi(after("player").c_str()) != player) return {};
    return after(word);
}

std::string read_local_scene(const fs::path& data_dir, int player, int64_t unix_now, int64_t& for_ms) {
    const fs::path f = data_dir / "re7mp_local_scene.json";
    for_ms = 0;
    std::string id = local_word(f, "scene", player, unix_now - 3);
    if (id.empty() || id == "none" || id.size() > 24) return {};
    for (const char c : id) if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') return {};
    for_ms = static_cast<int64_t>(std::clamp(std::atof(local_word(f, "for_s", player, unix_now - 3).c_str()), 0.0, 3600.0) * 1000);
    return id;
}

int local_scene_to_show(const std::vector<LocalScene>& players, int showing) {
    if (players.size() < 2 || players[0].id.empty()) return 0;
    for (const auto& p : players) if (p.id != players[0].id) return 0;
    if (showing >= 1 && showing <= static_cast<int>(players.size())) return showing;
    int64_t first = players[0].began;
    for (const auto& p : players) first = std::min(first, p.began);
    for (size_t i = 0; i < players.size(); ++i) if (players[i].began - first <= kSameStartMs) return static_cast<int>(i) + 1;
    return 0;
}

bool write_local_show(const fs::path& data_dir, int player, int64_t unix_seconds) {
    const fs::path tmp = data_dir / "re7mp_local_show.tmp";
    if (!write_text(tmp, "{\"show\":" + std::to_string(player) + ",\"time\":" + std::to_string(unix_seconds) + "}\n")) return false;
    std::error_code ec;
    fs::rename(tmp, data_dir / "re7mp_local_show.json", ec);  // fails while the script reads it; the next one comes within a second
    return !ec;
}

LocalRect around(const std::vector<LocalRect>& rects) {
    if (rects.empty()) return {};
    int l = rects[0].x, t = rects[0].y, r = l + rects[0].w, b = t + rects[0].h;
    for (const auto& q : rects) l = std::min(l, q.x), t = std::min(t, q.y), r = std::max(r, q.x + q.w), b = std::max(b, q.y + q.h);
    return {l, t, r - l, b - t};
}

LocalRect shared_picture(const LocalRect& a) {
    const int w = std::min(a.w, static_cast<int>(static_cast<int64_t>(a.h) * 16 / 9)), h = std::min(a.h, static_cast<int>((static_cast<int64_t>(a.w) * 9 + 15) / 16));
    return {a.x + (a.w - w) / 2, a.y + (a.h - h) / 2, w, h};
}

std::string local_ready(const fs::path& data_dir, int player, int64_t since) { return local_word(data_dir / "re7mp_local_ready.json", "save", player, since); }

bool write_local_flag(const fs::path& data_dir, int player, int players, bool keyboard, int pad, const std::string& pad_name, int64_t unix_seconds, int fps, bool light) {
    std::error_code ec;
    fs::create_directories(data_dir, ec);
    const fs::path tmp = data_dir / "re7mp_local.tmp";
    std::ostringstream o;
    o << "{\"player\":" << player << ",\"players\":" << players << ",\"keyboard\":" << (keyboard ? "true" : "false") << ",\"pad\":" << pad << ",\"pad_name\":\"" << pad_name << "\"" << ",\"save\":\"" << local_save_name(player) << "\"";
    if (fps > 0) o << ",\"fps\":" << fps << ",\"light\":" << (light ? "true" : "false");  // (13.994)
    o << ",\"time\":" << unix_seconds << "}\n";
    if (!write_text(tmp, o.str())) return false;
    fs::rename(tmp, data_dir / "re7mp_local.json", ec);  // fails while the script reads it; the next one is 2 s away
    return !ec;
}

}  // namespace re7mp
