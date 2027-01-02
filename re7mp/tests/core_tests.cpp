// Core tests: no game or GUI needed. Build target: re7mp_tests
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <functional>
#include <map>
#include <cstring>
#include <memory>
#include <mutex>
#include <deque>
#include <set>
#include <regex>
#include <sstream>
#include <thread>
#include <tuple>

#include "../src/bug_report.hpp"
#include "../src/report_clean.hpp"
#include "bot_logic.hpp"
#include "bridge.hpp"
#include "character.hpp"
#include "character_card.hpp"
#include "engine.hpp"
#include "game_locator.hpp"
#include "json_mini.hpp"
#include "recorder.hpp"  // (13.9998)
#include "crash_summary.hpp"  // (13.103)
#include "watchdog.hpp"  // (13.103)
#include "packet.hpp"
#include "save_resign.hpp"
#include "save_sync.hpp"
#include "coop_folder.hpp"
#include "local_coop.hpp"
#include "ip_link.hpp"
#include "local_link.hpp"
#include "local_pads.hpp"
#include "steam_api.hpp"
#include "player_name.hpp"
#include "steam_transport.hpp"
#include "story_sync.hpp"
#include "start_options.hpp"  // (12.31, 16:33)
#include "smooth_shapes.hpp"  // (12.31, 16:55)
#include "enemy_sync.hpp"
#include "health_bars.hpp"
#include "balance_options.hpp"
#include "biorand_seed.hpp"  // (13.55)
#include "death_options.hpp"
#include "alpha_channel.hpp"
#include "future_ui.hpp"
#include "ui_theme.hpp"
#include "updater.hpp"
#include "installer.hpp"
#include "re8_coop.hpp"  // (12.31, 29 Nov)
#include "other_mods.hpp"  // (13.999994)
#include "invite.hpp"
#include "version.hpp"
#include "title_cards.hpp"  // (13.182)
#include "update_ask.hpp"  // (13.136)
#include "zip_extract.hpp"

namespace fs = std::filesystem;
using namespace re7mp;
using std::chrono::milliseconds;

static int g_failed = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
            ++g_failed;                                                 \
        }                                                               \
    } while (0)

static void write_text(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary | std::ios::trunc) << s;
}
// (13.22) The engine rewrites its *_in.json files in place (12.135, bridge.hpp), so a read can land in the middle of a write and find the file empty or cut short. The game script takes that as
// "nothing new" and reads again; a test that did not failed by chance, and stopped the releases of alpha 12 and 14. An unfinished file (it does not end in "}") is read again for up to 0.2 s.
static std::string read_text(const fs::path& p) {
    const std::string name = p.filename().string();
    const bool rewritten = name.size() > 8 && name.compare(name.size() - 8, 8, "_in.json") == 0;
    for (int n = 0;; ++n) {
        std::ifstream f(p, std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        const std::string t = ss.str();
        const size_t last = t.find_last_not_of(" \r\n\t");
        if (!rewritten || !f.is_open() || n >= 40 || (last != std::string::npos && t[last] == '}')) return t;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}
static bool json_num(const std::string& t, const char* key, double& out) {
    std::smatch m;
    std::regex re(std::string("\"") + key + "\"\\s*:\\s*(-?[0-9.]+)");
    if (!std::regex_search(t, m, re)) return false;
    out = std::stod(m[1].str());
    return true;
}
static bool json_str(const std::string& t, const char* key, std::string& out) {
    std::smatch m;
    std::regex re(std::string("\"") + key + "\"\\s*:\\s*\"((?:[^\"\\\\]|\\\\.)*)\"");
    if (!std::regex_search(t, m, re)) return false;
    out = m[1].str();
    return true;
}
static int count_lines(const std::vector<std::string>& log, const std::string& needle) {
    int n = 0;
    for (auto& l : log) n += l.find(needle) != std::string::npos;
    return n;
}

// ---------------------------------------------------------------------------------------------

static void test_packets() {
    auto p = make_position(7, 9, 1.f, 2.f, 3.f, 0.f, 0.5f, 0.f, 0.8f, kFlagReady | (2 << 1) | kFlagSeesReady);
    PositionPacket q;
    CHECK(decode_position(&p, sizeof(p), q));
    CHECK(sizeof(p) == 46 && (q.flags & kFlagReady) && flag_difficulty(q.flags) == 2 && (q.flags & kFlagSeesReady) &&
          !(q.flags & kFlagGo));
    CHECK(q.h.session == 7 && q.seq == 9 && q.x == 1.f && q.z == 3.f && q.qy == 0.5f && q.qw == 0.8f);
    CHECK(!decode_position(&p, sizeof(p) - 1, q));
    auto bad = p;
    bad.h.magic = 0;
    CHECK(!decode_position(&bad, sizeof(bad), q));
    bad = p;
    bad.h.version = 2;  // old protocol
    CHECK(!decode_position(&bad, sizeof(bad), q));
    bad = p;
    bad.qw = std::nanf("");
    CHECK(!decode_position(&bad, sizeof(bad), q));
    CHECK(peek_type(&p, sizeof(p)) == static_cast<int>(PacketType::Position));
    CHECK(peek_type("hello", 5) == -1);

    // Names
    std::string out;
    auto np = make_name(1, "  Alice  ");
    CHECK(decode_name(&np, sizeof(np), out) && out == "Alice");
    np = make_name(1, "Zoë 🙂");
    CHECK(decode_name(&np, sizeof(np), out) && out == "Zoë 🙂");
    np = make_name(1, std::string("a\x01" "b\n"));
    CHECK(decode_name(&np, sizeof(np), out) && out == "ab");  // control characters stripped
    np = make_name(1, "");
    CHECK(!decode_name(&np, sizeof(np), out));  // empty names are rejected
    CHECK(sanitize_name("\xff\xfe") == "");     // invalid UTF-8
    const std::string longname(100, 'x');
    CHECK(sanitize_name(longname).size() == kMaxNameBytes);
    // Cutting a long name must not split a multi-byte character.
    std::string wide;
    for (int i = 0; i < 20; ++i) wide += "é";  // 2 bytes each
    const std::string cut = sanitize_name(wide);
    CHECK(cut.size() <= kMaxNameBytes && valid_utf8(cut) && !cut.empty());
    // A hand-crafted packet with a bad name is rejected.
    NamePacket evil{};
    evil.h = make_header(PacketType::Name, 1);
    evil.len = 3;
    std::memcpy(evil.name, "a\"\x01", 3);
    CHECK(!decode_name(&evil, sizeof(evil), out));

    // Events
    auto ev = make_event(5, 77, EventType::NewGame, 2);
    EventPacket e2;
    CHECK(decode_event(&ev, sizeof(ev), e2) && e2.id == 77 && e2.arg == 2 && e2.type == 1);
    auto ak = make_ack(5, 77);
    AckPacket a2;
    CHECK(decode_ack(&ak, sizeof(ak), a2) && a2.id == 77);
    CHECK(!decode_ack(&ev, sizeof(ev), a2));
}

static void test_locator(const fs::path& tmp) {
    auto toks = vdf_tokens("\"path\"\t\t\"D:\\\\SteamLibrary\" // comment\n\"x\" \"a\\\"b\"");
    CHECK(toks.size() == 4 && toks[1] == "D:\\SteamLibrary" && toks[3] == "a\"b");

    const fs::path steam = tmp / "Steam";
    const fs::path lib2 = tmp / "Games" / "SteamLibrary";
    write_text(steam / "steamapps" / "libraryfolders.vdf",
               "\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"" + steam.generic_string() +
                   "\"\n\t}\n\t\"1\"\n\t{\n\t\t\"path\"\t\t\"" + lib2.generic_string() + "\"\n\t}\n}\n");
    CHECK(parse_library_paths(read_text(steam / "steamapps" / "libraryfolders.vdf")).size() == 2);
    write_text(lib2 / "steamapps" / "appmanifest_418370.acf",
               "\"AppState\"\n{\n\t\"appid\"\t\t\"418370\"\n\t\"installdir\"\t\t\"RE7 Custom Dir\"\n}\n");
    fs::create_directories(lib2 / "steamapps" / "common" / "RE7 Custom Dir");
    auto found = find_re7_in_steam(steam);
    CHECK(found && *found == lib2 / "steamapps" / "common" / "RE7 Custom Dir");
    CHECK(!find_re7_in_steam(tmp / "nowhere"));
    const fs::path game = *found;
    CHECK(!looks_like_re7(game) && !refw_installed(game));
    write_text(game / "re7.exe", "x");
    write_text(game / "dinput8.dll", "x");
    CHECK(looks_like_re7(game) && refw_installed(game));
}

static void test_install(const fs::path& tmp) {
    const fs::path game = tmp / "game";
    fs::create_directories(game);
    auto r1 = install_lua(game, "-- v1\r\nprint(1)\r\n");
    CHECK(r1.ok && r1.changed);
    auto r2 = install_lua(game, "-- v1\r\nprint(1)\r\n");
    CHECK(r2.ok && !r2.changed);
    auto r3 = install_lua(game, "-- v2\n");
    CHECK(r3.ok && r3.changed);
    CHECK(read_text(game / "reframework" / "autorun" / "re7mp.lua") == "-- v2\n");
    // The built-in clips and settings: written to reframework/data/re7mp/defaults.json, replaced when the release has a newer one, left alone when equal.
    auto d1 = install_defaults(game, "{\"format\":1,\"clips\":{}}");
    CHECK(d1.ok && d1.changed);
    CHECK(read_text(game / "reframework" / "data" / "re7mp" / "defaults.json") == "{\"format\":1,\"clips\":{}}");
    auto d2 = install_defaults(game, "{\"format\":1,\"clips\":{}}");
    CHECK(d2.ok && !d2.changed);
    auto d3 = install_defaults(game, "{\"format\":1,\"clips\":{\"idle\":{}}}");
    CHECK(d3.ok && d3.changed && d3.message.find("Updated") == 0);
    CHECK(read_text(game / "reframework" / "data" / "re7mp" / "defaults.json") == "{\"format\":1,\"clips\":{\"idle\":{}}}");
    // the player's own files next to it are never touched
    write_text(game / "reframework" / "data" / "re7mp" / "clips" / "idle.json", "mine");
    write_text(game / "reframework" / "data" / "re7mp_settings.json", "mine too");
    install_defaults(game, "{\"format\":1}");
    CHECK(read_text(game / "reframework" / "data" / "re7mp" / "clips" / "idle.json") == "mine");
    CHECK(read_text(game / "reframework" / "data" / "re7mp_settings.json") == "mine too");
    // and the script install still works after the refactor, with the folder missing
    const fs::path game2 = tmp / "game2";
    CHECK(install_lua(game2 / "nope" / "x", "a").ok);
}

static void test_bridge(const fs::path& tmp) {
    const fs::path d = tmp / "bridge";
    FileBridge b(d);
    LocalPose p;
    CHECK(!b.poll_pose(p));  // no file yet
    write_text(d / "re7mp_out.json", "{\"seq\":1,\"x\":1.5");  // half-written
    CHECK(!b.poll_pose(p));
    // Pretty-printed JSON with integers, negatives and an exponent; no rotation => identity.
    write_text(d / "re7mp_out.json", "{\n  \"seq\": 2,\n  \"x\": -3,\n  \"y\": 0.5,\n  \"z\": 1e2\n}\n");
    CHECK(b.poll_pose(p));
    CHECK(p.lua_seq == 2 && p.x == -3.f && p.y == 0.5f && p.z == 100.f && p.qw == 1.f && p.qx == 0.f && p.flags == 0);
    CHECK(!b.poll_pose(p));  // unchanged
    write_text(d / "re7mp_out.json",
               "{\"seq\":3,\"x\":0,\"y\":0,\"z\":0,\"qx\":0,\"qy\":0.7071,\"qz\":0,\"qw\":0.7071,\"flags\":13}");
    CHECK(b.poll_pose(p) && std::fabs(p.qy - 0.7071f) < 1e-4f && std::fabs(p.qw - 0.7071f) < 1e-4f && p.flags == 13);

    // Events: a half-written file is ignored, then picked up once, and a repeat is ignored.
    LocalEvent e;
    write_text(d / "re7mp_evt_out.json", "{\"id\":170000000001,\"ty");
    CHECK(!b.poll_event(e));
    write_text(d / "re7mp_evt_out.json", "{\"id\":170000000001,\"type\":1,\"arg\":2}");
    CHECK(b.poll_event(e) && e.lua_id == 170000000001ULL && e.type == 1 && e.arg == 2);
    CHECK(!b.poll_event(e));
    write_text(d / "re7mp_evt_out.json", "{\"id\":170000000002,\"type\":1,\"arg\":0}");
    CHECK(b.poll_event(e) && e.lua_id == 170000000002ULL && e.arg == 0);

    // Publishing: names are JSON-escaped, files readable back.
    RemotePose rp;
    rp.seq = 5; rp.x = 1; rp.y = 2; rp.z = 3; rp.qy = 0.5f; rp.qw = 0.5f; rp.flags = 29;
    CHECK(b.publish_remote(rp, 4, "Ann \"The Boss\" \\o/", "tcp"));
    auto t = read_text(d / "re7mp_in.json");
    double v;
    std::string name;
    CHECK(json_num(t, "seq", v) && v == 5 && json_num(t, "z", v) && v == 3 && json_num(t, "qy", v) && v == 0.5 &&
          json_num(t, "flags", v) && v == 29);
    CHECK(json_str(t, "name", name) && name == "Ann \\\"The Boss\\\" \\\\o/");
    std::string tr;
    CHECK(json_str(t, "transport", tr) && tr == "tcp");
    // The exe's release number and protocol version go to the script with every remote pose.
    std::string exe_ver;
    CHECK(json_str(t, "exe", exe_ver) && exe_ver == kReleaseVersion);
    CHECK(json_num(t, "proto", v) && static_cast<int>(v) == static_cast<int>(kProtocolVersion));
    CHECK(b.publish_event(99, 3, 1, 2));
    t = read_text(d / "re7mp_evt_in.json");
    CHECK(json_num(t, "session", v) && v == 99 && json_num(t, "id", v) && v == 3 && json_num(t, "arg", v) && v == 2);

    // Stale files are cleared at engine start.
    b.clear_stale();
    CHECK(!fs::exists(d / "re7mp_in.json") && !fs::exists(d / "re7mp_out.json") && !fs::exists(d / "re7mp_evt_in.json"));
}

// Plays the part of the Lua script: writes a moving pose with a fixed, non-trivial rotation
// (qy=0.6, qw=0.8) and the given ready-check flags, for `ms` milliseconds.
// (10.26) step_x: metres the player moves along x every 50 ms (the default 0.01 is 0.2 m/s TOWARD a friend that was put at +x of you, so a follower
// just stands; the bot-mode tests give a negative step, so the player walks away from it and the follower really has to walk after you)
static void fake_game(const fs::path& dir, double x0, double z0, int ms, std::atomic<int>* flags = nullptr, double step_x = 0.01, const std::atomic<bool>* stop = nullptr) {
    uint32_t seq = 0;
    const auto end = std::chrono::steady_clock::now() + milliseconds(ms);
    while (std::chrono::steady_clock::now() < end && !(stop && *stop)) {
        ++seq;
        char buf[240];
        std::snprintf(buf, sizeof(buf),
                      "{\"seq\":%u,\"x\":%.3f,\"y\":0.0,\"z\":%.3f,\"qx\":0,\"qy\":0.6,\"qz\":0,\"qw\":0.8,\"flags\":%d}", seq,
                      x0 + seq * step_x, z0, flags ? flags->load() : 0);
        std::ofstream(dir / "re7mp_out.json", std::ios::binary | std::ios::trunc) << buf;
        std::this_thread::sleep_for(milliseconds(50));
    }
}
// (13.138) Alpha 93 was held up by chance: a test looked at one fixed moment, and GitHub's machine was slower. A fake game that runs until the test is done, and a wait for the thing itself: a slow
// machine takes longer, a real fault still fails (after `ms`).
struct FakeGames {
    std::atomic<bool> end{false};
    std::vector<std::thread> threads;
    void add(const fs::path& dir, double x0, double z0) {
        threads.emplace_back([this, dir, x0, z0] { fake_game(dir, x0, z0, 120000, nullptr, 0.001, &end); });
    }
    void stop() { end = true; for (auto& t : threads) t.join(); threads.clear(); }
    ~FakeGames() { stop(); }
};
static bool wait_for(const std::function<bool()>& ok, int ms = 20000) {
    const auto till = std::chrono::steady_clock::now() + milliseconds(ms);
    while (!ok()) {
        if (std::chrono::steady_clock::now() > till) return ok();
        std::this_thread::sleep_for(milliseconds(50));
    }
    return true;
}
static void fake_event(const fs::path& dir, uint64_t id, int type, int arg) {
    char buf[120];
    std::snprintf(buf, sizeof(buf), "{\"id\":%llu,\"type\":%d,\"arg\":%d}", static_cast<unsigned long long>(id), type, arg);
    write_text(dir / "re7mp_evt_out.json", buf);
}

static void test_loopback(const fs::path& tmp) {
    const fs::path dir = tmp / "loop";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.listen_port = 28915;
    cfg.name = "Tester";
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::atomic<int> flags{0};
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 4600, &flags); });
    auto in_json = [&] { return read_text(dir / "re7mp_in.json"); };
    auto in_flags = [&] {  // (the bot's pose bits come and go on a timer: the ready check does not look at them)
        double v = -1;
        json_num(in_json(), "flags", v);
        return static_cast<int>(v) & ~static_cast<int>(kFlagPoseMask);
    };

    std::this_thread::sleep_for(milliseconds(800));
    fake_event(dir, 170000000001ULL, 1, 2);  // generic one-shot event channel (kept for future use)
    CHECK(in_flags() == 0);                  // nobody is ready yet

    // Ready check: we press ready on Madhouse (difficulty 2 => flag value 4).
    flags = kFlagReady | (2 << 1);
    std::this_thread::sleep_for(milliseconds(700));
    CHECK(!(in_flags() & kFlagReady) && (in_flags() & kFlagSeesReady));  // it sees us, hasn't pressed ready yet (1.5 s delay)
    std::this_thread::sleep_for(milliseconds(1400));
    int f = in_flags();
    std::printf("  bot flags after delay = %d\n", f);
    CHECK((f & kFlagReady) && flag_difficulty(static_cast<uint16_t>(f)) == 2 && (f & kFlagSeesReady) && !(f & kFlagGo));
    // We now see the bot is ready, so we say so; the bot then goes.
    flags = kFlagReady | (2 << 1) | kFlagSeesReady;
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(in_flags() & kFlagGo);
    // We go too (the Lua sets GO once both are ready and you can see them).
    flags = kFlagReady | (2 << 1) | kFlagSeesReady | kFlagGo;
    std::this_thread::sleep_for(milliseconds(300));
    // Cancelling clears everything.
    flags = 0;
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(in_flags() == 0);
    g.join();

    auto s = e.status();
    CHECK(s.running && s.game_hooked && s.peer_active);
    CHECK(s.sent > 10 && s.received > 10);
    CHECK(s.remote_name == "Ethan's friend");
    const double dx = s.rx - s.lx, dz = s.rz - s.lz;
    const double dist = std::sqrt(dx * dx + dz * dz);
    std::printf("  loopback: sent=%llu recv=%llu follow distance=%.2f name=%s\n", (unsigned long long)s.sent,
                (unsigned long long)s.received, dist, s.remote_name.c_str());
    CHECK(dist > 0.5 && dist < 2.8);  // (10.5) the friend follows by default (Orbit is gone): it stays within 2.8 m of you (it only walks toward you, so a player who walks up to it can be closer)

    // The bot copies your rotation exactly.
    double qy, qw;
    CHECK(json_num(in_json(), "qy", qy) && json_num(in_json(), "qw", qw));
    CHECK(std::fabs(qy - 0.6) < 1e-3 && std::fabs(qw - 0.8) < 1e-3);

    auto log = e.drain_log();
    CHECK(count_lines(log, "Game hooked") >= 1 && count_lines(log, "Peer connected") >= 1);
    CHECK(count_lines(log, "Ethan's friend") >= 1);
    CHECK(count_lines(log, "Sent new-game request (Madhouse)") == 1);
    CHECK(count_lines(log, "received the request") == 1);
    CHECK(count_lines(log, "You are ready to start a new game (Madhouse)") == 1);
    CHECK(count_lines(log, "Ethan's friend is ready to start a new game (Madhouse)") == 1);
    CHECK(count_lines(log, "Both players are ready: going.") == 1);
    CHECK(count_lines(log, "You are no longer ready") == 1);
    e.stop();
    CHECK(!e.running());
    CHECK(e.start(cfg, err));  // restartable on the same ports
    e.stop();
}

static void test_network(const fs::path& tmp) {
    Engine a, b;
    Config ca, cb;
    ca.data_dir = tmp / "na";
    cb.data_dir = tmp / "nb";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost;
    cb.transport = Transport::TcpJoin;
    ca.listen_port = 28931;
    ca.name = "Alice";
    cb.peer_host = "127.0.0.1";
    cb.peer_port = 28931;
    cb.name = "Bob";
    std::string err;
    CHECK(a.start(ca, err));
    // B starts late: A's event must be kept (and resent) until B has connected and acked it.
    std::atomic<int> fa{0}, fb{0};
    std::thread g1([&] { fake_game(ca.data_dir, 10.0, 10.0, 2500, &fa); });
    std::this_thread::sleep_for(milliseconds(300));
    fake_event(ca.data_dir, 170000000005ULL, 1, 1);  // new game, Normal
    std::this_thread::sleep_for(milliseconds(900));
    CHECK(b.start(cb, err));
    std::thread g2([&] { fake_game(cb.data_dir, -50.0, 70.0, 1500, &fb); });
    fa = kFlagReady | (1 << 1);                    // A is ready on Normal
    fb = kFlagReady | (1 << 1) | kFlagSeesReady;  // B is ready and can see that A is
    std::this_thread::sleep_for(milliseconds(500));
    {
        double v = -1;
        json_num(read_text(cb.data_dir / "re7mp_in.json"), "flags", v);
        CHECK(static_cast<int>(v) == (kFlagReady | (1 << 1)));  // B sees exactly A's flags
        json_num(read_text(ca.data_dir / "re7mp_in.json"), "flags", v);
        CHECK(static_cast<int>(v) == (kFlagReady | (1 << 1) | kFlagSeesReady));
    }
    g1.join();
    g2.join();

    auto sa = a.status(), sb = b.status();
    std::printf("  network: A(%s) sees B(%s) at x=%.2f z=%.2f; B sees A at x=%.2f z=%.2f\n", sa.remote_name.c_str(),
                sb.remote_name.c_str(), sa.rx, sa.rz, sb.rx, sb.rz);
    CHECK(sa.peer_active && sb.peer_active);
    CHECK(sa.remote_name == "Bob" && sb.remote_name == "Alice");
    CHECK(std::fabs(sa.rx - (-50.0)) < 2 && std::fabs(sa.rz - 70.0) < 0.1);
    CHECK(std::fabs(sb.rx - 10.0) < 2 && std::fabs(sb.rz - 10.0) < 0.1);

    // B received the event exactly once even though A sent it several times.
    auto logb = b.drain_log();
    CHECK(count_lines(logb, "started a new game (Normal)") == 1);
    auto loga = a.drain_log();
    CHECK(count_lines(loga, "received the request") == 1);
    double v;
    auto t = read_text(cb.data_dir / "re7mp_evt_in.json");
    CHECK(json_num(t, "arg", v) && v == 1 && json_num(t, "type", v) && v == 1);
    auto pose = read_text(cb.data_dir / "re7mp_in.json");
    std::string nm;
    CHECK(json_str(pose, "name", nm) && nm == "Alice");

    // Renaming while running reaches the other side.
    a.set_name("Alicia");
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(b.status().remote_name == "Alicia");
    a.stop();
    b.stop();

    // Bad config is reported, not crashed on.
    Config bad;
    bad.data_dir = tmp / "bad";
    bad.mode = Mode::Network;
    bad.transport = Transport::TcpJoin;  // joining without the host's address
    Engine c;
    CHECK(!c.start(bad, err) && !err.empty());
}


// ---- messages / parser / transports ----------------------------------------------------------

using MsgList = std::vector<std::tuple<uint64_t, int, std::string>>;
static std::string json_quote(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o + "\"";
}
// What the Lua script does: write the ring of recent messages (id, kind, payload).
static void write_msgs(const fs::path& dir, const MsgList& list) {
    std::string t = "{\"msgs\":[";
    bool first = true;
    for (auto& [id, kind, payload] : list) {
        if (!first) t += ",";
        first = false;
        t += "{\"id\":" + std::to_string(id) + ",\"k\":" + std::to_string(kind) + ",\"p\":" + json_quote(payload) + "}";
    }
    t += "]}";
    write_text(dir / "re7mp_msg_out.json", t);
}
// What the Lua script reads: the payloads of messages of one kind currently in the inbox.
static std::vector<std::string> inbox_payloads(const fs::path& dir, int kind) {
    std::vector<std::string> out;
    mini::Value v;
    if (!mini::parse(read_text(dir / "re7mp_msg_in.json"), v)) return out;
    const mini::Value* msgs = v.get("msgs");
    if (!msgs) return out;
    for (auto& m : msgs->arr) {
        const mini::Value* k = m.get("k");
        const mini::Value* p = m.get("p");
        if (k && p && static_cast<int>(k->num) == kind) out.push_back(p->str);
    }
    return out;
}
static size_t inbox_size(const fs::path& dir) {
    mini::Value v;
    if (!mini::parse(read_text(dir / "re7mp_msg_in.json"), v)) return 0;
    const mini::Value* msgs = v.get("msgs");
    return msgs ? msgs->arr.size() : 0;
}

// ---- (9.13) the loopback bot answers gifts and drops, and can go down and be revived ----
static void test_bot_logic_units() {
    CHECK(bot_answer_gift("Herb|2") == "g|Herb|2|ok|Ethan's friend took it");
    CHECK(bot_answer_gift("Herb|0").empty() && bot_answer_gift("Herb").empty() && bot_answer_gift("He rb|1").empty() &&
          bot_answer_gift("Herb|1000").empty() && bot_answer_gift("Herb|1|2").empty() && bot_answer_gift("|1").empty() &&
          bot_answer_gift("Herb|-1").empty() && bot_answer_gift("Herb|1x").empty());
    CHECK(bot_answer_drop("Coin|1|1.00|0.00|-2.50") == "d|Coin|1|ok|Ethan's friend sees it on the ground");
    CHECK(bot_answer_drop("Coin|1|x|0|0").empty() && bot_answer_drop("Coin|1|1|2").empty() && bot_answer_drop("Coin|0|1|2|3").empty() &&
          bot_answer_drop("Co in|1|1|2|3").empty() && bot_answer_drop("Coin|1|1|2|nan").empty());
    BotEvent e;
    CHECK(bot_parse_event("e|heal|Herb|1.00|1.60|-0.50", e) && e.kind == "heal" && e.arg == "Herb" && e.x == 1.0 && e.y == 1.6 &&
          e.z == -0.5 && bot_is_healing(e));
    CHECK(bot_parse_event("e|use|RemedyM|0|0|0", e) && bot_is_healing(e));
    CHECK(bot_parse_event("e|revive|Herb|0|0|0", e) && bot_is_healing(e));
    CHECK(bot_parse_event("e|down||1|2|3", e) && e.arg.empty() && !bot_is_healing(e));
    CHECK(!bot_parse_event("h|600|1000|0", e) && !bot_parse_event("e|heal|Herb|1|2", e) && !bot_parse_event("e|he4l|Herb|1|2|3", e) &&
          !bot_parse_event("e||Herb|1|2|3", e) && !bot_parse_event("e|heal|Herb|1|nan|3", e) && !bot_parse_event("x|heal|Herb|1|2|3", e));
    CHECK(bot_event_text("down", 1.0, 2.0, 3.0) == "e|down||1.00|2.00|3.00");
    CHECK(bot_event_text("up", -1.5, 0.0, 10.25) == "e|up||-1.50|0.00|10.25");
    CHECK(bot_health_text(true) == "h|1|1000|1" && bot_health_text(false) == "h|1000|1000|0");
    CHECK(bot_command("down") == 1 && bot_command("up") == 0 && bot_command("sideways") == -1 && bot_command("") == -1);
    // (10.26) the script's F5 key: follow / stay. Exactly those two words; it is none of the other commands, and none of them is it.
    CHECK(bot_mode_command("mode:follow") == 1 && bot_mode_command("mode:stay") == 2);
    CHECK(bot_mode_command("") == 0 && bot_mode_command("mode:") == 0 && bot_mode_command("mode:beside") == 0 && bot_mode_command("Mode:stay") == 0 &&
          bot_mode_command("stay") == 0 && bot_mode_command("mode:stay ") == 0 && bot_mode_command("down") == 0 && bot_mode_command("state:copy") == 0);
    CHECK(bot_command("mode:stay") == -1 && bot_hp_command("mode:stay") == 0 && !bot_revive_command("mode:stay"));
    {
        BotAct ma = BotAct::Timer;
        std::string mk;
        CHECK(!bot_act_command("mode:stay", ma) && ma == BotAct::Timer && bot_character_command("mode:stay", mk) == 0);
    }
    // (10.8) "hp:<n>" sets the friend's health exactly: 2..max; 1 (down), 0, too big, damaged and other commands are not health commands
    CHECK(bot_hp_command("hp:640") == 640 && bot_hp_command("hp:2") == 2 && bot_hp_command("hp:1000") == 1000);
    CHECK(bot_hp_command("hp:1") == 0 && bot_hp_command("hp:0") == 0 && bot_hp_command("hp:1001") == 0 && bot_hp_command("hp:") == 0 &&
          bot_hp_command("hp:12x") == 0 && bot_hp_command("hp:-5") == 0 && bot_hp_command("up") == 0 && bot_hp_command("state:copy") == 0);
    CHECK(bot_command("hp:640") == -1);  // not a down / up command
    CHECK(bot_revive_command("revive") && !bot_revive_command("up") && !bot_revive_command("down") && !bot_revive_command("revive ") && !bot_revive_command("") &&
          !bot_revive_command("Revive") && !bot_revive_command("hp:640"));  // (10.9) the game-over command
    CHECK(bot_command("revive") == -1 && bot_hp_command("revive") == 0);  // ...is neither a down / up nor a health command
    CHECK(std::fabs(bot_distance(0, 0, 0, 3, 4, 0) - 5.0) < 1e-9);
    // (9.33) the bot can say which character it is: "char:ethan|mia|clancy" sets it, "char:none" takes it back, nothing else counts
    {
        std::string ck = "stale";
        CHECK(bot_character_command("char:clancy", ck) == 1 && ck == "clancy");
        CHECK(bot_character_command("char:pete", ck) == 1 && ck == "pete" && bot_character_command("char:andre", ck) == 1 && ck == "andre");  // 9.37
        CHECK(bot_character_command("char:mia", ck) == 1 && ck == "mia");
        CHECK(bot_character_command("char:ethan", ck) == 1 && ck == "ethan");
        CHECK(bot_character_command("char:chris", ck) == 1 && ck == "chris" && bot_character_command("char:zoe", ck) == 1 && ck == "zoe" && bot_character_command("char:joe", ck) == 1 && ck == "joe");  // 10.5
        CHECK(bot_character_command("char:none", ck) == 2 && ck.empty());
        CHECK(bot_character_command("char:", ck) == 0 && ck.empty());
        CHECK(bot_character_command("char:batman", ck) == 0 && ck.empty());
        CHECK(bot_character_command("char:Clancy", ck) == 0);
        CHECK(bot_character_command("down", ck) == 0 && bot_character_command("up", ck) == 0 && bot_character_command("", ck) == 0);
        CHECK(bot_character_command("char:clancy|x", ck) == 0 && bot_character_command("xchar:clancy", ck) == 0);
        CHECK(bot_command("char:clancy") == -1 && bot_command("char:none") == -1);  // a character command is not a down / up command
        CHECK(bot_character_text("clancy", 1.0, 2.5, -3.0) == "e|char|clancy|1.00|2.50|-3.00");
        BotEvent ce;
        CHECK(bot_parse_event(bot_character_text("mia", 0.0, 0.0, 0.0), ce) && ce.kind == "char" && ce.arg == "mia" && !bot_is_healing(ce) && bot_ff_damage(ce) == 0);
    }
    // the script's revive radius is 3 m since 9.14; the bot allows the same slack (x1.25) the script does
    CHECK(kBotReviveRadius == 3.75 && bot_heal_reaches(3.0) && bot_heal_reaches(3.75) && !bot_heal_reaches(3.76) && !bot_heal_reaches(5.0));
    // (9.33) friendly fire on the bot: the damage of an "ff" event (1..600), what is left, and the health report
    CHECK(bot_parse_event("e|ff|100|1.00|2.00|3.00", e) && e.kind == "ff" && bot_ff_damage(e) == 100 && !bot_is_healing(e));
    CHECK(bot_parse_event("e|ff|1|0|0|0", e) && bot_ff_damage(e) == 1);
    CHECK(bot_parse_event("e|ff|600|0|0|0", e) && bot_ff_damage(e) == 600);
    CHECK(bot_parse_event("e|ff|601|0|0|0", e) && bot_ff_damage(e) == 0);
    CHECK(bot_parse_event("e|ff|0|0|0|0", e) && bot_ff_damage(e) == 0);
    CHECK(bot_parse_event("e|ff|abc|0|0|0", e) && bot_ff_damage(e) == 0);
    CHECK(bot_parse_event("e|ff||0|0|0", e) && bot_ff_damage(e) == 0);
    CHECK(bot_parse_event("e|heal|100|0|0|0", e) && bot_ff_damage(e) == 0);  // only an "ff" event is a hit
    CHECK(bot_apply_damage(1000, 100) == 900 && bot_apply_damage(900, 899) == 1 && bot_apply_damage(900, 900) == 1 &&
          bot_apply_damage(5, 600) == 1 && bot_apply_damage(1, 1) == 1);
    CHECK(bot_health_text_hp(900) == "h|900|1000|0" && bot_health_text_hp(1000) == bot_health_text(false));
}

static bool any_with_prefix(const std::vector<std::string>& v, const std::string& prefix) {
    for (const auto& s : v) {
        if (s.compare(0, prefix.size(), prefix) == 0) return true;
    }
    return false;
}
static int count_with_prefix(const std::vector<std::string>& v, const std::string& prefix) {
    int n = 0;
    for (const auto& s : v) {
        if (s.compare(0, prefix.size(), prefix) == 0) ++n;
    }
    return n;
}

static void test_bot_gifts_and_down(const fs::path& tmp) {
    const fs::path dir = tmp / "bot913";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = Transport::TcpHost;
    cfg.listen_port = 28983;
    cfg.name = "Tester";
    // (10.26) the default mode (follows you): you walk away at 0.6 m/s while it lies there, so it walks again after the revive (was: Beside)
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 8200, nullptr, -0.03); });
    std::this_thread::sleep_for(milliseconds(900));
    auto bot_at = [&](double& x, double& y, double& z) {
        const std::string t = read_text(dir / "re7mp_in.json");
        return json_num(t, "x", x) && json_num(t, "y", y) && json_num(t, "z", z);
    };
    // a gift and a drop are answered; a damaged one is not
    MsgList sent = {{1, 5, "Herb|2"}, {2, 6, "Coin|1|1.00|0.00|2.00"}, {3, 5, "garbage"}};
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(600));
    auto answers = inbox_payloads(dir, 10);
    CHECK(answers.size() == 2 && answers[0] == "g|Herb|2|ok|Ethan's friend took it" && any_with_prefix(answers, "d|Coin|1|ok|"));
    // it goes down: it says so, and stays where it fell
    sent.push_back({4, 11, "down"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(700));
    auto health = inbox_payloads(dir, 7);
    CHECK(any_with_prefix(health, "e|down||") && any_with_prefix(health, "h|1|1000|1"));
    double x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
    CHECK(bot_at(x1, y1, z1));
    std::this_thread::sleep_for(milliseconds(400));
    CHECK(bot_at(x2, y2, z2) && x1 == x2 && y1 == y2 && z1 == z2);
    // a heal from far away does nothing; one next to it gets it up, and it walks again
    sent.push_back({5, 7, "e|heal|Herb|0.00|0.00|0.00"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(!any_with_prefix(inbox_payloads(dir, 7), "e|up||"));
    char heal[120];
    std::snprintf(heal, sizeof(heal), "e|heal|Herb|%.2f|%.2f|%.2f", x2 + 1.0, y2, z2);
    sent.push_back({6, 7, heal});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(700));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|up||") == 1 && any_with_prefix(health, "h|1000|1000|0"));
    CHECK(bot_at(x1, y1, z1));
    std::this_thread::sleep_for(milliseconds(300));
    CHECK(bot_at(x2, y2, z2) && (x1 != x2 || z1 != z2));
    // told to go down and then to get up
    sent.push_back({7, 11, "down"});
    sent.push_back({8, 11, "sideways"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(count_with_prefix(inbox_payloads(dir, 7), "e|down||") == 2);
    sent.push_back({9, 11, "up"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(count_with_prefix(inbox_payloads(dir, 7), "e|up||") == 2);
    g.join();
    e.stop();
}

// (9.33) the loopback bot takes friendly fire: each hit takes health off and is reported at once; at 1 it goes down; a heal next to it gets it up
static void test_bot_friendly_fire(const fs::path& tmp) {
    const fs::path dir = tmp / "bot933ff";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = Transport::TcpHost;
    cfg.listen_port = 28985;
    cfg.name = "Tester";
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 9000); });
    std::this_thread::sleep_for(milliseconds(900));
    auto bot_at = [&](double& x, double& y, double& z) {
        const std::string t = read_text(dir / "re7mp_in.json");
        return json_num(t, "x", x) && json_num(t, "y", y) && json_num(t, "z", z);
    };
    MsgList sent = {{1, 7, "e|ff|100|0.00|0.00|0.00"}};
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(600));
    auto health = inbox_payloads(dir, 7);
    CHECK(any_with_prefix(health, "h|900|1000|0"));
    // damaged or out-of-range numbers do nothing
    sent.push_back({2, 7, "e|ff|0|0.00|0.00|0.00"});
    sent.push_back({3, 7, "e|ff|601|0.00|0.00|0.00"});
    sent.push_back({4, 7, "e|ff|abc|0.00|0.00|0.00"});
    sent.push_back({5, 7, "e|ff|250|0.00|0.00|0.00"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(600));
    health = inbox_payloads(dir, 7);
    CHECK(any_with_prefix(health, "h|650|1000|0") && !any_with_prefix(health, "h|900|1000|0|x"));
    CHECK(count_with_prefix(health, "h|650|1000|0") == 1);
    CHECK(!any_with_prefix(health, "e|down||"));
    // "up" heals a bot that was shot but is standing
    sent.push_back({6, 11, "up"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(500));
    health = inbox_payloads(dir, 7);
    CHECK(any_with_prefix(health, "h|1000|1000|0") && !any_with_prefix(health, "e|up||"));
    // a hit that would take everything leaves 1 and puts it down, where it stands
    sent.push_back({7, 7, "e|ff|600|0.00|0.00|0.00"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(300));
    sent.push_back({8, 7, "e|ff|600|0.00|0.00|0.00"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(700));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|down||") == 1 && any_with_prefix(health, "h|1|1000|1"));
    double x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
    CHECK(bot_at(x1, y1, z1));
    // a hit while down changes nothing: no second "down", no new health number (the earlier ones are still in the ring,
    // each once), and the last report is still "1 of 1000, down"
    sent.push_back({9, 7, "e|ff|100|0.00|0.00|0.00"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(600));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|down||") == 1);
    CHECK(count_with_prefix(health, "h|900|1000|0") == 1 && count_with_prefix(health, "h|400|1000|0") == 1);
    std::string last_h;
    for (const auto& m : health) {
        if (m.compare(0, 2, "h|") == 0) last_h = m;
    }
    CHECK(last_h == "h|1|1000|1");
    CHECK(bot_at(x2, y2, z2) && x1 == x2 && y1 == y2 && z1 == z2);
    // a heal next to it gets it up at full health
    char heal[120];
    std::snprintf(heal, sizeof(heal), "e|heal|Herb|%.2f|%.2f|%.2f", x2 + 1.0, y2, z2);
    sent.push_back({10, 7, heal});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(700));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|up||") == 1 && any_with_prefix(health, "h|1000|1000|0"));
    g.join();
    e.stop();
}

// (9.33) The loopback bot says which character it is, when it is told to (so the body made from Mia's or Clancy's files can be tried alone).
static void test_bot_character(const fs::path& tmp) {
    const fs::path dir = tmp / "bot933char";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = Transport::TcpHost;
    cfg.listen_port = 28989;
    cfg.name = "Tester";
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 9000); });
    std::this_thread::sleep_for(milliseconds(900));
    // it said nothing about a character before it was told to
    auto health = inbox_payloads(dir, 7);
    CHECK(!any_with_prefix(health, "e|char|"));
    MsgList sent = {{1, 11, "char:clancy"}};
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(700));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|char|clancy|") == 1);
    // the same command again changes nothing (the script repeats it now and then): no second report this soon
    sent.push_back({2, 11, "char:clancy"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(600));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|char|clancy|") == 1);
    // another character goes out at once
    sent.push_back({3, 11, "char:mia"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(700));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|char|mia|") == 1 && count_with_prefix(health, "e|char|clancy|") == 1);
    // a key that is none of the three is ignored: the bot is still Mia
    sent.push_back({4, 11, "char:batman"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(500));
    health = inbox_payloads(dir, 7);
    CHECK(!any_with_prefix(health, "e|char|batman|") && count_with_prefix(health, "e|char|mia|") == 1);
    // a character command does not make it go down (it is not a down / up command)
    CHECK(!any_with_prefix(health, "e|down||") && !any_with_prefix(health, "h|1|1000|1"));
    g.join();
    e.stop();
}

// (10.5) Ethan's friend looks like what the window's "Appear as" says: the choice at the start, and changes while it runs. A key that is none of the known ones
// changes nothing; "" / "auto" / "none" make the friend say nothing about its character again. Orbit is gone: the default mode is Follow.
static void test_friend_look(const fs::path& tmp) {
    CHECK(Config{}.bot_mode == BotMode::Follow && Config{}.bot_character.empty());
    const fs::path dir = tmp / "friendlook";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = Transport::TcpHost;
    cfg.listen_port = 28957;
    cfg.name = "Tester";
    cfg.bot_character = "zoe";  // picked in the window before Start
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 5200); });
    std::this_thread::sleep_for(milliseconds(900));
    auto health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|char|zoe|") == 1);  // it says it at once, nobody had to ask through the script
    e.set_bot_character("batman");  // not a known look: nothing changes
    std::this_thread::sleep_for(milliseconds(500));
    health = inbox_payloads(dir, 7);
    CHECK(!any_with_prefix(health, "e|char|batman|") && count_with_prefix(health, "e|char|zoe|") == 1);
    e.set_bot_character("chris");  // picked while it runs: said at once
    std::this_thread::sleep_for(milliseconds(700));
    health = inbox_payloads(dir, 7);
    CHECK(count_with_prefix(health, "e|char|chris|") == 1 && count_with_prefix(health, "e|char|zoe|") == 1);
    e.set_bot_character("auto");  // the default look: it says nothing again
    std::this_thread::sleep_for(milliseconds(600));
    bool said_nothing = false, said_chris = false;
    for (const auto& l : e.drain_log()) {
        if (l.find("Ethan's friend: says nothing about its character again.") != std::string::npos) said_nothing = true;
        if (l.find("Ethan's friend: now looks like chris.") != std::string::npos) said_chris = true;
    }
    CHECK(said_nothing && said_chris);
    g.join();
    e.stop();
}

// (9.38) The loopback bot does what the script's drop-down says: copy me, or one state at a time.
static void test_bot_act(const fs::path& tmp) {
    // the commands and what each state shows
    BotAct a = BotAct::Timer;
    CHECK(bot_act_command("state:copy", a) && a == BotAct::Copy);
    CHECK(bot_act_command("state:crouchwalk", a) && a == BotAct::CrouchWalk);
    CHECK(bot_act_command("state:timer", a) && a == BotAct::Timer);
    CHECK(!bot_act_command("state:dance", a) && a == BotAct::Timer);  // unknown: nothing changes
    CHECK(!bot_act_command("down", a) && !bot_act_command("char:mia", a) && !bot_act_command("state:", a) && a == BotAct::Timer);
    for (int i = 0; i <= static_cast<int>(BotAct::Shoot); ++i) {  // every key reads back as itself
        BotAct b = BotAct::Timer;
        CHECK(bot_act_command(std::string("state:") + bot_act_key(static_cast<BotAct>(i)), b) && b == static_cast<BotAct>(i));
    }
    std::string ck;
    CHECK(bot_command("state:copy") == -1 && bot_character_command("state:copy", ck) == 0);  // not a down / up or character command
    CHECK(bot_act_flags(BotAct::Idle, 1.0f) == 0 && bot_act_flags(BotAct::Walk, 1.0f) == 0 && bot_act_flags(BotAct::Copy, 1.0f) == 0);
    CHECK(bot_act_flags(BotAct::Crouch, 1.0f) == kFlagPoseCrouch && bot_act_flags(BotAct::CrouchWalk, 1.0f) == kFlagPoseCrouch);
    CHECK(bot_act_flags(BotAct::Guard, 1.0f) == kFlagPoseGuard && bot_act_flags(BotAct::Heal, 1.0f) == kFlagPoseHeal);
    CHECK(bot_act_flags(BotAct::Gun, 1.0f) == kFlagGun && bot_act_flags(BotAct::GunRun, 1.0f) == kFlagGun);
    CHECK(bot_act_flags(BotAct::Aim, 1.0f) == (kFlagGun | kFlagAim));
    CHECK(bot_act_flags(BotAct::Shoot, 0.1f) == (kFlagGun | kFlagAim | kFlagShoot) && bot_act_flags(BotAct::Shoot, 0.6f) == (kFlagGun | kFlagAim) &&
          bot_act_flags(BotAct::Shoot, 1.6f) == (kFlagGun | kFlagAim | kFlagShoot));  // a shot every 1.5 s, the bit up for 0.4 s of it
    CHECK(bot_act_speed(BotAct::Idle) == 0.0f && bot_act_speed(BotAct::Walk) < 2.4f && bot_act_speed(BotAct::Walk) > 0.3f && bot_act_speed(BotAct::Run) > 2.4f);
    CHECK(bot_act_speed(BotAct::Crouch) == 0.0f && bot_act_speed(BotAct::CrouchWalk) > 0.3f && bot_act_speed(BotAct::GunRun) == bot_act_speed(BotAct::Run));
    CHECK(kFlagGun == 1024 && kFlagAim == 2048 && kFlagShoot == 4096 && (kFlagGunMask & kFlagPoseMask) == 0);  // (the script uses the same numbers)

    // in the engine
    const fs::path dir = tmp / "botact";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = Transport::TcpHost;
    cfg.listen_port = 28991;
    cfg.name = "Tester";
    // (10.26) a "copy" bot stands where the mode puts it: the default follows you, about 2 m away (the Beside spot, 1.6 m, is gone)
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::atomic<int> gflags{0};
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 9500, &gflags); });
    auto bot = [&](double& x, double& z, int& f) {
        double vx = 0, vz = 0, vf = -1;
        const auto t = read_text(dir / "re7mp_in.json");
        json_num(t, "x", vx);
        json_num(t, "z", vz);
        json_num(t, "flags", vf);
        x = vx;
        z = vz;
        f = static_cast<int>(vf);
    };
    double bx = 0, bz = 0;
    int bf = 0;
    std::this_thread::sleep_for(milliseconds(700));
    // copy: it follows you (about 2 m away, you are at x ~ 100.x, z 200) and shows what you show, nothing else
    MsgList sent = {{1, 11, "state:copy"}};
    write_msgs(dir, sent);
    gflags = kFlagPoseGuard | kFlagGun | kFlagAim;
    std::this_thread::sleep_for(milliseconds(700));
    bot(bx, bz, bf);
    auto s = e.status();
    CHECK(std::hypot(bx - s.lx, bz - 200.0) > 1.6 && std::hypot(bx - s.lx, bz - 200.0) < 3.0 && std::fabs(bz - 200.0) < 0.05);
    CHECK((bf & (kFlagPoseMask | kFlagGunMask)) == (kFlagPoseGuard | kFlagGun | kFlagAim));
    gflags = kFlagPoseCrouch;
    std::this_thread::sleep_for(milliseconds(400));
    bot(bx, bz, bf);
    CHECK((bf & (kFlagPoseMask | kFlagGunMask)) == kFlagPoseCrouch);  // it follows what you do, as you do it
    gflags = 0;
    std::this_thread::sleep_for(milliseconds(400));
    bot(bx, bz, bf);
    CHECK((bf & (kFlagPoseMask | kFlagGunMask)) == 0);
    // a state: block, standing still (the flags are its own, whatever you do)
    gflags = kFlagPoseHeal;
    sent.push_back({2, 11, "state:guard"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(500));
    bot(bx, bz, bf);
    const double gx = bx, gz = bz;
    CHECK((bf & (kFlagPoseMask | kFlagGunMask)) == kFlagPoseGuard);
    std::this_thread::sleep_for(milliseconds(500));
    bot(bx, bz, bf);
    CHECK(std::fabs(bx - gx) < 1e-3 && std::fabs(bz - gz) < 1e-3);  // it stands
    // aim, then shoot: the shot bit comes and goes
    sent.push_back({3, 11, "state:aim"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(400));
    bot(bx, bz, bf);
    CHECK((bf & kFlagGunMask) == (kFlagGun | kFlagAim));
    sent.push_back({4, 11, "state:shoot"});
    write_msgs(dir, sent);
    bool saw_shot = false, saw_no_shot = false;
    const auto until = std::chrono::steady_clock::now() + milliseconds(3200);
    while (std::chrono::steady_clock::now() < until) {
        bot(bx, bz, bf);
        if (bf & kFlagShoot) saw_shot = true; else saw_no_shot = true;
        CHECK((bf & (kFlagGun | kFlagAim)) == (kFlagGun | kFlagAim));
        std::this_thread::sleep_for(milliseconds(40));
    }
    CHECK(saw_shot && saw_no_shot);
    // walk: it circles at about the walking pace (3 m round a fixed spot), run: faster
    auto pace = [&](double ms) {
        double x0, z0, x1, z1;
        int f0, f1;
        bot(x0, z0, f0);
        std::this_thread::sleep_for(milliseconds(static_cast<int>(ms)));
        bot(x1, z1, f1);
        return std::hypot(x1 - x0, z1 - z0) / (ms / 1000.0);
    };
    sent.push_back({5, 11, "state:walk"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(400));
    const double vw = pace(400);
    CHECK(vw > 0.8 && vw < 2.0);
    sent.push_back({6, 11, "state:run"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(400));
    const double vr = pace(400);
    CHECK(vr > 3.0 && vr < 6.0);
    std::printf("  bot states: walk %.2f m/s, run %.2f m/s\n", vw, vr);
    // back to the timer: the old behaviour (with the exe's default start of 4 s the loop has begun by now or not: only the 'no copy' is checked)
    sent.push_back({7, 11, "state:timer"});
    write_msgs(dir, sent);
    gflags = kFlagGun;
    std::this_thread::sleep_for(milliseconds(500));
    bot(bx, bz, bf);
    CHECK((bf & kFlagGun) == 0);  // your gun bit is not copied any more
    g.join();
    e.stop();
}

static void test_json_mini() {
    mini::Value v;
    CHECK(mini::parse("{\"a\":[1,2.5,-3e2,true,false,null],\"s\":\"x\\\"y\\\\z\\n\\u00e9\\ud83d\\ude42\",\"o\":{}}", v));
    const auto* a = v.get("a");
    CHECK(a && a->arr.size() == 6 && a->arr[1].num == 2.5 && a->arr[2].num == -300 && a->arr[3].b && !a->arr[4].b);
    const auto* sv = v.get("s");
    CHECK(sv && sv->str == "x\"y\\z\n\xC3\xA9\xF0\x9F\x99\x82");
    CHECK(mini::parse("  [ ]  ", v) && v.type == mini::Value::Type::Arr);
    CHECK(!mini::parse("{\"a\":1", v));            // half-written
    CHECK(!mini::parse("{\"a\":1} x", v));         // trailing garbage
    CHECK(!mini::parse("{\"a\" 1}", v));
    CHECK(!mini::parse("\"unterminated", v));
    CHECK(!mini::parse("[1,,2]", v));
    std::string deep(40, '[');
    CHECK(!mini::parse(deep, v));                  // depth limit, no stack blowup
}

static void test_message_packets() {
    uint8_t buf[sizeof(MessageFixed) + kMaxPayloadBytes];
    const size_t n = encode_message(buf, 7, 42, 3, "hello \xC3\xA9");
    CHECK(n == sizeof(MessageFixed) + 8);
    uint32_t s, id;
    uint16_t k;
    std::string p;
    CHECK(decode_message(buf, n, s, id, k, p) && s == 7 && id == 42 && k == 3 && p == "hello \xC3\xA9");
    CHECK(!decode_message(buf, n - 1, s, id, k, p));   // truncated
    CHECK(!decode_message(buf, n + 1, s, id, k, p));   // trailing byte
    CHECK(encode_message(buf, 1, 1, 1, std::string(kMaxPayloadBytes + 1, 'x')) == 0);  // too long
    CHECK(encode_message(buf, 1, 1, 1, std::string("a\nb")) == 0);                     // control character
    CHECK(encode_message(buf, 1, 1, 1, std::string("\xff")) == 0);                     // invalid UTF-8
    CHECK(encode_message(buf, 1, 1, 1, std::string(kMaxPayloadBytes, 'x')) == sizeof(MessageFixed) + kMaxPayloadBytes);
    auto ak = make_message_ack(1, 9);
    AckPacket a2;
    CHECK(decode_message_ack(&ak, sizeof(ak), a2) && a2.id == 9);
    CHECK(!decode_ack(&ak, sizeof(ak), a2));  // not an event ack
}

static void test_bridge_messages(const fs::path& tmp) {
    const fs::path d = tmp / "bridge_msgs";
    FileBridge b(d);
    std::vector<LocalMessage> v;
    CHECK(!b.poll_messages(v));
    write_text(d / "re7mp_msg_out.json", "{\"msgs\":[{\"id\":5,\"k\":1,\"p\":\"he");  // half-written
    CHECK(!b.poll_messages(v));
    write_msgs(d, {{5, 1, "hello \"quoted\" \\ ok"}, {6, 2, "1.0;2.0;3.0"}});
    CHECK(b.poll_messages(v) && v.size() == 2 && v[0].lua_id == 5 && v[0].payload == "hello \"quoted\" \\ ok" &&
          v[1].kind == 2);
    CHECK(!b.poll_messages(v));  // unchanged
    // The ring still contains the old ones; only the new one comes back.
    write_msgs(d, {{5, 1, "hello \"quoted\" \\ ok"}, {6, 2, "1.0;2.0;3.0"}, {7, 1, "third"}});
    CHECK(b.poll_messages(v) && v.size() == 1 && v[0].lua_id == 7 && v[0].payload == "third");
    // A bad payload is skipped, not retried forever.
    write_text(d / "re7mp_msg_out.json", "{\"msgs\":[{\"id\":8,\"k\":1,\"p\":\"a\\u0001b\"},{\"id\":9,\"k\":1,\"p\":\"fine\"}]}");
    CHECK(b.poll_messages(v) && v.size() == 1 && v[0].payload == "fine");
    // (13.55) the script's route lists come with the messages: "once" = a kind that is sent one time (a VR player's hands); an older script has no such list
    CHECK(b.routes().once.empty());
    write_text(d / "re7mp_msg_out.json", "{\"msgs\":[{\"id\":10,\"k\":65,\"p\":\"0\"}],\"routes\":{\"all\":[60,65],\"once\":[65]}}");
    CHECK(b.poll_messages(v) && v.size() == 1 && v[0].kind == 65 && b.routes().once.count(65) == 1 && b.routes().all.count(65) == 1 && b.routes().once.count(60) == 0);
    write_text(d / "re7mp_msg_out.json", "{\"msgs\":[{\"id\":11,\"k\":1,\"p\":\"older script\"}],\"routes\":{\"all\":[60]}}");
    CHECK(b.poll_messages(v) && v.size() == 1 && b.routes().once.empty());
    std::vector<InMessage> in;
    InMessage m;
    m.n = 1; m.id = 10; m.kind = 1; m.payload = "he said \"hi\"";
    in.push_back(m);
    CHECK(b.publish_messages(77, in));
    mini::Value jv;
    CHECK(mini::parse(read_text(d / "re7mp_msg_in.json"), jv) && jv.get("epoch")->num == 77 &&
          jv.get("msgs")->arr.size() == 1 && jv.get("msgs")->arr[0].get("p")->str == "he said \"hi\"");
}

static void test_stationary_bot(const fs::path& tmp) {
    const fs::path dir = tmp / "stationary";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.listen_port = 28951;
    cfg.bot_mode = BotMode::Stationary;
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::atomic<int> flags{0};
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 3200, &flags); });
    auto in_xz = [&] {
        double x = 0, z = 0;
        auto t = read_text(dir / "re7mp_in.json");
        json_num(t, "x", x);
        json_num(t, "z", z);
        return std::make_pair(x, z);
    };
    std::this_thread::sleep_for(milliseconds(700));
    auto p1 = in_xz();
    std::this_thread::sleep_for(milliseconds(900));
    auto p2 = in_xz();
    auto s = e.status();
    std::printf("  stationary: bot at (%.2f, %.2f) then (%.2f, %.2f); you at x=%.2f\n", p1.first, p1.second, p2.first,
                p2.second, s.lx);
    CHECK(std::fabs(p1.first - p2.first) < 1e-3 && std::fabs(p1.second - p2.second) < 1e-3);  // it did not move
    CHECK(std::fabs(p1.second - 200.0) < 0.01 && p1.first > 99.9 && p1.first < 100.5);        // parked where you were
    double qy;
    CHECK(json_num(read_text(dir / "re7mp_in.json"), "qy", qy) && std::fabs(qy - 0.6) < 1e-3);  // still copies rotation
    // "Move bot to me" teleports it to where you are now.
    e.teleport_bot_here();
    std::this_thread::sleep_for(milliseconds(400));
    auto p3 = in_xz();
    s = e.status();
    CHECK(std::fabs(p3.first - s.lx) < 0.3 && p3.first > p2.first);
    // (10.26) Switching to "follows you" (it was "beside you" until 10.26) walks on from where it stands, which is next to you now
    e.set_bot_mode(BotMode::Follow);
    std::this_thread::sleep_for(milliseconds(400));
    auto p4 = in_xz();
    s = e.status();
    CHECK(std::hypot(p4.first - s.lx, p4.second - 200.0) < 3.0 && std::fabs(p4.second - 200.0) < 0.05);
    g.join();
    e.stop();
}

// (10.1) The friend's mode (follows, stays put) must decide where the bot stands also while the script's "Copies me" is on (its default since 9.38: it
// used to override the radios, so only a bot standing beside you ever showed). (10.26) The window's radios are gone: the script's F5 key sends the mode
// ("mode:follow" / "mode:stay", kind 11), so this walks the bot through those commands, and "stay" must leave it where it stands (not move it to you).
static void test_bot_modes_with_copy(const fs::path& tmp) {
    const fs::path dir = tmp / "botradios";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = Transport::TcpHost;
    cfg.listen_port = 28993;
    cfg.name = "Tester";
    cfg.bot_mode = BotMode::Follow;
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::atomic<int> gflags{0};
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 6600, &gflags, -0.04); });  // you walk away at 0.8 m/s: a follower has to follow
    auto bot_xz = [&] {
        double x = 0, z = 0;
        const auto t = read_text(dir / "re7mp_in.json");
        json_num(t, "x", x);
        json_num(t, "z", z);
        return std::make_pair(x, z);
    };
    auto moves = [&] {  // does it move? (two readings 0.5 s apart)
        const auto a = bot_xz();
        std::this_thread::sleep_for(milliseconds(500));
        const auto b = bot_xz();
        return std::hypot(b.first - a.first, b.second - a.second);
    };
    std::this_thread::sleep_for(milliseconds(600));
    MsgList sent = {{1, 11, "state:copy"}};
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(1500));
    auto p = bot_xz();
    auto s = e.status();
    const double follow_gap = std::hypot(p.first - s.lx, p.second - 200.0);
    CHECK(follow_gap > 1.6 && follow_gap < 3.0);  // Follows (the default since 10.5) + copy: about 2 m from you
    const double follow_move = moves();
    CHECK(follow_move > 0.1);                     // ...and it keeps walking after you as you walk away (0.8 m/s)
    sent.push_back({2, 11, "mode:stay"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(500));
    const auto stay_at = bot_xz();
    s = e.status();
    const double stay_gap = std::hypot(stay_at.first - s.lx, stay_at.second - 200.0);
    CHECK(stay_gap > 1.6 && stay_gap < 3.8);      // "stay" parks it WHERE IT STANDS (a little behind you by now), it is not moved to you
    const double still_move = moves();
    CHECK(still_move < 0.01);                     // Stays put + copy: it stands
    sent.push_back({3, 11, "mode:follow"});
    write_msgs(dir, sent);
    std::this_thread::sleep_for(milliseconds(700));
    p = bot_xz();
    CHECK(std::hypot(p.first - stay_at.first, p.second - stay_at.second) > 0.3);  // "follow" sets it walking after you again (you are 3 m ahead by now)
    e.set_bot_mode(BotMode::Stationary);          // (the engine call the tests and the CLI still use: parks it at you)
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(moves() < 0.01);
    std::printf("  bot modes with copy: follows %.2f m away and creeps %.2f m, stays put %.3f m (%.2f m from you), follows again\n", follow_gap,
                follow_move, still_move, stay_gap);
    g.join();
    e.stop();
}

static void test_follow_bot(const fs::path& tmp) {
    // (9.37) the pure step: put next to you at first, a walk when close, a run (never faster than 5 m/s) when far, stops 2 m away, never walks through you
    BotFollow f;
    CHECK(bot_follow_step(f, 100.0f, 200.0f, 0.1f) == 0.0f && f.valid && std::fabs(f.x - 102.5f) < 1e-4 && std::fabs(f.z - 200.0f) < 1e-4);
    const float w = bot_follow_step(f, 100.0f, 200.0f, 0.1f);  // 2.5 m away: over the stop distance by 0.5 m -> 1.3 + 0.45 = 1.75 m/s
    CHECK(std::fabs(w - 0.175f) < 1e-4 && std::fabs(f.x - 102.325f) < 1e-3);
    BotFollow g2;
    g2.valid = true; g2.x = 110.0f; g2.z = 200.0f;
    float min_d = 99.0f;
    for (int i = 0; i < 200; ++i) {
        bot_follow_step(g2, 100.0f, 200.0f, 0.1f);
        const float d = std::sqrt((g2.x - 100.0f) * (g2.x - 100.0f) + (g2.z - 200.0f) * (g2.z - 200.0f));
        if (d < min_d) min_d = d;
    }
    CHECK(min_d >= kFollowStop - 1e-3f && std::fabs(g2.x - (100.0f + kFollowStop)) < 1e-2);  // it arrived and stands there
    CHECK(bot_follow_step(g2, 100.0f, 200.0f, 0.1f) == 0.0f);
    BotFollow far_;
    far_.valid = true; far_.x = 130.0f; far_.z = 200.0f;  // 30 m away: capped at 5 m/s
    CHECK(std::fabs(bot_follow_step(far_, 100.0f, 200.0f, 0.1f) - 0.5f) < 1e-4);
    CHECK(std::fabs(bot_follow_step(far_, 100.0f, 200.0f, 5.0f) - 1.25f) < 1e-4);  // a long frame counts as 0.25 s
    CHECK(bot_follow_step(far_, 100.0f, 200.0f, -1.0f) == 0.0f);
    BotFollow gone;
    gone.valid = true; gone.x = 300.0f; gone.z = 200.0f;  // 200 m away (you went through a door into another area): put next to you
    CHECK(bot_follow_step(gone, 100.0f, 200.0f, 0.1f) == 0.0f && std::fabs(gone.x - 102.5f) < 1e-4);
    // in the engine: it ends up about 2 m from you and stays there; "Move bot to me" puts it next to you again
    const fs::path dir = tmp / "follow";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.listen_port = 28953;
    cfg.bot_mode = BotMode::Follow;
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::atomic<int> flags{0};
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 2600, &flags); });
    auto bot_xz = [&] {
        double x = 0, z = 0;
        auto t = read_text(dir / "re7mp_in.json");
        json_num(t, "x", x);
        json_num(t, "z", z);
        return std::make_pair(x, z);
    };
    std::this_thread::sleep_for(milliseconds(1100));
    auto p1 = bot_xz();
    auto s = e.status();
    const double d1 = std::hypot(p1.first - s.lx, p1.second - 200.0);
    std::printf("  follow: bot at (%.2f, %.2f), you at x=%.2f: %.2f m apart\n", p1.first, p1.second, s.lx, d1);
    CHECK(d1 > 1.8 && d1 < 2.7 && std::fabs(p1.second - 200.0) < 0.05);
    e.teleport_bot_here();
    std::this_thread::sleep_for(milliseconds(300));
    auto p2 = bot_xz();
    s = e.status();
    CHECK(std::hypot(p2.first - s.lx, p2.second - 200.0) < 3.0 && p2.first > p1.first - 0.5);
    e.set_bot_mode(BotMode::Stationary);  // (10.26; was "beside you") parked: it is put where you are now and stands there
    std::this_thread::sleep_for(milliseconds(300));
    auto p3 = bot_xz();
    s = e.status();
    CHECK(std::hypot(p3.first - s.lx, p3.second - 200.0) < 0.6 && std::fabs(p3.second - 200.0) < 0.05);
    std::this_thread::sleep_for(milliseconds(400));
    auto p3b = bot_xz();
    CHECK(std::fabs(p3b.first - p3.first) < 1e-3 && std::fabs(p3b.second - p3.second) < 1e-3);
    g.join();
    e.stop();
}

static void test_bot_pose_schedule() {
    // The pure schedule: nothing before the first time, then block 3.5 s, walk, crouch 3 s, walk, heal 3.6 s, walk, round again.
    CHECK(bot_pose_flags(0.0f, 4.0f) == 0 && bot_pose_flags(3.9f, 4.0f) == 0);
    CHECK(bot_pose_flags(4.0f, 4.0f) == kFlagPoseGuard && bot_pose_flags(7.4f, 4.0f) == kFlagPoseGuard);
    CHECK(bot_pose_flags(7.6f, 4.0f) == 0 && bot_pose_flags(8.4f, 4.0f) == 0);
    CHECK(bot_pose_flags(8.6f, 4.0f) == kFlagPoseCrouch && bot_pose_flags(11.4f, 4.0f) == kFlagPoseCrouch);
    CHECK(bot_pose_flags(11.6f, 4.0f) == 0 && bot_pose_flags(12.4f, 4.0f) == 0);
    CHECK(bot_pose_flags(12.6f, 4.0f) == kFlagPoseHeal && bot_pose_flags(16.0f, 4.0f) == kFlagPoseHeal);
    CHECK(bot_pose_flags(16.2f, 4.0f) == 0 && bot_pose_flags(19.9f, 4.0f) == 0);
    CHECK(bot_pose_flags(20.1f, 4.0f) == kFlagPoseGuard && bot_pose_flags(24.7f, 4.0f) == kFlagPoseCrouch &&
          bot_pose_flags(28.6f, 4.0f) == kFlagPoseHeal);                                                   // the loop repeats
    CHECK(bot_pose_flags(5.0f, -1.0f) == 0 && bot_pose_flags(500.0f, -1.0f) == 0);                          // negative = never
    for (float s = 0; s < 120.0f; s += 0.05f) {  // never two bits at once, never anything outside the three pose bits
        const uint16_t f = bot_pose_flags(s, 2.0f);
        CHECK(f == 0 || f == kFlagPoseGuard || f == kFlagPoseHeal || f == kFlagPoseCrouch);
    }
    CHECK(kFlagPoseCrouch == 256 && kFlagPoseMask == (64 | 128 | 256));  // (the Lua script uses the same numbers)
    CHECK((kFlagPoseMask & (kFlagReady | kFlagDiffMask | kFlagSeesReady | kFlagGo | kFlagNoPose)) == 0);  // no clash with the other bits
}

static void test_bot_poses(const fs::path& tmp) {
    // The loopback bot blocks, crouches, then heals, so the stand-in's poses can be watched alone. The first block starts at once.
    const fs::path dir = tmp / "botposes";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.listen_port = 28971;
    cfg.bot_pose_first_s = 0.0f;
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 13500); });
    bool saw_guard = false, saw_heal = false, saw_crouch = false, both = false, in_order = false;
    int ready_bits = 0;
    const auto until = std::chrono::steady_clock::now() + milliseconds(13000);
    while (std::chrono::steady_clock::now() < until) {
        double v = -1;
        json_num(read_text(dir / "re7mp_in.json"), "flags", v);
        const int f = static_cast<int>(v);
        if (f > 0) {
            const int bits = f & kFlagPoseMask;
            if (bits != 0 && (bits & (bits - 1)) != 0) both = true;  // two pose bits in one packet
            if (f & kFlagPoseGuard) saw_guard = true;
            if (f & kFlagPoseCrouch) saw_crouch = true;
            if ((f & kFlagPoseHeal) && saw_crouch && saw_guard) in_order = true;
            if (f & kFlagPoseHeal) saw_heal = true;
            ready_bits |= f & ~static_cast<int>(kFlagPoseMask);
        }
        std::this_thread::sleep_for(milliseconds(50));
    }
    g.join();
    e.stop();
    std::printf("  bot poses: guard=%d crouch=%d heal=%d\n", saw_guard, saw_crouch, saw_heal);
    CHECK(saw_guard && saw_crouch && saw_heal && in_order);  // block, then crouch, then heal
    CHECK(!both);
    CHECK(ready_bits == 0);  // it never claims to be ready: only pose bits were set

    // Switched off: the same run with a negative start shows no pose bits at all.
    const fs::path dir2 = tmp / "botposes_off";
    Engine e2;
    Config c2 = cfg;
    c2.data_dir = dir2;
    c2.listen_port = 28973;
    c2.bot_pose_first_s = -1.0f;
    CHECK(e2.start(c2, err));
    fs::create_directories(dir2);
    std::thread g2([&] { fake_game(dir2, 100.0, 200.0, 2500); });
    bool any = false;
    const auto until2 = std::chrono::steady_clock::now() + milliseconds(2300);
    while (std::chrono::steady_clock::now() < until2) {
        double v = -1;
        json_num(read_text(dir2 / "re7mp_in.json"), "flags", v);
        if (v > 0 && (static_cast<int>(v) & kFlagPoseMask)) any = true;
        std::this_thread::sleep_for(milliseconds(50));
    }
    g2.join();
    e2.stop();
    CHECK(!any);
}

static void test_loopback_messages_and_tcp(const fs::path& tmp, Transport transport, uint16_t port, const char* label) {
    const fs::path dir = tmp / (std::string("lbm_") + label);
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = transport;
    cfg.listen_port = port;
    cfg.name = "Tester";
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::atomic<int> flags{0};
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 2600, &flags); });
    std::this_thread::sleep_for(milliseconds(900));  // TCP needs a moment to connect
    write_msgs(dir, {{1, 1, "hello bot"}});
    std::this_thread::sleep_for(milliseconds(500));
    auto chat = inbox_payloads(dir, 1);
    CHECK(chat.size() == 1 && chat[0] == "echo: hello bot");
    write_msgs(dir, {{1, 1, "hello bot"}, {2, 2, "10.00;1.50;-4.25"}});
    std::this_thread::sleep_for(milliseconds(500));
    auto pings = inbox_payloads(dir, 2);
    CHECK(pings.size() == 1 && pings[0] == "10.00;1.50;-4.25");
    CHECK(inbox_payloads(dir, 1).size() == 1);  // the first message was not sent a second time
    CHECK(inbox_size(dir) == 2);
    g.join();
    auto s = e.status();
    std::printf("  %s loopback: sent=%llu recv=%llu msgs sent=%llu recv=%llu\n", label, (unsigned long long)s.sent,
                (unsigned long long)s.received, (unsigned long long)s.messages_sent,
                (unsigned long long)s.messages_received);
    CHECK(s.game_hooked && s.peer_active && s.remote_name == "Ethan's friend");
    CHECK(s.messages_sent == 2 && s.messages_received == 2);
    auto log = e.drain_log();
    CHECK(count_lines(log, "never confirmed") == 0);
    CHECK(count_lines(log, "TCP: connected to the host") == 1);
    e.stop();
}

static void test_tcp_network(const fs::path& tmp) {
    Engine host, join;
    Config ch, cj;
    ch.data_dir = tmp / "tcp_host";
    cj.data_dir = tmp / "tcp_join";
    ch.mode = cj.mode = Mode::Network;
    ch.transport = Transport::TcpHost;
    cj.transport = Transport::TcpJoin;
    ch.listen_port = 28941;
    cj.peer_host = "127.0.0.1";
    cj.peer_port = 28941;
    ch.name = "Hosty";
    cj.name = "Joiny";
    std::string err;
    CHECK(host.start(ch, err));
    std::atomic<int> fa{0}, fb{kFlagReady | (2 << 1)};
    std::thread g1([&] { fake_game(ch.data_dir, 10.0, 10.0, 5600, &fa); });  // (13.188: 3800; the games stopped 0.1 s after the joiner was back, and it failed by chance)
    std::thread g2([&] { fake_game(cj.data_dir, -50.0, 70.0, 5600, &fb); });
    std::this_thread::sleep_for(milliseconds(400));
    CHECK(join.start(cj, err));  // the joiner starts after the host and connects on its own
    std::this_thread::sleep_for(milliseconds(1800));
    auto sh = host.status(), sj = join.status();
    std::printf("  tcp: host sees %s at x=%.2f, joiner sees %s at x=%.2f\n", sh.remote_name.c_str(), sh.rx,
                sj.remote_name.c_str(), sj.rx);
    CHECK(sh.peer_active && sj.peer_active && sh.remote_name == "Joiny" && sj.remote_name == "Hosty");
    CHECK(std::fabs(sh.rx - (-50.0)) < 2 && std::fabs(sj.rx - 10.0) < 2);
    double v = -1;
    json_num(read_text(ch.data_dir / "re7mp_in.json"), "flags", v);
    CHECK(static_cast<int>(v) == (kFlagReady | (2 << 1)));  // ready flags cross over TCP too

    // Reliable messages both ways.
    write_msgs(ch.data_dir, {{1, 1, "from host"}});
    write_msgs(cj.data_dir, {{1, 1, "from joiner"}});
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(inbox_payloads(join.status().running ? cj.data_dir : cj.data_dir, 1) == std::vector<std::string>{"from host"});
    CHECK(inbox_payloads(ch.data_dir, 1) == std::vector<std::string>{"from joiner"});

    // The host goes away and comes back: the joiner reconnects by itself.
    host.stop();
    std::this_thread::sleep_for(milliseconds(300));
    CHECK(host.start(ch, err));
    std::this_thread::sleep_for(milliseconds(2200));
    sh = host.status();
    sj = join.status();
    CHECK(sh.peer_active && sj.peer_active);
    auto logj = join.drain_log();
    CHECK(count_lines(logj, "TCP connection lost") >= 1 && count_lines(logj, "TCP: connected to the host") >= 2);
    // 10.19a: the logs say who connected: the joiner which address the host sees, the host where the connection came from
    CHECK(count_lines(logj, "(the host sees you as 127.0.0.1)") >= 2);
    auto logh = host.drain_log();
    CHECK(count_lines(logh, "TCP: the other player connected (from 127.0.0.1)") >= 1);
    g1.join();
    g2.join();
    host.stop();
    join.stop();

    // A host that only allows one address ignores everyone else.
    Config restricted = ch;
    restricted.data_dir = tmp / "tcp_restricted";
    restricted.peer_host = "127.0.0.2";  // not who will connect (we connect from 127.0.0.1)
    restricted.listen_port = 28943;
    Config c3 = cj;
    c3.data_dir = tmp / "tcp_restricted_join";
    c3.peer_port = 28943;
    Engine r, j3;
    CHECK(r.start(restricted, err) && j3.start(c3, err));
    std::thread g3([&] { fake_game(restricted.data_dir, 0, 0, 1500, nullptr); });
    std::thread g4([&] { fake_game(c3.data_dir, 5, 5, 1500, nullptr); });
    g3.join();
    g4.join();
    CHECK(!r.status().peer_active && !j3.status().peer_active);
    std::this_thread::sleep_for(milliseconds(2500));  // (the joiner connects once a second and is turned away each time)
    CHECK(!r.status().peer_active && !j3.status().peer_active);
    // 10.19a: nothing is silent any more (over Radmin VPN a joiner saw only "connected", then "read failed", and the host's log said nothing).
    auto logr = r.drain_log();
    auto logj3 = j3.drain_log();
    CHECK(count_lines(logr, "TCP: turned away a connection from 127.0.0.1: the 'Allow only' box allows only 127.0.0.2") == 1);  // once, not every second
    CHECK(count_lines(logj3, "(the host sees you as 127.0.0.1)") >= 2);
    CHECK(count_lines(logj3, "TCP connection lost (") >= 2);
    CHECK(count_lines(logj3, "TCP: the host takes the connection and drops it at once") >= 1);  // after the second time
    CHECK(count_lines(logj3, "the 'Allow only' box in re7mp.exe is empty") >= 1);
    r.stop();
    j3.stop();
}

static void test_message_retransmission(const fs::path& tmp) {
    Engine a, b;
    Config ca, cb;
    ca.data_dir = tmp / "mr_a";
    cb.data_dir = tmp / "mr_b";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost;
    cb.transport = Transport::TcpJoin;
    ca.listen_port = 28961;
    cb.peer_host = "127.0.0.1";
    cb.peer_port = 28961;
    std::string err;
    CHECK(a.start(ca, err));
    std::this_thread::sleep_for(milliseconds(200));
    write_msgs(ca.data_dir, {{1, 7, "sent before B existed"}});
    std::this_thread::sleep_for(milliseconds(1000));
    CHECK(b.start(cb, err));  // B appears late: A keeps the message until B has connected and acked it
    std::this_thread::sleep_for(milliseconds(1200));
    auto got = inbox_payloads(cb.data_dir, 7);
    CHECK(got.size() == 1 && got[0] == "sent before B existed");  // delivered exactly once despite resends
    auto loga = a.drain_log();
    CHECK(count_lines(loga, "never confirmed") == 0);
    a.stop();
    b.stop();
}

// ---- (13.135) messages for a game that stands still in a load ----------------------------------
// (13.136) when the launcher looks for an update, when it asks, and what a bug report says about the version
static void test_update_ask() {
    UpdateAsk a;
    CHECK(!a.look(false, false, 0));
    CHECK(!a.look(true, true, 1000));
    CHECK(!a.look(true, true, 500000));       // nothing while they play
    CHECK(!a.look(true, false, 500000));      // RE7 closed
    CHECK(!a.look(true, false, 502900));
    CHECK(a.look(true, false, 503000));       // one look, 3 s later
    CHECK(!a.look(false, false, 510000));     // and the session stopped soon after
    CHECK(!a.look(false, false, 513000));
    CHECK(!a.look(false, false, 562900));
    CHECK(a.look(false, false, 563000));      // a second look, but not within the same minute
    CHECK(!a.look(false, false, 900000));     // and then none
    CHECK(!a.ask("", false, false));
    CHECK(!a.ask("v1", true, false));         // never in a session
    CHECK(!a.ask("v1", false, true));         // nor while RE7 runs
    CHECK(a.ask("v1", false, false));
    CHECK(!a.ask("v1", false, false));        // once
    CHECK(a.ask("v2", false, false));
    CHECK(version_word(true, false, "v0.13 alpha 93", "v0.13 alpha 92").old);
    CHECK(version_word(true, true, "v0.13 alpha 93", "v0.13 alpha 92").old);   // still known while it looks again
    CHECK(!version_word(true, false, "", "v0.13 alpha 93").old);
    CHECK(version_word(true, false, "", "v0.13 alpha 93").text.find("newest version (v0.13 alpha 93)") != std::string::npos);
    CHECK(version_word(false, true, "", "x").text.rfind("Looking", 0) == 0);
    CHECK(version_word(false, false, "", "x").text.rfind("Not known", 0) == 0);  // never "newest" without having looked
}

static void test_inbox() {
    const std::set<uint16_t> late = {51};
    const auto msg = [](uint16_t k) { InMessage m; m.kind = k; return m; };
    Inbox old;  // a script that never says what it has read: the newest 64, as before
    for (int i = 0; i < 200; ++i) old.push(msg(3), 0, late);
    CHECK(old.window().size() == 64 && old.window().front().n == 137 && old.window().back().n == 200 && old.top() == 200);
    Inbox b;
    CHECK(!b.got(0));
    for (int i = 0; i < 200; ++i) b.push(msg(3), 0, late);
    CHECK(b.waiting() == 200 && b.window().size() == 64 && b.window().front().n == 1 && b.lost() == 0);  // the oldest 64
    CHECK(b.got(64) && b.window().front().n == 65);
    CHECK(!b.got(64));  // nothing new: not written again
    CHECK(b.got(128) && b.got(192) && b.window().size() == 8);
    CHECK(!b.got(200) && b.waiting() == 0);  // the file held all of them: no need to write it
    b.push(msg(3), 0, late);
    CHECK(b.window().size() == 1 && b.window()[0].n == 201);
    // gun parts (51) are left out when they are old, and only when the file cannot hold everything
    Inbox c;
    c.got(0);
    for (int i = 0; i < 60; ++i) c.push(msg(i % 2 ? 51 : 3), i, late);
    c.push(msg(3), 60000, late);
    CHECK(c.waiting() == 61 && c.skipped() == 0);
    for (int i = 0; i < 4; ++i) c.push(msg(51), 60000, late);
    CHECK(c.skipped() == 30 && c.waiting() == 35 && c.lost() == 0);  // the 4 new ones stay
    Inbox d;  // a game that is gone for good does not fill the memory, and what is lost is counted
    d.got(0);
    for (size_t i = 0; i < Inbox::kMost + 10; ++i) d.push(msg(3), 0, late);
    CHECK(d.waiting() == Inbox::kMost && d.lost() == 10 && d.window().front().n == 11);
}

// Two launchers. B's game reads one message, then stands still in a load while A's sends 200 (kind 7), 20 at a time: B must get every one, in order.
static void test_frozen_game(const fs::path& tmp) {
    Engine a, b;
    Config ca, cb;
    ca.data_dir = tmp / "fg_a";
    cb.data_dir = tmp / "fg_b";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost;
    cb.transport = Transport::TcpJoin;
    ca.listen_port = 28967;
    cb.peer_host = "127.0.0.1";
    cb.peer_port = 28967;
    std::string err;
    CHECK(a.start(ca, err));
    CHECK(b.start(cb, err));
    // B's script: reads its inbox, says how far
    uint64_t last = 0;
    std::vector<std::string> heard;
    const auto read_b = [&]() {
        mini::Value v;
        if (!mini::parse(read_text(cb.data_dir / "re7mp_msg_in.json"), v) || !v.get("msgs") || !v.get("epoch")) return false;
        CHECK(v.get("msgs")->arr.size() <= 64);
        for (auto& m : v.get("msgs")->arr) {
            const auto n = static_cast<uint64_t>(m.get("n")->num);
            if (n <= last) continue;
            last = n;
            if (static_cast<int>(m.get("k")->num) == 7) heard.push_back(m.get("p")->str);
        }
        write_text(cb.data_dir / "re7mp_msg_out.json", "{\"msgs\":[],\"got\":" + std::to_string(last) + ",\"gotep\":" + std::to_string(static_cast<uint32_t>(v.get("epoch")->num)) + "}");
        return true;
    };
    write_msgs(ca.data_dir, {{1, 7, "m0"}});
    for (int i = 0; i < 60 && heard.empty(); ++i) {
        std::this_thread::sleep_for(milliseconds(50));
        read_b();
    }
    CHECK(heard.size() == 1);
    for (int part = 0; part < 10; ++part) {  // B's game reads nothing during this
        MsgList l;
        for (int i = 1; i <= 20; ++i) l.push_back({static_cast<uint64_t>(1 + part * 20 + i), 7, "m" + std::to_string(part * 20 + i)});
        write_msgs(ca.data_dir, l);
        std::this_thread::sleep_for(milliseconds(120));
    }
    for (int i = 0; i < 60 && heard.size() < 201; ++i) {
        std::this_thread::sleep_for(milliseconds(50));
        read_b();
    }
    CHECK(heard.size() == 201);
    bool in_order = heard.size() == 201;
    for (size_t i = 0; in_order && i < heard.size(); ++i) in_order = heard[i] == "m" + std::to_string(i);
    CHECK(in_order);
    a.stop();
    b.stop();
}

// ---- enemy snapshots (state blobs) -----------------------------------------------------------

// What the Lua script does: write the latest enemy snapshot.
static void write_state(const fs::path& dir, uint64_t seq, const std::string& payload) {
    write_text(dir / "re7mp_state_out.json", "{\"seq\":" + std::to_string(seq) + ",\"p\":" + json_quote(payload) + "}");
}
// What the Lua script reads: the blob (and its count) currently in re7mp_state_in.json.
static bool read_state(const fs::path& dir, std::string& payload, double* n = nullptr) {
    mini::Value v;
    if (!mini::parse(read_text(dir / "re7mp_state_in.json"), v)) return false;
    const mini::Value* p = v.get("p");
    if (!p) return false;
    payload = p->str;
    if (n) {
        const mini::Value* c = v.get("n");
        *n = c ? c->num : 0;
    }
    return true;
}

static uint16_t& kind_dummy_ref() {
    static uint16_t k = 0;
    return k;
}

static void test_state_packets(const fs::path& tmp) {
    const std::string blob = "Em2000,1.50,0.00,-2.25,0,0.7,0,0.7,820,1,3,12,45.5;Em6100,3.00,0.00,4.00,0,0,0,1,-1,1,0,0,0";
    auto pkt = encode_state(11, 5, blob);
    uint32_t sess = 0, seq = 0;
    std::string out;
    CHECK(pkt.size() == sizeof(StateFixed) + blob.size() && sizeof(StateFixed) == 18);
    CHECK(decode_state(pkt.data(), pkt.size(), sess, seq, out) && sess == 11 && seq == 5 && out == blob);
    CHECK(peek_type(pkt.data(), pkt.size()) == static_cast<int>(PacketType::State));
    CHECK(!decode_state(pkt.data(), pkt.size() - 1, sess, seq, out));    // truncated
    CHECK(!decode_state(pkt.data(), pkt.size() + 1, sess, seq, out));    // trailing byte
    CHECK(encode_state(1, 1, "").empty());                               // nothing to send
    CHECK(encode_state(1, 1, std::string(kMaxStatePayload, 'x')).size() == sizeof(StateFixed) + kMaxStatePayload);
    CHECK(encode_state(1, 1, std::string(kMaxStatePayload + 1, 'x')).empty());  // too long
    CHECK(encode_state(1, 1, std::string("a\nb")).empty());              // control character
    CHECK(encode_state(1, 1, std::string("\xff\xfe")).empty());          // not UTF-8
    auto bad = pkt;
    bad[sizeof(Header) + 4] = 0;  // length 0 in the header
    bad[sizeof(Header) + 5] = 0;
    CHECK(!decode_state(bad.data(), bad.size(), sess, seq, out));
    CHECK(!decode_message(pkt.data(), pkt.size(), sess, seq, kind_dummy_ref(), out));  // a state packet is not a message

    // The bridge: Lua writes the snapshot, the engine polls it once per change and publishes received ones.
    const fs::path d = tmp / "state_bridge";
    fs::create_directories(d);
    FileBridge b(d);
    LocalState ls;
    CHECK(!b.poll_state(ls));  // no file yet
    write_state(d, 1, blob);
    CHECK(b.poll_state(ls) && ls.lua_seq == 1 && ls.payload == blob);
    CHECK(!b.poll_state(ls));  // unchanged
    write_state(d, 2, "Em3000,0,0,0,0,0,0,1,-1,1,0,0,0");
    CHECK(b.poll_state(ls) && ls.lua_seq == 2);
    write_text(d / "re7mp_state_out.json", "{\"seq\":3,\"p\":\"half writ");  // caught mid-write: retried
    CHECK(!b.poll_state(ls));
    write_state(d, 3, "x,y\nz");  // control character in the payload: refused
    CHECK(!b.poll_state(ls));
    write_state(d, 4, "ok");
    CHECK(b.poll_state(ls) && ls.lua_seq == 4);
    CHECK(b.publish_state(77, 3, "quote\" and \\ slash"));
    std::string got;
    double n = 0;
    CHECK(read_state(d, got, &n) && got == "quote\" and \\ slash" && n == 3);
    b.clear_stale();
    CHECK(!fs::exists(d / "re7mp_state_in.json") && !fs::exists(d / "re7mp_state_out.json"));
}

// Two engines over TCP: the host's snapshot reaches the joiner (latest wins).
static void test_state_over_tcp(const fs::path& tmp) {
    Engine host, join;
    Config ch, cj;
    ch.data_dir = tmp / "st_host";
    cj.data_dir = tmp / "st_join";
    ch.mode = cj.mode = Mode::Network;
    ch.transport = Transport::TcpHost;
    cj.transport = Transport::TcpJoin;
    ch.listen_port = 28981;
    cj.peer_host = "127.0.0.1";
    cj.peer_port = 28981;
    std::string err;
    CHECK(host.start(ch, err) && join.start(cj, err));
    std::thread g1([&] { fake_game(ch.data_dir, 0, 0, 2800, nullptr); });
    std::thread g2([&] { fake_game(cj.data_dir, 5, 5, 2800, nullptr); });
    std::this_thread::sleep_for(milliseconds(1300));  // connected
    const std::string a = "Em2000,1.00,0.00,2.00,0,0,0,1,500,1,0,0,0";
    const std::string b = "Em2000,1.50,0.00,2.50,0,0,0,1,480,1,0,0,0;Em3000,9.00,0.00,9.00,0,0,0,1,-1,1,0,0,0";
    write_state(ch.data_dir, 1, a);
    std::this_thread::sleep_for(milliseconds(300));
    std::string got;
    double n = 0;
    CHECK(read_state(cj.data_dir, got, &n) && got == a && n == 1);
    write_state(ch.data_dir, 2, b);
    std::this_thread::sleep_for(milliseconds(300));
    CHECK(read_state(cj.data_dir, got, &n) && got == b && n == 2);
    CHECK(!fs::exists(ch.data_dir / "re7mp_state_in.json"));  // the host received nothing, so nothing was published
    g1.join();
    g2.join();
    CHECK(host.status().states_sent == 2 && join.status().states_received == 2 && join.status().states_sent == 0);
    host.stop();
    join.stop();
}

// ---- saves -----------------------------------------------------------------------------------

static std::vector<uint8_t> random_bytes(size_t n, uint32_t seed) {
    std::vector<uint8_t> v(n);
    uint32_t x = seed * 2654435761u + 1;
    for (auto& b : v) {
        x = x * 1664525u + 1013904223u;
        b = static_cast<uint8_t>(x >> 24);
    }
    return v;
}
static void write_bytes(const fs::path& p, const std::vector<uint8_t>& v) {
    fs::create_directories(p.parent_path());
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(v.data()), static_cast<std::streamsize>(v.size()));
}
static std::vector<uint8_t> read_bytes(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static void test_file_packets() {
    CHECK(crc32("123456789", 9) == 0xCBF43926u);
    const auto data = random_bytes(5000, 1);
    auto b = encode_file_begin(7, 3, 5000, crc32(data.data(), data.size()), 12, "CO-OP Alice 2026-11-06 21:04");
    uint32_t id, total, crc;
    uint16_t slot;
    std::string label;
    CHECK(decode_file_begin(b.data(), b.size(), id, total, crc, slot, label) && id == 3 && total == 5000 && slot == 12 &&
          label == "CO-OP Alice 2026-11-06 21:04");
    CHECK(!decode_file_begin(b.data(), b.size() - 1, id, total, crc, slot, label));
    auto bad = encode_file_begin(7, 3, 0, 1, 1, "x");  // empty file
    CHECK(!decode_file_begin(bad.data(), bad.size(), id, total, crc, slot, label));
    bad = encode_file_begin(7, 3, static_cast<uint32_t>(kMaxFileBytes + 1), 1, 1, "x");  // too big
    CHECK(!decode_file_begin(bad.data(), bad.size(), id, total, crc, slot, label));
    bad = encode_file_begin(7, 3, 10, 1, 1, std::string("a\nb"));  // control character in the label
    CHECK(!decode_file_begin(bad.data(), bad.size(), id, total, crc, slot, label));
    auto c = encode_file_chunk(7, 3, 4096, data.data() + 4096, 904);
    uint32_t cid, off;
    const uint8_t* bytes;
    size_t n;
    CHECK(decode_file_chunk(c.data(), c.size(), cid, off, bytes, n) && cid == 3 && off == 4096 && n == 904 &&
          std::memcmp(bytes, data.data() + 4096, 904) == 0);
    CHECK(!decode_file_chunk(c.data(), c.size() + 1, cid, off, bytes, n));
    auto e = make_file_end(7, 3);
    CHECK(decode_file_end(&e, sizeof(e), cid) && cid == 3);
}

static void test_save_sync_units(const fs::path& tmp) {
    // RE7's real names (from a real save folder): manual saves are dataNNNSlot.bin, the Autosave is data000.bin
    CHECK(parse_slot("data001Slot.bin") == 1 && parse_slot("DATA012SLOT.BIN") == 12 && parse_slot("data011Slot.bin") == 11);
    CHECK(parse_slot("data000.bin") == -1 && parse_slot("data000Slot.bin") == -1);  // the Autosave is not a slot
    CHECK(parse_slot("data00-1.bin") == -1 && parse_slot("data00-92.bin") == -1 && parse_slot("data012.bin") == -1);  // system files, old guess
    CHECK(parse_slot("data99Slot.bin") == -1 && parse_slot("remotecache.vdf") == -1 && parse_slot("data012Slot.bin.tmp") == -1 &&
          parse_slot("data012Slot.bin.re7mp_tmp") == -1 && parse_slot("dataabcSlot.bin") == -1);
    CHECK(slot_filename(7) == "data007Slot.bin" && parse_slot(slot_filename(42)) == 42);

    // Finding the save folder: the account folder with the newest save wins.
    const fs::path steam = tmp / "SteamSaves";
    write_text(steam / "userdata" / "111" / "418370" / "remote" / "win64_save" / "data000.bin", "old");
    write_text(steam / "userdata" / "222" / "418370" / "remote" / "win64_save" / "data001Slot.bin", "x");
    fs::create_directories(steam / "userdata" / "333" / "730" / "remote");  // another game
    std::this_thread::sleep_for(milliseconds(30));
    write_text(steam / "userdata" / "222" / "418370" / "remote" / "win64_save" / "data002Slot.bin", "newest");
    auto dirs = find_save_dirs(steam);
    CHECK(dirs.size() == 2 && dirs[0] == steam / "userdata" / "222" / "418370" / "remote" / "win64_save");

    // Slot picking never lands on a single-player save.
    const fs::path d = tmp / "slots";
    fs::create_directories(d);
    CoopManifest m(tmp / "slots_manifest.json");
    CHECK(pick_slot(d, 5, m) == 1);                        // 9.22: an empty folder: slot 1, not the sender's number
    write_text(d / "data005Slot.bin", "mine");
    CHECK(pick_slot(d, 5, m) == 6);                        // one past the highest save, even though the sender's slot number is taken
    write_text(d / "data001Slot.bin", "mine too");
    CHECK(pick_slot(d, 5, m) == 6);
    write_text(d / "data014Slot.bin", "mine, far up");
    CHECK(pick_slot(d, 3, m) == 15);                       // the sender's slot 3 is free here, but the save goes after the highest one
    fs::remove(d / "data014Slot.bin");
    write_text(d / "data000.bin", "the autosave");         // never a slot to put a co-op save in, never listed
    CHECK(pick_slot(d, 0, m) == 6);                        // the sender's "slot 0" (an old exe sending its autosave) goes after the highest too
    CoopEntry e;
    e.slot = 6;
    e.from_slot = 5;
    e.label = "CO-OP Bob 2026-11-06 20:00";
    e.from = "Bob";
    e.crc = 1234;
    m.upsert(e);
    write_text(d / "data006Slot.bin", "the copy we installed");
    CHECK(pick_slot(d, 5, m) == 6);                        // the same save again (sender slot 5): it replaces the copy we installed
    CHECK(pick_slot(d, 4, m) == 7);                        // another save of theirs: a new slot, the old copy stays
    CHECK(m.is_coop_slot(6) && !m.is_coop_slot(1) && m.has_crc(1234) && !m.has_crc(1));
    CHECK(m.is_received_slot(6));
    // A save you made yourself and sent is co-op too, but an incoming save may not replace it.
    CoopEntry mine;
    mine.slot = 7;
    mine.label = "CO-OP Me 2026-11-07 12:00";
    mine.role = "sent";
    mine.partner = "Bob";
    mine.crc = 777;
    mine.size = 4;
    m.upsert(mine);
    write_text(d / "data007Slot.bin", "mine");
    CHECK(m.is_coop_slot(7) && !m.is_received_slot(7) && pick_slot(d, 7, m) != 7);
    CHECK(list_occupied(d) == (std::vector<int>{1, 5, 6, 7}));  // the autosave (data000.bin) is not listed
    CHECK(m.save("last \"event\"", true, list_occupied(d), "C:\\Steam\\userdata\\759758082\\418370\\remote\\win64_save"));
    {
        std::ifstream f(tmp / "slots_manifest.json", std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        const std::string js = ss.str();
        CHECK(js.find("\"tag\":\"[CO-OP: sent to Bob]\"") != std::string::npos);  // what the Load screen shows for slot 7: YOUR save, sent to Bob
        CHECK(js.find("\"tag\":\"[CO-OP: Bob]\"") != std::string::npos);          // ...and for slot 6: the copy received from Bob
        CHECK(js.find("\"occupied\":[1,5,6,7]") != std::string::npos);
        CHECK(js.find("\"dir\":\"C:\\\\Steam\\\\userdata\\\\759758082") != std::string::npos);  // the watched folder, escaped
        CHECK(js.find("\"role\":\"sent\"") != std::string::npos && js.find("\"role\":\"received\"") != std::string::npos);
    }
    CoopManifest m2(tmp / "slots_manifest.json");
    m2.load();
    CHECK(m2.entries().size() == 2 && m2.entries()[0].label == "CO-OP Bob 2026-11-06 20:00" && m2.entries()[0].crc == 1234);
    CHECK(m2.entries()[1].role == "sent" && m2.entries()[1].partner == "Bob" && m2.entries()[1].slot == 7);
    CHECK(CoopManifest::tag_for(m2.entries()[0]) == "[CO-OP: Bob]" && CoopManifest::tag_for(m2.entries()[1]) == "[CO-OP: sent to Bob]");
    {   // where a received copy came from and why it is where it is survives a restart
        CoopEntry r;
        r.slot = 12;
        r.label = "CO-OP Bob 2026-11-08 03:00";
        r.from = r.partner = "Bob";
        r.crc = 99;
        r.from_slot = 10;
        r.why = "slot 10 here holds a save of your own, so it went into the lowest free slot";
        CoopManifest mw(tmp / "why_manifest.json");
        mw.upsert(r);
        CHECK(mw.save("x", true));
        CoopManifest mr(tmp / "why_manifest.json");
        mr.load();
        CHECK(mr.entries().size() == 1 && mr.entries()[0].from_slot == 10 && mr.entries()[0].why == r.why);
    }
    for (int i = 1; i <= kMaxSlot; ++i) {
        if (!fs::exists(d / slot_filename(i))) write_text(d / slot_filename(i), "x");
    }
    CHECK(pick_slot(d, 9, m2) == 6);                       // full, but a co-op slot (the copy we installed in 6) can still be replaced
    CoopManifest m3(tmp / "no_manifest.json");
    CHECK(pick_slot(d, 7, m3) == -1);                      // everything holds a single-player save

    // (9.32) The game lists 15 saves: nothing is ever put past slot 15, and a full folder replaces the OLDEST copy we installed.
    CHECK(kMaxSlot == 15);
    {
        const fs::path d15 = tmp / "slots15";
        fs::create_directories(d15);
        CoopManifest mm(tmp / "slots15_manifest.json");
        write_text(d15 / "data015Slot.bin", "mine, the last slot");
        write_text(d15 / "data016Slot.bin", "a file past 15 that an older build made");
        // the highest save is past 15: nothing is free "past the highest"; the lowest free slot is used, never 17
        SlotPick pk = pick_slot_ex(d15, 3, mm);
        CHECK(pk.slot == 1 && pk.how == SlotChoice::LowestFree);
        // a highest save of 14: slot 15 is one past it
        fs::remove(d15 / "data015Slot.bin");
        fs::remove(d15 / "data016Slot.bin");
        write_text(d15 / "data014Slot.bin", "mine");
        pk = pick_slot_ex(d15, 3, mm);
        CHECK(pk.slot == 15 && pk.how == SlotChoice::OnePastHighest);
        // slot 15 taken too: the lowest free slot (the Autosave is not one)
        write_text(d15 / "data015Slot.bin", "mine");
        write_text(d15 / "data000.bin", "autosave");
        pk = pick_slot_ex(d15, 3, mm);
        CHECK(pk.slot == 1 && pk.how == SlotChoice::LowestFree);
        // every slot taken and none of them a copy of ours: no slot, and never one past 15
        for (int i = 1; i <= kMaxSlot; ++i) {
            if (!fs::exists(d15 / slot_filename(i))) write_text(d15 / slot_filename(i), "mine");
        }
        pk = pick_slot_ex(d15, 3, mm);
        CHECK(pk.slot == -1 && pk.how == SlotChoice::None && pick_slot(d15, 3, mm) == -1);
        // three copies we installed (slots 9, 4, 11), received at different times: the oldest goes first, whatever its number
        auto copy = [&](int slot, const char* when, const char* from, int from_slot) {
            CoopEntry c;
            c.slot = slot;
            c.when = when;
            c.from = c.partner = from;
            c.from_slot = from_slot;
            c.role = "received";
            c.crc = static_cast<uint32_t>(100 + slot);
            mm.upsert(c);
        };
        copy(9, "2026-11-01 10:00", "Bob", 2);
        copy(4, "2026-11-05 10:00", "Bob", 3);
        copy(11, "2026-11-03 10:00", "Bob", 4);
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 9 && pk.how == SlotChoice::ReplacedOldestCopy && pk.replaced_when == "2026-11-01 10:00" && pk.replaced_from == "Bob");
        // the same save again still replaces ITS copy, not the oldest
        pk = pick_slot_ex(d15, 3, mm);
        CHECK(pk.slot == 4 && pk.how == SlotChoice::SameSave);
        // two copies of the same age: the lower slot goes first
        copy(11, "2026-11-01 10:00", "Bob", 4);
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 9 && pk.how == SlotChoice::ReplacedOldestCopy);
        copy(11, "2026-10-30 10:00", "Bob", 4);
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 11 && pk.how == SlotChoice::ReplacedOldestCopy && pk.replaced_when == "2026-10-30 10:00");
        copy(11, "2026-11-03 10:00", "Bob", 4);
        // a save of your own that was sent (role "sent") is never replaced, however old
        CoopEntry mine;
        mine.slot = 2;
        mine.when = "2026-01-01 00:00";
        mine.role = "sent";
        mine.partner = "Bob";
        mine.crc = 5;
        mm.upsert(mine);
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 9);
        // an entry whose file is gone is not a copy to replace: its slot is simply free
        fs::remove(d15 / slot_filename(9));
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 9 && pk.how == SlotChoice::LowestFree);
        write_text(d15 / slot_filename(9), "x");
        // free slots are used before any copy is replaced (before 9.32 the lowest copy was replaced even then)
        fs::remove(d15 / slot_filename(13));
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 13 && pk.how == SlotChoice::LowestFree);
        write_text(d15 / slot_filename(13), "x");
        // an entry past slot 15 (an older build) is not a candidate, however old
        CoopEntry past15;
        past15.slot = 40;
        past15.when = "2020-01-01 00:00";
        past15.role = "received";
        past15.from_slot = 7;  // (the sender's slot 7 as well: without the range check it would be taken as "the same save again")
        past15.crc = 9;
        mm.upsert(past15);
        write_text(d15 / slot_filename(40), "x");
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 9 && pk.how == SlotChoice::ReplacedOldestCopy);
        // an old manifest that has no date: its copy counts as the oldest
        copy(11, "", "Bob", 4);
        pk = pick_slot_ex(d15, 7, mm);
        CHECK(pk.slot == 11 && pk.how == SlotChoice::ReplacedOldestCopy && pk.replaced_when.empty());
        // a sender slot of 0 (an old exe sending its autosave) never matches a copy whose origin is not known (from_slot 0 in an old manifest)
        copy(6, "2026-11-09 10:00", "Bob", 0);
        pk = pick_slot_ex(d15, 0, mm);
        CHECK(pk.slot == 11 && pk.how == SlotChoice::ReplacedOldestCopy);
        // slot 15 can be the free one: 1..14 hold saves of your own and an older build left a file past 15, so "one past the highest" is out
        const fs::path d15b = tmp / "slots15b";
        fs::create_directories(d15b);
        CoopManifest m15b(tmp / "slots15b_manifest.json");
        for (int i = 1; i <= 14; ++i) write_text(d15b / slot_filename(i), "mine");
        write_text(d15b / "data016Slot.bin", "a file past 15 that an older build made");
        pk = pick_slot_ex(d15b, 3, m15b);
        CHECK(pk.slot == 15 && pk.how == SlotChoice::LowestFree);
    }

    // A manifest from an older version (no partner, no role) still loads: it is a received copy, from the sender.
    write_text(tmp / "old_manifest.json",
               "{\"enabled\":true,\"last\":\"\",\"entries\":[{\"slot\":4,\"label\":\"CO-OP Zed 2026-11-01 10:00\",\"from\":\"Zed\","
               "\"when\":\"x\",\"crc\":5,\"size\":9}]}");
    CoopManifest mo(tmp / "old_manifest.json");
    mo.load();
    CHECK(mo.entries().size() == 1 && mo.entries()[0].role == "received" && mo.entries()[0].partner == "Zed");

    // Pruning: a deleted save stops being co-op; a slot reused while we were away (other size or checksum) too.
    const fs::path pd = tmp / "prune";
    fs::create_directories(pd);
    write_text(pd / "data001Slot.bin", "aaaa");
    write_text(pd / "data002Slot.bin", "bbbbbb");
    write_text(pd / "data003Slot.bin", "cc");
    CoopManifest mp(tmp / "prune_manifest.json");
    auto entry_for = [](int slot, const std::string& body) {
        CoopEntry x;
        x.slot = slot;
        x.crc = crc32(body.data(), body.size());
        x.size = body.size();
        x.partner = "Bob";
        return x;
    };
    mp.upsert(entry_for(1, "aaaa"));
    mp.upsert(entry_for(2, "bbbbbb"));
    mp.upsert(entry_for(3, "cc"));
    CHECK(mp.prune(pd, true) == 0);                        // all three are as we left them
    fs::remove(pd / "data001Slot.bin");
    CHECK(mp.prune(pd, false) == 1 && !mp.is_coop_slot(1)); // deleted in the game's menu
    write_text(pd / "data002Slot.bin", "zzzzzz");              // same size, other content: only a content check sees it
    CHECK(mp.prune(pd, false) == 0 && mp.is_coop_slot(2));
    CHECK(mp.prune(pd, true) == 1 && !mp.is_coop_slot(2) && mp.is_coop_slot(3));
    CHECK(mp.remove_slot(3) && !mp.remove_slot(3));

    // Verifying received copies: a copy somebody wrote over (the game, Steam Cloud ...) stops being listed as CO-OP;
    // one that is unchanged, and the player's own sent saves, are left alone.
    {
        const fs::path vd = tmp / "verify";
        fs::create_directories(vd);
        write_text(vd / "data001Slot.bin", "from-bob-1");
        write_text(vd / "data002Slot.bin", "from-bob-2");
        write_text(vd / "data003Slot.bin", "mine-sent");
        CoopManifest mv(tmp / "verify_manifest.json");
        mv.upsert(entry_for(1, "from-bob-1"));
        mv.upsert(entry_for(2, "from-bob-2"));
        auto sent = entry_for(3, "mine-sent");
        sent.role = "sent";
        mv.upsert(sent);
        std::map<int, fs::file_time_type> seen;
        std::vector<int> dropped;
        CHECK(mv.verify_received(vd, seen, dropped) == 0 && dropped.empty() && seen.size() == 2);  // nothing changed (the sent save is not looked at)
        write_text(vd / "data002Slot.bin", "SOMETHING-ELSE");
        fs::last_write_time(vd / "data002Slot.bin", fs::file_time_type::clock::now() + std::chrono::seconds(5));
        write_text(vd / "data003Slot.bin", "i saved again");
        CHECK(mv.verify_received(vd, seen, dropped) == 1 && dropped == std::vector<int>{2} && !mv.is_coop_slot(2));
        CHECK(mv.is_received_slot(1) && mv.is_coop_slot(3));
        dropped.clear();
        CHECK(mv.verify_received(vd, seen, dropped) == 0);  // and it is not reported twice
    }

    // The watcher reports a save once it has been left alone, and only once.
    const fs::path w = tmp / "watched";
    write_text(w / "data001Slot.bin", "existing");
    SaveWatcher sw(w, 200);
    sw.baseline();
    auto t0 = SaveWatcher::Clock::now();
    CHECK(sw.poll(t0).empty());                            // baseline files are not reported
    write_text(w / "data002Slot.bin", "new");
    CHECK(sw.poll(t0 + milliseconds(10)).empty());         // just appeared
    CHECK(sw.poll(t0 + milliseconds(100)).empty());        // still settling
    auto ready = sw.poll(t0 + milliseconds(400));
    CHECK(ready.size() == 1 && ready[0].filename() == "data002Slot.bin");
    CHECK(sw.poll(t0 + milliseconds(900)).empty());        // reported once
    write_text(w / "data002Slot.bin", "rewritten, longer");
    CHECK(sw.poll(t0 + milliseconds(1000)).empty());       // changed again: wait
    CHECK(sw.poll(t0 + milliseconds(1300)).size() == 1);
    write_text(w / "data003Slot.bin", "ours");
    sw.ignore_current(w / "data003Slot.bin");
    CHECK(sw.poll(t0 + milliseconds(2000)).empty());       // files we wrote ourselves are ignored
    write_text(w / "data000.bin", "autosave written at a checkpoint");
    write_text(w / "data00-1.bin", "settings");
    CHECK(sw.poll(t0 + milliseconds(3000)).empty() && sw.poll(t0 + milliseconds(4000)).empty());  // the Autosave and system files are never shared
}

static std::string slurp_log(Engine& e, std::vector<std::string>& keep) {
    for (auto& l : e.drain_log()) keep.push_back(l);
    std::string all;
    for (auto& l : keep) all += l + "\n";
    return all;
}

// (12.156) the copy of the save folder: the saves are only read, an unchanged folder is not copied twice, only old copies of ours are removed
static void test_save_backup(const fs::path& tmp) {
    const fs::path sd = tmp / "bk_saves", root = tmp / "bk_root";
    CHECK(!backup_save_folder(sd, root, "2026-12-17 10-00-00", 2).ok);  // no folder
    write_text(sd / "data000.bin", "auto");
    write_text(sd / "data001Slot.bin", "one");
    auto a = backup_save_folder(sd, root, "2026-12-17 10-00-00", 2);
    CHECK(a.ok && a.made && a.files == 2 && fs::exists(a.dir / "data000.bin") && fs::exists(a.dir / "data001Slot.bin"));
    auto b = backup_save_folder(sd, root, "2026-12-17 11-00-00", 2);
    CHECK(b.ok && !b.made && b.dir == a.dir);
    CHECK(!backup_save_folder(sd, root, "../x", 2).ok);
    write_text(root / "my own folder" / "keep.txt", "mine");
    write_text(sd / "data001Slot.bin", "two");
    CHECK(backup_save_folder(sd, root, "2026-12-17 12-00-00", 2).made);
    write_text(sd / "data001Slot.bin", "three");
    CHECK(backup_save_folder(sd, root, "2026-12-17 13-00-00", 2).made);
    CHECK(!fs::exists(a.dir) && fs::exists(root / "2026-12-17 12-00-00") && fs::exists(root / "my own folder" / "keep.txt"));
    CHECK(fs::file_size(sd / "data000.bin") == 4 && fs::file_size(sd / "data001Slot.bin") == 5);
}

// (12.158) the co-op save folder: copies only, nothing of the single-player folder changes, nothing that is already there is replaced
static std::map<std::string, std::string> folder_now(const fs::path& d) {
    std::map<std::string, std::string> m;
    std::error_code ec;
    for (const auto& f : fs::directory_iterator(d, ec)) m[f.path().filename().string()] = read_text(f.path());
    return m;
}
static void test_local_pads() {  // (13.92) real controllers by name, and which of RE7's devices each one is
    std::vector<PadSeen> v(4);
    v[0].vid = 0x045E; v[0].pid = 0x0B12; v[0].path = "c";
    v[1].vid = 0x054C; v[1].pid = 0x09CC; v[1].path = "b";
    v[2].vid = 0x045E; v[2].pid = 0x0B12; v[2].path = "a";
    v[3].vid = 0x1234; v[3].pid = 1; v[3].path = "d"; v[3].product = "Some \"Pad\" ";
    name_pads(v);
    CHECK(v[0].name == "Xbox Series X|S controller 1" && v[0].id == "045E:0B12#1" && v[2].name == "Xbox Series X|S controller 2" && v[2].id == "045E:0B12#2");
    CHECK(v[1].name == "PS4 controller" && v[3].name == "Some Pad" && pad_name_of_id("054C:0CE6#1") == "PS5 controller");
    CHECK(local_pads_problem({kKeyboardId, "054C:09CC#1"}).empty() && !local_pads_problem({"045E:028E#1", "045E:028E#1"}).empty() && !local_pads_problem({kKeyboardId, ""}).empty());
    // (13.120) the keyboard may be shared, a controller not; who goes in front
    const std::string K = kKeyboardId, P = "054C:09CC#1", X = "045E:028E#1";
    CHECK(local_pads_problem({K, K}).empty() && local_pads_problem({K, P, K, K}).empty() && !local_pads_problem({K, P, P}).empty());
    CHECK(keyboard_shared({K, K}) && keyboard_shared({K, P, K}) && !keyboard_shared({K, P}) && !keyboard_shared({P, X}));
    CHECK(keyboard_game_to_front({K, K}, 1, 1) == 0 && keyboard_game_to_front({K, K}, 2, 1) == 0);  // Alt+Tab is left alone
    CHECK(keyboard_game_to_front({K, P}, 2, 0) == 1 && keyboard_game_to_front({P, K}, 1, 0) == 2 && keyboard_game_to_front({K, P}, 1, 0) == 0);
    CHECK(keyboard_game_to_front({K, P, K}, 2, 3) == 3 && keyboard_game_to_front({K, P, K}, 2, 0) == 1 && keyboard_game_to_front({K, P, K}, 2, 2) == 1);
    CHECK(keyboard_game_to_front({P, X}, 2, 1) == 0 && keyboard_game_to_front({K, K}, 0, 1) == 0 && keyboard_game_to_front({P, K}, -1, 0) == 2);
    uint8_t r[78] = {0x11};
    r[7] = 0x08;  // the cross at rest
    CHECK(sony_long_report_pressed(0x054C, r, sizeof r) == false && !sony_long_report_pressed(0x045E, r, sizeof r));
    r[7] = 0x28;
    CHECK(sony_long_report_pressed(0x054C, r, sizeof r) == true);
    using R = std::map<std::string, uint32_t>;
    using G = std::map<int, uint32_t>;
    PadMatcher one;  // one controller: known at once
    one.tick(0, R{{"a", 0}}, G{{16, 0}});
    CHECK(one.device("a") == 16);
    PadMatcher m;  // two, and Steam has turned them round
    m.tick(0, R{{"a", 5}, {"b", 0}}, G{{16, 0}, {17, 0}});
    m.tick(1000, R{{"a", 5}, {"b", 0}}, G{{16, 0}, {17, 0}});
    CHECK(m.device("a") == -1 && m.device("b") == -1);
    m.tick(1200, R{{"a", 6}, {"b", 0}}, G{{16, 0}, {17, 0}});
    m.tick(1400, R{{"a", 6}, {"b", 0}}, G{{16, 0}, {17, 1}});
    CHECK(m.device("a") == -1);
    m.tick(1900, R{{"a", 6}, {"b", 0}}, G{{16, 0}, {17, 1}});
    CHECK(m.device("a") == 17 && m.device("b") == 16);  // the other one is what is left
    m.tick(3000, R{{"a", 6}}, G{{17, 1}});               // b is unplugged
    CHECK(m.device("a") == 17 && m.device("b") == -1);
    m.tick(4000, R{{"a", 6}, {"b", 0}}, G{{16, 0}, {17, 1}});
    CHECK(m.device("b") == 16);
    m.tick(5000, R{{"a", 7}, {"b", 0}}, G{{16, 1}, {17, 1}});  // they changed places meanwhile
    m.tick(5500, R{{"a", 7}, {"b", 0}}, G{{16, 1}, {17, 1}});
    CHECK(m.device("a") == 16 && m.device("b") == 17);
    PadMatcher both;  // both at the same time: once is not enough, 2 and 3 times is
    both.tick(0, R{{"a", 0}, {"b", 0}}, G{{16, 0}, {17, 0}});
    both.tick(500, R{{"a", 1}, {"b", 1}}, G{{16, 1}, {17, 1}});
    both.tick(1000, R{{"a", 1}, {"b", 1}}, G{{16, 1}, {17, 1}});
    CHECK(both.device("a") == -1);
    both.tick(1500, R{{"a", 3}, {"b", 4}}, G{{16, 4}, {17, 3}});
    both.tick(2000, R{{"a", 3}, {"b", 4}}, G{{16, 4}, {17, 3}});
    CHECK(both.device("a") == 17 && both.device("b") == 16);
    PadMatcher blind;  // the launcher cannot read them: by the order, after three presses
    for (uint32_t i = 0; i <= 3; ++i) for (int k = 0; k < 2; ++k) blind.tick(i * 1000 + k * 500, R{{"a", 0}, {"b", 0}}, G{{16, i}, {17, 0}});
    CHECK(blind.device("a") == 16 && blind.device("b") == 17);
}
static void test_local_coop(const fs::path& tmp) {  // (13.91)
    const fs::path lib = tmp / "lc" / "common", game = lib / "RE7", two = local_copy_dir(game, 2);
    CHECK(two.parent_path() == lib && two != local_copy_dir(game, 1) && local_copy_dir(fs::path(game.string() + "/"), 2) == two);
    CHECK(!prepare_local_copy(game, 2).ok && !fs::exists(two));
    write_text(game / "re7.exe", "exe");
    write_text(game / "re_chunk_000.pak", "big");
    write_text(game / "re_chunk_000.pak.patch_009.pak", "seed");
    write_text(game / "dinput8.dll", "refw");
    write_text(game / "openvr_api.dll", "vr");
    write_text(game / "re7_config.ini", "[RenderConfig]\r\nWindowMode=Borderless\r\nTextureQuality=HIGHEST\r\nVSync=true\r\n");
    write_text(game / "natives" / "stm" / "a.tex", "tex");
    write_text(game / "reframework" / "autorun" / "re7mp.lua", "one");
    write_text(game / "reframework" / "autorun" / "other.lua", "x");
    write_text(game / "reframework" / "data" / "re7mp_death.json", "1");
    write_text(game / "reframework" / "data" / "re7mp_out.json", "live");
    write_text(game / "reframework" / "data" / "re7mp" / "settings.json", "mine");
    fs::create_directories(two);
    write_text(two / "holiday.txt", "somebody's");
    auto r = prepare_local_copy(game, 2);  // a folder of that name that is not ours is never touched
    CHECK(!r.ok && !fs::exists(two / "re7.exe") && fs::exists(two / "holiday.txt") && !is_local_copy(two));
    fs::remove_all(two);
    r = prepare_local_copy(game, 2);
    CHECK(r.ok && r.made && is_local_copy(two) && !is_local_copy(game));
    CHECK(fs::equivalent(two / "re7.exe", game / "re7.exe") && fs::equivalent(two / "re_chunk_000.pak", game / "re_chunk_000.pak") && fs::equivalent(two / "natives" / "stm" / "a.tex", game / "natives" / "stm" / "a.tex"));
    CHECK(!fs::equivalent(two / "dinput8.dll", game / "dinput8.dll") && !fs::exists(two / "openvr_api.dll") && read_text(two / "steam_appid.txt") == "418370");
    CHECK(!fs::exists(two / "reframework" / "data" / "re7mp_out.json") && read_text(two / "reframework" / "data" / "re7mp" / "settings.json") == "mine");
    std::string ini = read_text(two / "re7_config.ini");
    CHECK(ini.find("WindowMode=Normal\r\n") != std::string::npos && ini.find("TextureQuality=LOW") != std::string::npos && ini.find("VSync=false") != std::string::npos);
    CHECK(read_text(game / "re7_config.ini").find("WindowMode=Borderless") != std::string::npos);
    CHECK(read_text(two / "re2_fw_config.txt") == "REFrameworkConfig_MenuOpen=false\nREFrameworkConfig_RememberMenuState=true\n" && !fs::exists(game / "re2_fw_config.txt"));
    r = prepare_local_copy(game, 2);
    CHECK(r.ok && !r.made && r.linked == 0 && r.copied == 0 && r.removed == 0);  // nothing changed: nothing is done
    // a mod update, a seed that was taken out, an addon that is gone; the copy's own settings stay
    write_text(game / "reframework" / "autorun" / "re7mp.lua", "two!");
    fs::remove(game / "re_chunk_000.pak.patch_009.pak");
    fs::remove(game / "reframework" / "autorun" / "other.lua");
    write_text(two / "re7_config.ini", "WindowMode=Borderless\nTextureQuality=HIGH\n");
    write_text(two / "reframework" / "data" / "re7mp" / "settings.json", "theirs");
    r = prepare_local_copy(game, 2);
    CHECK(r.ok && read_text(two / "reframework" / "autorun" / "re7mp.lua") == "two!" && !fs::exists(two / "re_chunk_000.pak.patch_009.pak") && !fs::exists(two / "reframework" / "autorun" / "other.lua"));
    CHECK(read_text(two / "re7_config.ini") == "WindowMode=Normal\nTextureQuality=HIGH\n" && read_text(two / "reframework" / "data" / "re7mp" / "settings.json") == "theirs");
    // a new re7.exe in the real folder (a game update writes a new file): linked again, the old one is not written through
    fs::remove(game / "re7.exe");
    write_text(game / "re7.exe", "exe two");
    r = prepare_local_copy(game, 2);
    CHECK(r.ok && r.linked == 1 && fs::equivalent(two / "re7.exe", game / "re7.exe"));
    write_text(game / "reframework" / "data" / "re7mp_death.json", "22");
    refresh_local_options(game, 2);
    CHECK(read_text(two / "reframework" / "data" / "re7mp_death.json") == "22");
    {   // (13.200) one picture for a scene everybody is in
        using S = LocalScene;
        CHECK(local_scene_to_show({S{"c03e00_00", 1000}, S{"c03e00_00", 1900}}, 0) == 1 && local_scene_to_show({S{"c03e00_00", 1900}, S{"c03e00_00", 1000}}, 0) == 2);  // whoever began it
        CHECK(local_scene_to_show({S{"film", 1100}, S{"film", 1000}}, 0) == 1);  // at the same time: player 1
        CHECK(local_scene_to_show({S{"c03e00_00", 1}, S{"", 0}}, 1) == 0 && local_scene_to_show({S{"", 0}, S{"", 0}}, 0) == 0 && local_scene_to_show({S{"c03e00_00", 1}, S{"c03e01_00", 1}}, 1) == 0);
        CHECK(local_scene_to_show({S{"film", 1000}, S{"film", 9000}}, 2) == 2);  // stays with the one who is shown
        CHECK(local_scene_to_show({S{"film", 9}, S{"film", 9}, S{"", 9}}, 0) == 0 && local_scene_to_show({S{"film", 2000}, S{"film", 2000}, S{"film", 9}}, 0) == 3 && local_scene_to_show({S{"film", 1}}, 0) == 0);
        const fs::path dd = two / "reframework" / "data";
        int64_t ms = 0;
        write_text(dd / "re7mp_local_scene.json", "{\n    \"for_s\": 1.5,\n    \"player\": 2,\n    \"scene\": \"c03e00_00\",\n    \"time\": 5000\n}");
        CHECK(read_local_scene(dd, 2, 5001, ms) == "c03e00_00" && ms == 1500 && read_local_scene(dd, 1, 5001, ms).empty() && read_local_scene(dd, 2, 5009, ms).empty());
        write_text(dd / "re7mp_local_scene.json", "{\"for_s\":0,\"player\":2,\"scene\":\"none\",\"time\":5000}");
        CHECK(read_local_scene(dd, 2, 5000, ms).empty());
        CHECK(write_local_show(dd, 2, 5000) && read_text(dd / "re7mp_local_show.json") == "{\"show\":2,\"time\":5000}\n");
        CHECK(shared_picture({0, 0, 1920, 1080}) == (LocalRect{0, 0, 1920, 1080}) && shared_picture({0, 0, 3440, 1440}) == (LocalRect{440, 0, 2560, 1440}) && shared_picture({100, 0, 1920, 1200}) == (LocalRect{100, 60, 1920, 1080}));
        for (const LocalLayout l : {LocalLayout::SideBySide, LocalLayout::TopBottom}) for (int n = 2; n <= 4; ++n) CHECK(around(local_rects(l, {{0, 0, 2560, 1440}}, n)) == (LocalRect{0, 0, 2560, 1440}));
    }
    {   // (13.199) each local player's own character
        const fs::path theirs = two / "reframework" / "data" / "re7mp_char.json", normal = game / "reframework" / "data" / "re7mp_char.json";
        bool wrote = false;
        CHECK(write_character_choice(game / "reframework" / "data", "mia", 7) && sync_local_character(game, 2, "clancy", false, "", &wrote) && wrote);
        refresh_local_options(game, 2);
        CHECK(read_text(theirs).find("\"clancy\"") != std::string::npos && read_text(normal).find("\"mia\"") != std::string::npos);
        CHECK(sync_local_character(game, 2, "clancy", false, "", &wrote) && !wrote);  // not told again for nothing
        CHECK(prepare_local_copy(game, 2).ok && read_text(theirs).find("\"clancy\"") != std::string::npos);
        CHECK(!sync_local_character(game, 4, "clancy") && !sync_local_character(game, 2, "batman"));  // no copy of ours, nobody we know
    }
    fs::remove_all(two);
    CHECK(read_text(game / "re_chunk_000.pak") == "big" && read_text(game / "re7.exe") == "exe two");  // the copy can be thrown away
    fs::create_directories(game / "dlc");  // (13.95) the DLC comes along, as links
    { std::ofstream(game / "dlc" / "re_dlc_stm_1.pak") << "tape"; }
    CHECK(prepare_local_copy(game, 2).ok && fs::equivalent(game / "dlc" / "re_dlc_stm_1.pak", local_copy_dir(game, 2) / "dlc" / "re_dlc_stm_1.pak"));
    fs::remove_all(game / "dlc");
    CHECK(prepare_local_copy(game, 2).ok && !fs::exists(local_copy_dir(game, 2) / "dlc"));
    // (13.95) the owner's PC: 31.9 GB, a page file of 13.6, a 238 GB drive: it grows to 29.8. A nearly full drive, and one that is as large as it gets
    CHECK(std::abs(page_file_growth_gb(31.9, 13.6, 238.0, 42.0) - 16.15) < 0.01 && page_file_growth_gb(31.9, 13.6, 238.0, 6.0) == 2.0 && page_file_growth_gb(8.0, 24.0, 900.0, 300.0) == 0.0);
    // the windows
    const LocalRect hd{0, 0, 1920, 1080}, right{1920, 0, 2560, 1440};
    auto v = local_rects(LocalLayout::SideBySide, {hd}, 2);
    CHECK(v.size() == 2 && v[0] == (LocalRect{0, 0, 960, 1080}) && v[1] == (LocalRect{960, 0, 960, 1080}));
    v = local_rects(LocalLayout::TopBottom, {hd}, 2);
    CHECK(v[0] == (LocalRect{0, 0, 1920, 540}) && v[1] == (LocalRect{0, 540, 1920, 540}));
    v = local_rects(LocalLayout::Screens, {hd, right}, 2);
    CHECK(v[0] == hd && v[1] == right);
    CHECK(local_rects(LocalLayout::Screens, {hd}, 2)[1] == (LocalRect{960, 0, 960, 1080}));  // one screen only
    v = local_rects(LocalLayout::SideBySide, {hd}, 3);  // (13.95) player 1 has the bigger window
    CHECK(v.size() == 3 && v[0] == (LocalRect{0, 0, 960, 1080}) && v[1] == (LocalRect{960, 0, 960, 540}) && v[2] == (LocalRect{960, 540, 960, 540}));
    v = local_rects(LocalLayout::TopBottom, {hd}, 3);
    CHECK(v[0] == (LocalRect{0, 0, 1920, 540}) && v[1] == (LocalRect{0, 540, 960, 540}) && v[2] == (LocalRect{960, 540, 960, 540}));
    for (const auto lay : {LocalLayout::SideBySide, LocalLayout::TopBottom, LocalLayout::Screens})  // (13.995) four: a quarter each
        CHECK(local_rects(lay, {hd}, 4) == (std::vector<LocalRect>{{0, 0, 960, 540}, {960, 0, 960, 540}, {0, 540, 960, 540}, {960, 540, 960, 540}}));
    for (const auto lay : {LocalLayout::SideBySide, LocalLayout::TopBottom})  // nothing of the screen is wasted, also on an odd one
        for (int n = 1; n <= kLocalMax; ++n) {
            long long area = 0;
            for (const auto& r : local_rects(lay, {{0, 0, 2563, 1441}}, n)) area += static_cast<long long>(r.w) * r.h;
            CHECK(area == 2563LL * 1441);
        }
    v = local_rects(LocalLayout::Screens, {hd, right}, 3);  // player 1 alone, 2 and 3 share the other screen
    CHECK(v.size() == 3 && v[0] == hd && v[1] == (LocalRect{1920, 0, 1280, 1440}) && v[2] == (LocalRect{3200, 0, 1280, 1440}));
    v = local_rects(LocalLayout::Screens, {hd, right, {4480, 0, 1000, 1000}}, 4);
    CHECK(v.size() == 4 && v[1].x == 1920 && v[2] == (LocalRect{4480, 0, 1000, 1000}) && v[3].x == 3200);
    test_local_pads();
    // the two files between the launcher and the script
    const fs::path d = tmp / "lc" / "data";
    CHECK(write_local_flag(d, 2, 2, false, 17, "PS4 controller", 1000) && read_text(d / "re7mp_local.json") == "{\"player\":2,\"players\":2,\"keyboard\":false,\"pad\":17,\"pad_name\":\"PS4 controller\",\"save\":\"win64_save_local2\",\"time\":1000}\n");
    CHECK(write_local_flag(d, 1, 2, true, -1, "", 1000, 30, true) && read_text(d / "re7mp_local.json") == "{\"player\":1,\"players\":2,\"keyboard\":true,\"pad\":-1,\"pad_name\":\"\",\"save\":\"win64_save_local1\",\"fps\":30,\"light\":true,\"time\":1000}\n");  // (13.994)
    CHECK(local_ready(d, 2, 0).empty());
    write_text(d / "re7mp_local_ready.json", "{\n    \"build\": \"13.91\",\n    \"player\": 2,\n    \"save\": \"ok\",\n    \"time\": 1005\n}");
    CHECK(local_ready(d, 2, 1000) == "ok" && local_ready(d, 2, 1006).empty() && local_ready(d, 1, 1000).empty());
    CHECK(!local_game_pads(d, 2, 0));
    write_text(d / "re7mp_local_pads.json", "{\n    \"pads\": \"16:3;17:0\",\n    \"player\": 2,\n    \"time\": 1005\n}");
    CHECK(local_game_pads(d, 2, 1000) == (std::map<int, uint32_t>{{16, 3}, {17, 0}}) && !local_game_pads(d, 2, 1006));
}
static void test_local_report(const fs::path& tmp) {  // (13.120) a splitscreen report is about the copies, not about the normal game
    const fs::path game = tmp / "RepGame";
    const auto played = [](const fs::path& dir, int minutes_ago) {
        const fs::path f = dir / "reframework" / "data" / "re7mp" / "debug.json";
        fs::create_directories(f.parent_path());
        std::ofstream(f) << "{}";
        fs::last_write_time(f, fs::file_time_type::clock::now() - std::chrono::minutes(minutes_ago));
    };
    using V = std::vector<int>;
    fs::create_directories(game);
    std::ofstream(game / "re7.exe") << "x";
    played(game, 60);
    CHECK(local_report_copies(game, 0, false).empty() && local_report_copies(game, 2, false) == V({1, 2}));
    played(local_copy_dir(game, 1), 5);
    CHECK(local_report_copies(game, 0, false).empty());  // a folder that is not ours does not count
    for (int p = 1; p <= 3; ++p) { const auto r = prepare_local_copy(game, p); if (p > 1) CHECK(r.ok); }
    fs::remove_all(local_copy_dir(game, 1));
    CHECK(prepare_local_copy(game, 1).ok);
    CHECK(local_report_copies(game, 0, false).empty());  // made, never played
    played(local_copy_dir(game, 1), 5);
    played(local_copy_dir(game, 2), 6);
    played(local_copy_dir(game, 3), 300);  // an older evening with three
    CHECK(local_report_copies(game, 0, false) == V({1, 2}));
    CHECK(local_report_copies(game, 0, true).empty() && local_report_copies(game, 4, false) == V({1, 2, 3, 4}));
    played(game, 1);  // the normal game was played after it
    CHECK(local_report_copies(game, 0, false).empty());
    for (int p = 1; p <= 3; ++p) fs::remove_all(local_copy_dir(game, p));
}
static void test_local_saves(const fs::path& tmp) {  // (13.91) both local players begin with copies of the ticked saves
    const fs::path remote = tmp / "ls" / "userdata" / "111" / "418370" / "remote", co = remote / "win64_save_coop", one = remote / local_save_name(1);
    write_text(co / "data000.bin", "auto");
    write_text(co / "data00-1.bin", "options");
    write_text(co / "data003Slot.bin", "three");
    write_text(co / "data004Slot.bin", "four");
    write_text(one / "data00-1.bin", "theirs");
    CHECK(!coop_dir_ready(one) && prepare_saves_dir(co, one, {"data003Slot.bin"}).ok && coop_dir_ready(one));
    CHECK(read_text(one / "data003Slot.bin") == "three" && !fs::exists(one / "data004Slot.bin") && !fs::exists(one / "data000.bin") && read_text(one / "data00-1.bin") == "theirs");
    CHECK(saves_steam_misses(one).size() == 2 && read_text(co / "data003Slot.bin") == "three" && !fs::exists(remote / "win64_save_local2"));
}
static void test_delete_save(const fs::path& tmp) {  // (13.182) a co-op save is copied away before it is deleted; never one of the single-player folder
    const fs::path remote = tmp / "ds" / "remote", sp = remote / "win64_save", co = remote / "win64_save_coop", into = tmp / "ds" / "deleted" / "1";
    write_text(sp / slot_filename(3), "single"), write_text(co / slot_filename(3), "coop"), write_text(co / "data000.bin", "auto");
    std::string why;
    CHECK(keep_before_delete(sp, 3, into, why).empty() && !why.empty() && !fs::exists(into));
    CHECK(keep_before_delete(co, 5, into, why).empty() && !fs::exists(into));
    const fs::path kept = keep_before_delete(co, 3, into, why);
    CHECK(kept == into / slot_filename(3) && read_text(kept) == "coop" && read_text(co / slot_filename(3)) == "coop");
    CHECK(keep_before_delete(co, 3, into, why).empty() && read_text(kept) == "coop");  // never over an older copy
    CHECK(read_text(keep_before_delete(co, 0, into, why)) == "auto" && read_text(sp / slot_filename(3)) == "single");
    // (13.182) the cards for the title screen
    ShownCard c;
    c.have = true, c.rank = 2, c.worn = {"fin"}, c.tape.body = 0x010203;
    const std::string list = title_cards_list({"An\"na (you)\tHost\t3 h", "Bo\tJoined"}, {c, ShownCard{}});
    CHECK(list.find("{\"name\":\"An\\\"na\",\"host\":true,\"rank\":\"Survivor, Out of the house\",\"body\":66051,") != std::string::npos && list.find("{\"name\":\"Bo\",\"host\":false,\"rank\":\"\"") != std::string::npos);
    CHECK(write_title_cards(tmp / "ds" / "cards.json", list, 7) && write_title_cards(tmp / "ds" / "cards.json", list, 8) && read_text(tmp / "ds" / "cards.json") == "{\"time\":8,\"cards\":" + list + "}\n");
}
static void test_coop_limit(const fs::path& tmp) {  // (13.181) at most 15 saves in the co-op folder, the autosave on top
    const fs::path remote = tmp / "cl" / "userdata" / "444" / "418370" / "remote", sp = remote / "win64_save", co = remote / "win64_save_coop";
    std::vector<std::string> all;
    for (int i = 1; i <= 18; ++i) write_text(sp / slot_filename(i), "sp" + std::to_string(i)), all.push_back(slot_filename(i));
    write_text(sp / "data000.bin", "auto");
    write_text(sp / "data00-1.bin", "options");
    const auto before = folder_now(sp);
    auto with_auto = all;
    with_auto.push_back("data000.bin");
    CHECK(kMaxSlot == 15 && manual_saves(sp) == 18 && room_for_saves(sp) == 0 && room_for_saves(co) == 15 && saves_past_limit(sp).size() == 3);
    // all 18 at once: refused, and nothing at all is copied
    auto r = prepare_coop_dir(sp, with_auto);
    CHECK(!r.ok && r.why.find("tick 3 fewer") != std::string::npos && save_rows(co).empty() && !coop_dir_ready(co) && !fs::exists(co / "data00-1.bin"));
    // 15 and the autosave: fine; what is numbered above 15 gets a free number, so RE7 shows it
    std::vector<std::string> some(all.begin() + 3, all.end());  // 4 to 18
    some.push_back("data000.bin");
    r = prepare_coop_dir(sp, some);
    CHECK(r.ok && manual_saves(co) == 15 && room_for_saves(co) == 0 && saves_past_limit(co).empty() && read_text(co / "data000.bin") == "auto");
    CHECK(read_text(co / slot_filename(4)) == "sp4" && read_text(co / slot_filename(1)) == "sp16" && read_text(co / slot_filename(3)) == "sp18");
    // full: one more is refused, nothing is replaced
    const auto full = folder_now(co);
    auto o = copy_to_coop(sp, 2);
    CHECK(!o.ok && o.placed == -1 && o.why.find("15") != std::string::npos && folder_now(co) == full);
    // one deleted: room for one, then full again
    fs::remove(co / slot_filename(9));
    CHECK(room_for_saves(co) == 1 && copy_to_coop(sp, 2).placed == 9 && room_for_saves(co) == 0);
    // put in by hand under a high number: it counts, it is named, it is not handed to Steam, it is not touched
    fs::remove(co / slot_filename(5));
    write_text(co / slot_filename(16), "by hand");
    CHECK(manual_saves(co) == 15 && room_for_saves(co) == 0 && !copy_to_coop(sp, 3).ok && !fs::exists(co / slot_filename(5)));
    CHECK(saves_past_limit(co) == std::vector<std::string>{slot_filename(16)} && read_text(co / slot_filename(16)) == "by hand");
    const auto miss = saves_steam_misses(co);
    CHECK(std::find(miss.begin(), miss.end(), slot_filename(16)) == miss.end() && std::find(miss.begin(), miss.end(), slot_filename(4)) != miss.end());
    // a folder that has some already: only what still fits
    const fs::path one = remote / "win64_save_local1";
    for (int i = 1; i <= 13; ++i) write_text(one / slot_filename(i), "mine");
    CHECK(!prepare_saves_dir(sp, one, {slot_filename(14), slot_filename(15), slot_filename(16)}).ok && manual_saves(one) == 13);
    CHECK(prepare_saves_dir(sp, one, {slot_filename(1), slot_filename(14), slot_filename(16)}).ok && manual_saves(one) == 15 && read_text(one / slot_filename(1)) == "mine" && read_text(one / slot_filename(15)) == "sp16");
    CHECK(folder_now(sp) == before);  // the single-player saves are as they were
}
static void test_coop_folder(const fs::path& tmp) {
    // (13.119) the script's answer about the save folder: a late switch is "not decided yet", not a failure
    CHECK(save_folder_answer("{\n    \"coop\": true,\n    \"time\": 5\n}") == 1);
    CHECK(save_folder_answer("{\"coop\":false,\"time\":5}") == 0);
    CHECK(save_folder_answer("{\"coop\":false,\"time\":5,\"waiting\":true}") == -1);
    CHECK(save_folder_answer("") == -1 && save_folder_answer("{\"coop\":fal") == -1);
    const fs::path remote = tmp / "cf" / "userdata" / "111" / "418370" / "remote", sp = remote / "win64_save";
    CHECK(coop_dir_for(sp) == remote / "win64_save_coop" && coop_dir_for(tmp / "x").empty() && coop_dir_for("").empty());
    CHECK(coop_dir_for(tmp / "cf" / "userdata" / "222" / "418370" / "remote" / "win64_save") != coop_dir_for(sp));
    write_text(sp / "data000.bin", "auto");
    write_text(sp / "data00-1.bin", "options");
    write_text(sp / "data00-82.bin", "dlc");
    write_text(sp / "data001Slot.bin", "one");
    write_text(sp / "data002Slot.bin", "two");
    write_text(sp / "data016Slot.bin", "sixteen");
    write_text(sp / "notes.txt", "mine");
    const auto before = folder_now(sp);
    const fs::path co = coop_dir_for(sp);
    const auto rows = save_rows(sp);
    CHECK(rows.size() == 4 && rows[0].slot == 0 && rows[0].file == "data000.bin" && rows[3].slot == 16);
    CHECK(!coop_dir_ready(co) && save_rows(co).empty());
    // a copy that was cut short earlier, and a co-op save that is already there
    write_text(co / "data002Slot.bin.re7mp_tmp", "half");
    write_text(co / "data001Slot.bin", "co-op one");
    auto r = prepare_coop_dir(sp, {"data001Slot.bin", "data002Slot.bin", "../data000.bin", "notes.txt"});
    CHECK(r.ok && coop_dir_ready(co));
    CHECK(read_text(co / "data002Slot.bin") == "two" && read_text(co / "data001Slot.bin") == "co-op one");
    CHECK(read_text(co / "data00-1.bin") == "options" && read_text(co / "data00-82.bin") == "dlc");
    CHECK(!fs::exists(co / "data000.bin") && !fs::exists(co / "notes.txt") && !fs::exists(co / "data016Slot.bin") && !fs::exists(co / "data002Slot.bin.re7mp_tmp"));
    CHECK(fs::last_write_time(co / "data002Slot.bin") == fs::last_write_time(sp / "data002Slot.bin"));  // the list shows when it was saved
    // one more: its own number when free, else the lowest free one, never past 15
    auto c = copy_to_coop(sp, 2);
    CHECK(c.ok && c.placed == 3 && read_text(co / "data003Slot.bin") == "two");
    c = copy_to_coop(sp, 16);
    CHECK(c.ok && c.placed == 4 && read_text(co / "data004Slot.bin") == "sixteen");
    CHECK(!copy_to_coop(sp, 9).ok);  // no such save
    for (int i = 5; i <= 15; ++i) write_text(co / slot_filename(i), "x");
    c = copy_to_coop(sp, 1);
    CHECK(!c.ok && !c.why.empty() && read_text(co / "data001Slot.bin") == "co-op one");
    CHECK(folder_now(sp) == before);
    // nothing ticked is fine; a folder that cannot be made is said and not called ready
    const fs::path sp2 = tmp / "cf" / "userdata" / "333" / "418370" / "remote" / "win64_save";
    write_text(sp2 / "data000.bin", "auto");
    write_text(sp2.parent_path() / "win64_save_coop", "a file in the way");
    CHECK(!prepare_coop_dir(sp2, {}).ok && !coop_dir_ready(coop_dir_for(sp2)));
    fs::remove(sp2.parent_path() / "win64_save_coop");
    CHECK(prepare_coop_dir(sp2, {}).ok && save_rows(coop_dir_for(sp2)).empty());
    {   // (12.159) what Steam does not list yet: RE7 shows only what is in remotecache.vdf
        const fs::path root = fs::temp_directory_path() / "re7mp_steam_list_test" / "418370", co = root / "remote" / "win64_save_coop";
        std::error_code e;
        fs::remove_all(root.parent_path(), e);
        fs::create_directories(co);
        for (const char* n : {"data001Slot.bin", "data002Slot.bin", "data00-1.bin", "re7mp_ready.txt"}) std::ofstream(co / n) << "x";
        CHECK(saves_steam_misses(co).size() == 3);  // no list at all
        std::ofstream(root / "remotecache.vdf") << "\t\"win64_save/data002Slot.bin\"\n\t\"win64_save_coop/data001Slot.bin\"\n\t\"win64_save_coop/data00-1.bin\"\n";
        const auto m = saves_steam_misses(co);
        CHECK(m.size() == 1 && m[0] == "data002Slot.bin");  // the single-player one of the same name does not count
        fs::remove_all(root.parent_path(), e);
    }
    {   // (12.160) names and dates for the Load screen
        const fs::path d = fs::temp_directory_path() / "re7mp_label_test", co = d / "win64_save_coop";
        std::error_code e;
        fs::remove_all(d, e);
        fs::create_directories(co);
        std::ofstream(co / "data002Slot.bin", std::ios::binary) << "abc";
        std::ofstream(co / "data003Slot.bin", std::ios::binary) << "abd";
        CoopManifest older(d / "old.json"), notes(d / "new.json");
        CoopEntry o;
        o.slot = 7;  // it was in another slot when it was noted
        o.partner = "S<a>m";
        o.size = 3;
        o.crc = crc32("abc", 3);
        older.upsert(o);
        {   // (13.155) a co-op save that went into the single-player folder
            const fs::path sp = d / "win64_save";
            fs::create_directories(sp);
            std::ofstream(sp / "data007Slot.bin", std::ios::binary) << "abc";  // noted, but in the co-op folder already (as slot 2)
            std::ofstream(sp / "data008Slot.bin", std::ios::binary) << "new";  // noted and missing there
            std::ofstream(sp / "data009Slot.bin", std::ios::binary) << "own";  // noted once, and played on alone since
            std::ofstream(sp / "data010Slot.bin", std::ios::binary) << "one";  // never co-op
            CoopManifest old2(d / "old2.json");
            CoopEntry x = o;
            old2.upsert(x);
            x.slot = 8, x.crc = crc32("new", 3), old2.upsert(x);
            x.slot = 9, x.crc = crc32("was", 3), old2.upsert(x);
            CHECK(strayed_saves(old2, sp, co) == std::vector<int>{8});
            CHECK(strayed_saves(CoopManifest(d / "none.json"), sp, co).empty() && strayed_saves(old2, d / "nowhere", co).empty());
        }
        CHECK(carry_partners(older, co, notes) == 1);
        CHECK(notes.entries().size() == 1 && notes.entries()[0].slot == 2 && notes.entries()[0].partner == "S<a>m");
        CHECK(carry_partners(older, co, notes) == 0);
        CHECK(write_coop_labels(d, co, notes));
        std::ifstream f(d / "re7mp_coop_labels.json");
        const std::string t((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        f.close();
        CHECK(t.find("{\"slot\":2,\"with\":\"Sam\",\"time\":\"20") != std::string::npos);
        CHECK(t.find("{\"slot\":3,\"with\":\"\"") != std::string::npos);
        CHECK(t.find("\"on\"") == std::string::npos);  // (13.114) nobody said what they were played on
        const auto row = [&](int slot) { for (const auto& r : save_rows(co)) if (r.slot == slot) return r; return SaveRow{}; };
        std::ofstream(d / "re7mp_saved.json", std::ios::binary) << "{\"n\":3,\"slot\":2,\"bal\":\"Two players\",\"diff\":2,\"run\":\"v1;77;3;2;Two players/2=60\"}";
        const SavedInfo info = read_saved_info(d / "re7mp_saved.json");
        CHECK(info.have && info.balance == "Two players" && info.difficulty == 2);
        fs::last_write_time(co / "data003Slot.bin", info.at - std::chrono::hours(2), e);  // an older save: not the one just made
        CoopEntry three;
        three.slot = 3, three.role = "with", three.partner = "Sam", three.label = "x";
        notes.upsert(three);
        CHECK(note_saved_info(info, save_rows(co), notes) && !note_saved_info(info, save_rows(co), notes));  // once
        CHECK(played_on(tracked(notes, row(2))) == "Two players, Madhouse" && tracked(notes, row(3)) == nullptr);
        CHECK(notes.save("", true, {}, ""));
        CoopManifest again(d / "new.json");
        again.load();
        CHECK(played_on(tracked(again, row(2))) == "Two players, Madhouse" && tracked(again, row(2))->run == "v1;77;3;2;Two players/2=60" && tracked(again, row(2))->partner == "S<a>m");
        CHECK(write_coop_labels(d, co, again));
        CHECK(read_text(d / "re7mp_coop_labels.json").find("\"on\":\"Two players, Madhouse\",\"bal\":\"Two players\",\"run\":\"v1;77;3;2;Two players/2=60\"}") != std::string::npos);
        fs::last_write_time(co / "data002Slot.bin", info.at + std::chrono::minutes(5), e);  // written again while nobody looked: the label is not about this file any more
        CHECK(tracked(again, row(2)) == nullptr && played_on(tracked(again, row(2))).empty());
        {   // (13.138) the BioRand seed goes with the save, also when the balancing is not known
            const auto say = [&](const char* t) { std::ofstream(d / "re7mp_saved.json", std::ios::binary | std::ios::trunc) << t; };
            const auto back = [&](CoopManifest& m) {
                const SavedInfo i = read_saved_info(d / "re7mp_saved.json");
                fs::last_write_time(co / "data002Slot.bin", i.at + std::chrono::milliseconds(m.entries().size()), e);
                CHECK(note_saved_info(i, save_rows(co), m) && m.save("", true, {}, ""));
                m.load();
                CHECK(write_coop_labels(d, co, m));
                return read_text(d / "re7mp_coop_labels.json");
            };
            say("{\"n\":5,\"seed\":\"1234;00ff00ff00ff00ff\"}");
            std::string l = back(again);
            CHECK(l.find("\"seed\":\"1234;00ff00ff00ff00ff\"}") != std::string::npos && l.find("\"bal\"") == std::string::npos);
            CHECK(seed_of_save(tracked(again, row(2))) == "BioRand seed 1234" && played_on(tracked(again, row(2))).empty() && seed_of_save(nullptr).empty());
            fs::last_write_time(co / "data002Slot.bin", info.at - std::chrono::hours(1), e);
            say("{\"n\":6,\"seed\":\"none\",\"bal\":\"Hard\",\"diff\":1}");
            l = back(again);
            CHECK(l.find("\"seed\":\"none\",\"on\":\"Hard, Normal\"") != std::string::npos && seed_of_save(tracked(again, row(2))).empty());
            say("{\"n\":7,\"seed\":\"<b>;x\"}");
            CHECK(!read_saved_info(d / "re7mp_saved.json").have);
        }
        std::ofstream(d / "re7mp_saved.json", std::ios::binary | std::ios::trunc) << "{\"n\":4}";  // an older script
        CHECK(!read_saved_info(d / "re7mp_saved.json").have);
        fs::remove_all(d, e);
    }
}

// (12.158) a session with separate saves: the flag for the script, and who each co-op save was made with
static void test_coop_session(const fs::path& tmp) {
    const fs::path sp = tmp / "cs" / "userdata" / "111" / "418370" / "remote" / "win64_save";
    write_text(sp / "data001Slot.bin", "one");
    CHECK(prepare_coop_dir(sp, {"data001Slot.bin"}).ok);
    const fs::path co = coop_dir_for(sp);
    const auto before = folder_now(sp);
    Config c;
    c.data_dir = tmp / "cs_data";
    c.mode = Mode::Loopback;
    c.save_sync = true;
    c.save_dir = sp;
    c.coop_dir = co;
    c.save_stable_ms = 200;
    Engine e;
    std::string err;
    CHECK(e.start(c, err));
    double t = 0;
    CHECK(json_num(read_text(c.data_dir / "re7mp_saveset.json"), "time", t) && t > 1700000000.0);  // there as soon as start() is back: RE7 is started next
    CHECK(read_text(c.data_dir / "re7mp_saveset.json").find("\"coop\":true") != std::string::npos);
    std::this_thread::sleep_for(milliseconds(800));
    write_text(co / "data000.bin", "auto");
    write_text(co / "data004Slot.bin", "four");
    write_text(c.data_dir / "re7mp_saved.json", "{\"n\":1,\"bal\":\"Nightmare\",\"diff\":1,\"run\":\"r\"}");
    std::this_thread::sleep_for(milliseconds(3000));
    CoopManifest m(coop_notes_file(c.data_dir, co));
    m.load();
    CHECK(m.entries().size() == 2 && m.is_coop_slot(0) && m.is_coop_slot(4) && !m.is_coop_slot(1));  // the copied one is not "with" anybody
    for (const auto& n : m.entries()) CHECK(n.partner == "Ethan's friend" && !n.when.empty());
    for (const auto& r : save_rows(co)) CHECK(played_on(tracked(m, r)) == (r.slot == 1 ? "" : "Nightmare, Normal"));  // (13.114)
    e.stop();
    CHECK(read_text(c.data_dir / "re7mp_saveset.json").find("\"coop\":false") != std::string::npos);
    // deleted in the game's menu: forgotten. Without separation the flag says no and the notes are left alone.
    fs::remove(co / "data004Slot.bin");
    c.coop_dir.clear();
    CHECK(e.start(c, err));
    CHECK(read_text(c.data_dir / "re7mp_saveset.json").find("\"coop\":false") != std::string::npos);
    e.stop();
    m.load();
    CHECK(m.entries().size() == 2);
    c.coop_dir = co;
    CHECK(e.start(c, err));
    std::this_thread::sleep_for(milliseconds(600));
    e.stop();
    m.load();
    CHECK(m.entries().size() == 1 && m.is_coop_slot(0));
    CHECK(folder_now(sp) == before);
}

static void test_save_transfer(const fs::path& tmp) {
    const fs::path sa = tmp / "saves_a", sb = tmp / "saves_b";
    fs::create_directories(sa);
    fs::create_directories(sb);
    const auto b_single = random_bytes(2000, 99);
    write_bytes(sb / "data003Slot.bin", b_single);  // the other player's own single-player save in slot 3

    Config ca, cb;
    ca.data_dir = tmp / "st_a";
    cb.data_dir = tmp / "st_b";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost;
    cb.transport = Transport::TcpJoin;
    ca.listen_port = 28981;
    cb.peer_host = "127.0.0.1";
    cb.peer_port = 28981;
    ca.name = "Alice";
    cb.name = "Bob";
    ca.save_sync = cb.save_sync = true; ca.share_save_files = true; cb.share_save_files = true;
    ca.save_dir = sa;
    cb.save_dir = sb;
    ca.save_stable_ms = cb.save_stable_ms = 300;
    Engine a, b;
    std::string err;
    CHECK(a.start(ca, err) && b.start(cb, err));
    std::vector<std::string> loga, logb;
    std::this_thread::sleep_for(milliseconds(1800));  // connect, exchange names

    // Alice saves into slot 3 (Bob's slot 3 is a single-player save, so it must land elsewhere).
    const auto big = random_bytes(300 * 1024, 1);
    write_bytes(sa / "data000.bin", random_bytes(4096, 77));  // Alice's autosave changes too: it must stay home
    write_bytes(sa / "data003Slot.bin", std::vector<uint8_t>(big.begin(), big.begin() + 1000));  // half-written first
    std::this_thread::sleep_for(milliseconds(150));
    write_bytes(sa / "data003Slot.bin", big);
    std::this_thread::sleep_for(milliseconds(2600));
    CHECK(read_bytes(sb / "data003Slot.bin") == b_single);   // Bob's own save untouched
    CHECK(fs::exists(sb / "data004Slot.bin") && read_bytes(sb / "data004Slot.bin") == big);  // the co-op copy, one past Bob's highest save (3)
    CHECK(!fs::exists(sb / "data000.bin"));                  // Alice's autosave was not sent and Bob has no autosave of it
    CoopManifest mb(cb.data_dir / "re7mp_coop_saves.json");
    mb.load();
    CHECK(mb.entries().size() == 1 && mb.entries()[0].slot == 4 && mb.entries()[0].from == "Alice" &&
          mb.entries()[0].label.rfind("CO-OP Alice ", 0) == 0);
    CHECK(mb.entries()[0].role == "received" && mb.entries()[0].partner == "Alice");
    // ...and it says where the save came from and why it went there: one past the highest save Bob has
    CHECK(mb.entries()[0].from_slot == 3 && mb.entries()[0].why.find("one past your highest save") != std::string::npos);
    CHECK(b.status().last_save_event.find("installed in slot 4") != std::string::npos &&
          b.status().last_save_event.find("one past your highest save") != std::string::npos);
    {   // The saver's own copy is marked too, with the name of the player it was shared with.
        CoopManifest ma(ca.data_dir / "re7mp_coop_saves.json");
        ma.load();
        CHECK(ma.entries().size() == 1 && ma.entries()[0].slot == 3 && ma.entries()[0].role == "sent" &&
              ma.entries()[0].partner == "Bob" && ma.is_coop_slot(3) && !ma.is_received_slot(3));
    }
    CHECK(fs::exists(sa / "data003Slot.bin") && !fs::exists(sa / "data004Slot.bin"));  // nothing echoed back to Alice
    CHECK(b.status().saves_received == 1 && a.status().saves_sent == 1);
    std::printf("  save sharing: Alice's slot 3 became Bob's slot 4 (%s)\n", mb.entries().empty() ? "?" : mb.entries()[0].label.c_str());

    // A second save goes one past the highest again (Bob has 3 and 4, so 5); sending the same save again replaces that copy.
    const auto s5 = random_bytes(50 * 1024, 5);
    write_bytes(sa / "data005Slot.bin", s5);
    std::this_thread::sleep_for(milliseconds(2000));
    CHECK(read_bytes(sb / "data005Slot.bin") == s5);
    const auto s5b = random_bytes(60 * 1024, 6);
    write_bytes(sa / "data005Slot.bin", s5b);
    std::this_thread::sleep_for(milliseconds(2000));
    CHECK(read_bytes(sb / "data005Slot.bin") == s5b);

    // And the other direction; the copies Bob received are not sent back.
    const auto s7 = random_bytes(40 * 1024, 7);
    write_bytes(sb / "data007Slot.bin", s7);
    std::this_thread::sleep_for(milliseconds(2000));
    CHECK(fs::exists(sa / "data006Slot.bin") && read_bytes(sa / "data006Slot.bin") == s7);  // one past Alice's highest (5)
    CHECK(!fs::exists(sa / "data007Slot.bin") && !fs::exists(sa / "data001Slot.bin"));

    // A save made while the other player is not connected stays private.
    b.stop();
    std::this_thread::sleep_for(milliseconds(8000));  // long enough for "reachable" to lapse
    write_bytes(sa / "data009Slot.bin", random_bytes(10 * 1024, 9));
    write_bytes(sa / "data003Slot.bin", random_bytes(5 * 1024, 13));  // a co-op slot saved over privately
    std::this_thread::sleep_for(milliseconds(1500));
    {
        CoopManifest ma(ca.data_dir / "re7mp_coop_saves.json");
        ma.load();
        CHECK(!ma.is_coop_slot(3) && ma.is_coop_slot(5) && !ma.is_coop_slot(9));  // slot 3 is single-player again
    }
    CHECK(b.start(cb, err));
    std::this_thread::sleep_for(milliseconds(4000));
    CHECK(!fs::exists(sb / "data009Slot.bin"));
    fs::remove(sa / "data005Slot.bin");  // deleted in the game's menu: no longer listed as co-op

    // A multi-megabyte save.
    const auto huge = random_bytes(3 * 1024 * 1024, 11);
    write_bytes(sa / "data011Slot.bin", huge);
    write_text(ca.data_dir / "re7mp_saved.json", "{}");  // (12.129) the game script says a save was made: that is when the folder is looked at
    std::this_thread::sleep_for(milliseconds(4500));
    CHECK(fs::exists(sb / "data008Slot.bin") && read_bytes(sb / "data008Slot.bin") == huge);  // one past Bob's highest (7)
    std::this_thread::sleep_for(milliseconds(2500));
    {
        CoopManifest ma(ca.data_dir / "re7mp_coop_saves.json");
        ma.load();
        CHECK(!ma.is_coop_slot(5) && ma.is_coop_slot(11) && ma.entries().size() == 2);  // slot 7's copy from Bob is listed too
    }
    slurp_log(a, loga);
    slurp_log(b, logb);
    a.stop();
    b.stop();
}

// ---- 12.16: co-op saves are LABELLED, not sent --------------------------------------------------------------------------------

static void test_save_label(const fs::path& tmp) {
    const fs::path sa = tmp / "lab_saves_a", sb = tmp / "lab_saves_b";
    fs::create_directories(sa);
    fs::create_directories(sb);
    const auto b_single = random_bytes(2000, 41);
    write_bytes(sb / "data003Slot.bin", b_single);
    Config ca, cb;
    ca.data_dir = tmp / "lab_a";
    cb.data_dir = tmp / "lab_b";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost;
    cb.transport = Transport::TcpJoin;
    ca.listen_port = 28987;
    cb.peer_host = "127.0.0.1";
    cb.peer_port = 28987;
    ca.name = "Alice";
    cb.name = "Bob";
    ca.save_sync = cb.save_sync = true;  // share_save_files stays false: the new default
    ca.save_dir = sa;
    cb.save_dir = sb;
    ca.save_stable_ms = cb.save_stable_ms = 300;
    Engine a, b;
    std::string err;
    CHECK(a.start(ca, err) && b.start(cb, err));
    std::this_thread::sleep_for(milliseconds(1800));

    // Alice saves into slot 3 while connected: marked as a save with Bob. Nothing reaches Bob's folder.
    const auto big = random_bytes(200 * 1024, 42);
    write_bytes(sa / "data000.bin", random_bytes(4096, 43));  // the autosave is never marked
    write_bytes(sa / "data003Slot.bin", big);
    std::this_thread::sleep_for(milliseconds(2600));
    CHECK(read_bytes(sb / "data003Slot.bin") == b_single);
    CHECK(!fs::exists(sb / "data004Slot.bin") && !fs::exists(sb / "data000.bin"));
    {
        CoopManifest ma(ca.data_dir / "re7mp_coop_saves.json");
        ma.load();
        CHECK(ma.entries().size() == 1 && ma.entries()[0].slot == 3 && ma.entries()[0].role == "with" && ma.entries()[0].partner == "Bob");
        CHECK(ma.is_coop_slot(3) && !ma.is_received_slot(3));  // a save of mine, not a received copy
        CHECK(CoopManifest::tag_for(ma.entries()[0]) == "[CO-OP: with Bob]");
        const std::string js = read_text(ca.data_dir / "re7mp_coop_saves.json");
        CHECK(js.find("\"tag\":\"[CO-OP: with Bob]\"") != std::string::npos && js.find("\"role\":\"with\"") != std::string::npos);
    }
    CHECK(a.status().saves_labelled == 1 && a.status().saves_sent == 0 && b.status().saves_received == 0);
    CHECK(a.status().last_save_event.find("co-op save with Bob") != std::string::npos);
    CHECK(fs::exists(sa / "data003Slot.bin"));  // the save itself is untouched

    // Bob saves too: his slot is marked with Alice, and Alice's folder gets nothing.
    write_bytes(sb / "data005Slot.bin", random_bytes(30 * 1024, 44));
    std::this_thread::sleep_for(milliseconds(2000));
    {
        CoopManifest mb(cb.data_dir / "re7mp_coop_saves.json");
        mb.load();
        CHECK(mb.entries().size() == 1 && mb.entries()[0].slot == 5 && mb.entries()[0].role == "with" && mb.entries()[0].partner == "Alice");
        CHECK(!mb.is_coop_slot(3));  // his own single-player slot 3 stays unmarked
    }
    CHECK(!fs::exists(sa / "data005Slot.bin") && !fs::exists(sa / "data004Slot.bin"));

    // Saving over a marked slot while connected keeps it marked (one entry, new size); saved over while NOBODY is connected: the mark goes.
    write_bytes(sa / "data003Slot.bin", random_bytes(50 * 1024, 45));
    std::this_thread::sleep_for(milliseconds(2000));
    {
        CoopManifest ma(ca.data_dir / "re7mp_coop_saves.json");
        ma.load();
        CHECK(ma.entries().size() == 1 && ma.entries()[0].role == "with" && ma.entries()[0].size == 50 * 1024);
    }
    b.stop();
    std::this_thread::sleep_for(milliseconds(8000));
    write_bytes(sa / "data003Slot.bin", random_bytes(5 * 1024, 46));
    write_bytes(sa / "data009Slot.bin", random_bytes(10 * 1024, 47));
    std::this_thread::sleep_for(milliseconds(1500));
    {
        CoopManifest ma(ca.data_dir / "re7mp_coop_saves.json");
        ma.load();
        CHECK(!ma.is_coop_slot(3) && !ma.is_coop_slot(9));  // single-player saves
    }
    a.stop();

    // An older exe that still sends the file: this one ignores it, says so once, and installs nothing.
    fs::remove_all(sb);
    fs::create_directories(sb);
    Config oa = ca, ob = cb;
    oa.data_dir = tmp / "lab_oa";
    ob.data_dir = tmp / "lab_ob";
    oa.listen_port = 28988;
    ob.peer_port = 28988;
    oa.share_save_files = true;  // "old" sender
    Engine c, d;
    CHECK(c.start(oa, err) && d.start(ob, err));
    std::this_thread::sleep_for(milliseconds(1800));
    write_bytes(sa / "data012Slot.bin", random_bytes(20 * 1024, 48));
    std::this_thread::sleep_for(milliseconds(2600));
    CHECK(d.status().saves_received == 0);
    CHECK(!fs::exists(sb / "data001Slot.bin") && !fs::exists(sb / "data004Slot.bin"));
    std::vector<std::string> logd;
    slurp_log(d, logd);
    CHECK(count_lines(logd, "tried to send a save file") == 1);
    c.stop();
    d.stop();
}

// ---- re-signing a save for another Steam account (since the exe after 9.24) ------------------------------------------------

// A stand-in for an RE7 save: the real container header, a data header whose blocks are what the real ones look like (block 0 is the
// real RE7 one from a real save), a random body, and a correct signature at the end.
static const uint8_t kReal_RE7_Block0[8] = {0x68, 0x59, 0xbc, 0xd6, 0x73, 0xdd, 0x94, 0x74};  // the first data-header block of a real RE7 save
static std::vector<uint8_t> make_fake_save(const AccountMark& m, size_t body, uint32_t seed) {
    std::vector<uint8_t> v = {'D', 'S', 'S', 'S', 2, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0};
    v.insert(v.end(), m.format.begin(), m.format.end());
    v.insert(v.end(), m.account.begin(), m.account.end());
    const auto rest = random_bytes(16 + body, seed);  // blocks 2 and 3, then the body
    v.insert(v.end(), rest.begin(), rest.end());
    v.insert(v.end(), 4, 0);  // the signature
    autostrong_sign(v);
    return v;
}
static AccountMark mark_of(const std::vector<uint8_t>& v) {
    AccountMark m;
    CHECK(read_account_mark(v.data(), v.size(), m));
    return m;
}

static void test_save_resign(const fs::path& tmp) {
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    const auto enc = read_bytes(data / "autostrong_test_encrypted.bin");
    const auto dec = read_bytes(data / "autostrong_test_decrypted.bin");
    CHECK(enc.size() == 212 && dec.size() == 212);

    // The signature code reproduces the signatures the original tool wrote (two real files, plus - checked by hand when this was
    // written - two real RE7 saves of 4-5 MB).
    CHECK(autostrong_signature_ok(enc) && autostrong_signature_ok(dec));
    {
        auto bad = enc;
        bad[100] ^= 1;
        CHECK(!autostrong_signature_ok(bad));
        autostrong_sign(bad);
        CHECK(autostrong_signature_ok(bad) && bad != enc);
        bad[100] ^= 1;
        autostrong_sign(bad);
        CHECK(bad == enc);  // sign(original) gives back the original bytes, signature included
    }
    CHECK(classify_container(enc.data(), enc.size()) == ContainerKind::Encrypted);
    CHECK(classify_container(dec.data(), dec.size()) == ContainerKind::Plain);
    CHECK(classify_container(random_bytes(500, 1).data(), 500) == ContainerKind::Other && classify_container(enc.data(), 20) == ContainerKind::Other);
    AccountMark none;
    CHECK(!read_account_mark(dec.data(), dec.size(), none));

    // Re-signing with the file's own mark changes nothing; with another account's mark it changes exactly the account block and the
    // signature, and going back gives the original file byte for byte.
    const AccountMark mine = mark_of(enc);
    {
        auto same = enc;
        const auto r = resign_save(same, mine);
        CHECK(r.kind == ResignKind::AlreadyYours && same == enc && r.install());
        AccountMark other = mine;
        for (auto& b : other.account) b ^= 0x5a;
        auto moved = enc;
        const auto r2 = resign_save(moved, other);
        CHECK(r2.kind == ResignKind::Resigned && r2.install() && autostrong_signature_ok(moved) && mark_of(moved) == other);
        size_t diff = 0;
        for (size_t i = 0; i < enc.size(); ++i) diff += enc[i] != moved[i];
        CHECK(diff > 0 && diff <= 12);  // 8 account bytes + 4 signature bytes at most
        CHECK(std::equal(enc.begin(), enc.begin() + 24, moved.begin()) && std::equal(enc.begin() + 32, enc.end() - 4, moved.begin() + 32));
        auto back = moved;
        CHECK(resign_save(back, mine).kind == ResignKind::Resigned && back == enc);
        // a different key (another game): not installed
        AccountMark alien = mine;
        alien.format[0] ^= 1;
        auto x = enc;
        CHECK(resign_save(x, alien).kind == ResignKind::OtherKey && !resign_save(x, alien).install() && x == enc);
        // damaged: not installed, not changed
        auto d = enc;
        d[150] ^= 0x40;
        const auto dd = d;
        CHECK(resign_save(d, other).kind == ResignKind::Damaged && d == dd);
        // things that are not RE7 saves pass through
        auto rnd = random_bytes(3000, 4);
        const auto rnd0 = rnd;
        CHECK(resign_save(rnd, other).kind == ResignKind::NotApplicable && rnd == rnd0 && resign_save(rnd, other).install());
        auto pl = dec;
        CHECK(resign_save(pl, other).kind == ResignKind::NotApplicable && pl == dec);
        std::vector<uint8_t> tiny = {'D', 'S', 'S', 'S'};
        CHECK(resign_save(tiny, other).kind == ResignKind::NotApplicable);
    }

    // Learning this PC's account from the save folder.
    AccountMark A, B;
    std::memcpy(A.format.data(), kReal_RE7_Block0, 8);
    B.format = A.format;
    const uint8_t acc_a[8] = {0x8f, 0xfd, 0xa0, 0xbc, 0x2b, 0x0e, 0x21, 0xa2}, acc_b[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    std::memcpy(A.account.data(), acc_a, 8);
    std::memcpy(B.account.data(), acc_b, 8);
    const fs::path d1 = tmp / "mark_dir";
    fs::create_directories(d1);
    CoopManifest empty(tmp / "mark_manifest.json");
    AccountMark got;
    int files = 0, total = 0;
    CHECK(find_own_mark(d1, empty, got, files, total) == MarkSearch::None);                    // nothing there
    CHECK(find_own_mark(d1 / "nonexistent", empty, got, files, total) == MarkSearch::None);   // no such folder
    write_bytes(d1 / "data003Slot.bin", random_bytes(5000, 8));                               // not a container
    write_bytes(d1 / "notes.txt", make_fake_save(B, 100, 1));                                 // not a .bin
    write_bytes(d1 / "data005Slot.bin", dec);                                                 // plain: no account to learn from
    CHECK(find_own_mark(d1, empty, got, files, total) == MarkSearch::None && total == 0);
    write_bytes(d1 / "data00-1.bin", make_fake_save(A, 200, 2));
    CHECK(find_own_mark(d1, empty, got, files, total) == MarkSearch::Found && got == A && files == 1 && total == 1);
    write_bytes(d1 / "data000.bin", make_fake_save(A, 5000, 3));
    write_bytes(d1 / "data001Slot.bin", make_fake_save(B, 300, 4));  // e.g. a save copied in by hand
    CHECK(find_own_mark(d1, empty, got, files, total) == MarkSearch::Found && got == A && files == 2 && total == 3);  // the majority wins
    fs::remove(d1 / "data000.bin");
    CHECK(find_own_mark(d1, empty, got, files, total) == MarkSearch::Disagree);  // 1 against 1: not guessed
    {   // a copy this tool installed is not evidence: with slot 1 marked as received, only A remains
        CoopManifest m(tmp / "mark_manifest2.json");
        CoopEntry e;
        e.slot = 1;
        e.role = "received";
        m.upsert(e);
        CHECK(find_own_mark(d1, m, got, files, total) == MarkSearch::Found && got == A && files == 1 && total == 1);
        // the whole job, from the folder
        auto theirs = make_fake_save(B, 4000, 9);
        const auto body_before = std::vector<uint8_t>(theirs.begin() + 48, theirs.end() - 4);
        const auto r = resign_for_this_pc(theirs, d1, m);
        CHECK(r.kind == ResignKind::Resigned && mark_of(theirs) == A && autostrong_signature_ok(theirs) &&
              std::vector<uint8_t>(theirs.begin() + 48, theirs.end() - 4) == body_before &&
              r.detail.find("learned from 1 of your 1") != std::string::npos);
        auto mine_already = make_fake_save(A, 400, 10);
        CHECK(resign_for_this_pc(mine_already, d1, m).kind == ResignKind::AlreadyYours);
        auto rnd = random_bytes(2000, 11);
        CHECK(resign_for_this_pc(rnd, d1, m).kind == ResignKind::NotApplicable);
    }
    {   // nothing to learn from: a file that needs re-signing is refused, anything else passes
        const fs::path d2 = tmp / "mark_dir_empty";
        fs::create_directories(d2);
        auto theirs = make_fake_save(B, 400, 12);
        const auto before = theirs;
        const auto r = resign_for_this_pc(theirs, d2, empty);
        CHECK(r.kind == ResignKind::NoOwnSave && !r.install() && theirs == before && r.detail.find("main menu") != std::string::npos);
        auto rnd = random_bytes(2000, 13);
        CHECK(resign_for_this_pc(rnd, d2, empty).kind == ResignKind::NotApplicable);
        const auto amb = resign_for_this_pc(theirs, d1, empty);  // d1 has A and B once each
        CHECK(amb.kind == ResignKind::Ambiguous && !amb.install() && theirs == before);
    }
}

// End to end over TCP: Alice's save names Alice's Steam account; Bob's game must be handed one that names Bob's.
static void test_save_transfer_resign(const fs::path& tmp) {
    AccountMark A, B;
    std::memcpy(A.format.data(), kReal_RE7_Block0, 8);
    B.format = A.format;
    for (int i = 0; i < 8; ++i) {
        A.account[static_cast<size_t>(i)] = static_cast<uint8_t>(0x10 + i);
        B.account[static_cast<size_t>(i)] = static_cast<uint8_t>(0xB0 + i);
    }
    const fs::path sa = tmp / "rs_a", sb = tmp / "rs_b";
    fs::create_directories(sa);
    fs::create_directories(sb);
    write_bytes(sa / "data00-1.bin", make_fake_save(A, 500, 21));  // Alice's own files: her account
    write_bytes(sa / "data001Slot.bin", make_fake_save(A, 20000, 22));
    write_bytes(sb / "data00-1.bin", make_fake_save(B, 500, 23));  // Bob's: his
    write_bytes(sb / "data001Slot.bin", make_fake_save(B, 30000, 24));

    Config ca, cb;
    ca.data_dir = tmp / "rs_st_a";
    cb.data_dir = tmp / "rs_st_b";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost;
    cb.transport = Transport::TcpJoin;
    ca.listen_port = 28979;
    cb.peer_host = "127.0.0.1";
    cb.peer_port = 28979;
    ca.name = "Alice";
    cb.name = "Bob";
    ca.save_sync = cb.save_sync = true; ca.share_save_files = true; cb.share_save_files = true;
    ca.save_dir = sa;
    cb.save_dir = sb;
    ca.save_stable_ms = cb.save_stable_ms = 300;
    Engine a, b;
    std::string err;
    CHECK(a.start(ca, err) && b.start(cb, err));
    std::this_thread::sleep_for(milliseconds(1800));

    // Alice saves into slot 2 (an 800 KB "save"): Bob gets it in slot 2 (one past his highest, 1) naming BOB, body byte for byte hers.
    const auto alice_save = make_fake_save(A, 800 * 1024, 31);
    write_bytes(sa / "data002Slot.bin", alice_save);
    std::this_thread::sleep_for(milliseconds(3200));
    const fs::path got = sb / "data002Slot.bin";
    CHECK(fs::exists(got));
    const auto installed = read_bytes(got);
    CHECK(installed.size() == alice_save.size() && autostrong_signature_ok(installed) && mark_of(installed) == B);
    CHECK(installed != alice_save);
    CHECK(std::equal(alice_save.begin() + 32, alice_save.end() - 4, installed.begin() + 32));  // everything but the account block and the signature
    CHECK(mark_of(read_bytes(sb / "data001Slot.bin")) == B);  // Bob's own saves were not touched
    CoopManifest mb(cb.data_dir / "re7mp_coop_saves.json");
    mb.load();
    CHECK(mb.entries().size() == 1 && mb.entries()[0].slot == 2 && mb.entries()[0].crc == crc32(installed.data(), installed.size()) &&
          mb.entries()[0].size == installed.size());  // the manifest describes what is on disk, not what was sent
    CHECK(!mb.entries().empty() && mb.entries()[0].why.find("re-signed for your Steam account") != std::string::npos);
    CHECK(b.status().last_save_event.find("re-signed for your Steam account") != std::string::npos && b.status().saves_received == 1);
    CHECK(fs::exists(sa / "data002Slot.bin") && read_bytes(sa / "data002Slot.bin") == alice_save);  // Alice's own file is untouched
    std::this_thread::sleep_for(milliseconds(6500));  // the 5-second re-check must still accept the re-signed copy
    mb.load();
    CHECK(mb.entries().size() == 1 && b.status().last_save_event.find("no longer holds") == std::string::npos);

    // A file that is not an RE7 container still goes through unchanged (the plain-bytes behaviour of the older tests).
    const auto plain = random_bytes(40 * 1024, 41);
    write_bytes(sa / "data003Slot.bin", plain);
    std::this_thread::sleep_for(milliseconds(2600));
    CHECK(fs::exists(sb / "data003Slot.bin") && read_bytes(sb / "data003Slot.bin") == plain);
    a.stop();
    b.stop();

    // Bob with no save of his own: the incoming save is refused, with the way out in the message, and nothing is written.
    const fs::path sc = tmp / "rs_c";
    fs::create_directories(sc);
    Config cc = cb;
    cc.data_dir = tmp / "rs_st_c";
    cc.save_dir = sc;
    Engine a2, c;
    ca.data_dir = tmp / "rs_st_a2";
    CHECK(a2.start(ca, err) && c.start(cc, err));
    std::this_thread::sleep_for(milliseconds(1800));
    write_bytes(sa / "data004Slot.bin", make_fake_save(A, 60 * 1024, 51));
    std::this_thread::sleep_for(milliseconds(2800));
    CHECK(c.status().saves_received == 0 && c.status().last_save_event.find("NOT installed") != std::string::npos &&
          c.status().last_save_event.find("main menu") != std::string::npos);
    int n_files = 0;
    for (const auto& e : fs::directory_iterator(sc)) { (void)e; ++n_files; }
    CHECK(n_files == 0);
    a2.stop();
    c.stop();
    std::printf("  save re-signing: Alice's save arrived naming Bob's account, body untouched\n");
}

// (9.42) Which Steam account's folder, and the exe-to-exe account message.
static void test_save_accounts(const fs::path& tmp) {
    // --- the account message text ---
    {
        uint32_t a = 0;
        CHECK(account_text(759758082u) == "acct|1|759758082");
        CHECK(parse_account_text("acct|1|759758082", a) && a == 759758082u);
        CHECK(parse_account_text("acct|1|4294967295", a) && a == 4294967295u);
        CHECK(parse_account_text("acct|1|1", a) && a == 1u);
        const char* bad[] = {"", "acct|1|", "acct|1|0", "acct|1|4294967296", "acct|1|-5", "acct|1|12 34", "acct|1|12a", "acct|2|5", "acct|1|00000000001",
                             "ACCT|1|5", "acct|1|+5", "acct||5", "x|acct|1|5"};
        for (const char* b : bad) {
            uint32_t out = 77;
            CHECK(!parse_account_text(b, out) && out == 77);  // a refused text leaves the output alone
        }
    }
    // --- the account id out of a folder path ---
    {
        const fs::path root = "C:/Program Files (x86)/Steam";
        CHECK(account_of_save_dir(root / "userdata" / "759758082" / "418370" / "remote" / "win64_save") == 759758082u);
        CHECK(account_of_save_dir(fs::path("/a/userdata/1055164497/418370/remote/win64_save/")) == 1055164497u);  // trailing separator
        CHECK(account_of_save_dir(fs::path("/a/userdata/5/418370/remote/WIN64_SAVE")) == 5u);                  // Windows is not case sensitive
        CHECK(account_of_save_dir(fs::path("/a/userdata/759758082/418370/remote")) == 0);                      // not the save folder itself
        CHECK(account_of_save_dir(fs::path("/a/userdata/759758082/883710/remote/win64_save")) == 0);            // another game
        CHECK(account_of_save_dir(fs::path("/a/userdata/abc/418370/remote/win64_save")) == 0);                  // not a number
        CHECK(account_of_save_dir(fs::path("/a/userdata/0/418370/remote/win64_save")) == 0);                    // 0 is "nobody"
        CHECK(account_of_save_dir(fs::path("/a/userdata/99999999999/418370/remote/win64_save")) == 0);          // does not fit 32 bits
        CHECK(account_of_save_dir(fs::path("D:/my saves")) == 0 && account_of_save_dir(fs::path()) == 0);
    }
    // --- loginusers.vdf ---
    {
        constexpr uint64_t kBase = 76561197960265728ull;
        const std::string id_a = std::to_string(kBase + 759758082ull), id_b = std::to_string(kBase + 1055164497ull);
        const std::string vdf = "\"users\"\r\n{\r\n\t\"" + id_b + "\"\r\n\t{\r\n\t\t\"AccountName\"\t\t\"old\"\r\n\t\t\"PersonaName\"\t\t\"Old \\\"one\\\"\"\r\n"
                                "\t\t\"MostRecent\"\t\t\"0\"\r\n\t\t\"Timestamp\"\t\t\"1600000000\"\r\n\t}\r\n\t\"" + id_a +
                                "\"\r\n\t{\r\n\t\t\"AccountName\"\t\t\"new\"\r\n\t\t\"MostRecent\"\t\t\"1\"\r\n\t}\r\n}\r\n";
        CHECK(last_login_from_vdf(vdf) == 759758082u);
        std::string flipped = vdf;  // the other way round: B most recent
        flipped.replace(flipped.find("\"MostRecent\"\t\t\"0\""), 17, "\"MostRecent\"\t\t\"1\"");
        flipped.replace(flipped.rfind("\"MostRecent\"\t\t\"1\""), 17, "\"MostRecent\"\t\t\"0\"");
        CHECK(last_login_from_vdf(flipped) == 1055164497u);
        CHECK(last_login_from_vdf("") == 0 && last_login_from_vdf("garbage { \"x\" ") == 0 && last_login_from_vdf("\"users\" { }") == 0);
        CHECK(last_login_from_vdf("\"users\" { \"" + id_a + "\" { \"MostRecent\" \"0\" } }") == 0);   // nobody marked
        CHECK(last_login_from_vdf("\"users\" { \"12345\" { \"MostRecent\" \"1\" } }") == 0);           // not a 64-bit Steam id
        CHECK(last_login_from_vdf("\"MostRecent\" \"1\"") == 0);                                       // not inside a user block
        CHECK(last_login_from_vdf("// a comment\n\"users\" { \"" + id_a + "\" { \"MostRecent\" \"1\" } }") == 759758082u);
    }
    // --- choosing the folder with two accounts on the PC ---
    const fs::path steam = tmp / "acct_steam";
    const fs::path dir_new = steam / "userdata" / "759758082" / "418370" / "remote" / "win64_save";  // the account in use
    const fs::path dir_old = steam / "userdata" / "1055164497" / "418370" / "remote" / "win64_save"; // the old account, with the NEWER file
    fs::create_directories(dir_new);
    fs::create_directories(dir_old);
    write_bytes(dir_new / "data001Slot.bin", random_bytes(100, 1));
    std::this_thread::sleep_for(milliseconds(50));
    write_bytes(dir_old / "data001Slot.bin", random_bytes(100, 2));  // written last: the old rule ("newest file wins") picks THIS one
    {
        const auto old_rule = find_save_dirs(steam);
        CHECK(!old_rule.empty() && old_rule.front() == dir_old);
        auto c = choose_save_dir(steam, 759758082u);
        CHECK(c.how == DirHow::SteamRunning && c.dir == dir_new && c.account == 759758082u && c.why.find("759758082") != std::string::npos);
        c = choose_save_dir(steam, 1055164497u);
        CHECK(c.how == DirHow::SteamRunning && c.dir == dir_old && c.account == 1055164497u);
        c = choose_save_dir(steam, 424242u);  // signed in, but never ran RE7: no guessing at another account's folder
        CHECK(c.how == DirHow::None && c.dir.empty() && c.why.find("424242") != std::string::npos && c.why.find("main menu") != std::string::npos);
        c = choose_save_dir(steam, 0);  // Steam not running, nothing says who was last: the old rule, and it says so
        CHECK(c.how == DirHow::NewestFiles && c.dir == dir_old && c.account == 1055164497u && c.why.find("newest") != std::string::npos);
        constexpr uint64_t kBase = 76561197960265728ull;
        write_text(steam / "config" / "loginusers.vdf",
                   "\"users\"\n{\n\t\"" + std::to_string(kBase + 759758082ull) + "\"\n\t{\n\t\t\"MostRecent\"\t\t\"1\"\n\t}\n\t\"" +
                       std::to_string(kBase + 1055164497ull) + "\"\n\t{\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n}\n");
        CHECK(steam_last_login(steam) == 759758082u);
        c = choose_save_dir(steam, 0);  // Steam not running, but the last sign-in is known
        CHECK(c.how == DirHow::LastLogin && c.dir == dir_new && c.account == 759758082u);
        c = choose_save_dir(steam, 1055164497u);  // running wins over the file
        CHECK(c.how == DirHow::SteamRunning && c.dir == dir_old);
        CHECK(choose_save_dir(tmp / "acct_no_steam", 759758082u).how == DirHow::None);
        CHECK(choose_save_dir(tmp / "acct_no_steam", 0).how == DirHow::None);
        CHECK(steam_last_login(tmp / "acct_no_steam") == 0);
    }
    // --- replacing the folder kept in the box ---
    {
        const auto right = choose_save_dir(steam, 759758082u);
        auto fix = correct_save_dir(dir_old, right);  // the old path kept in re7mp.ini
        CHECK(fix.change && fix.why.find("1055164497") != std::string::npos && fix.why.find("759758082") != std::string::npos);
        CHECK(correct_save_dir(fs::path(), right).change);                 // an empty box
        CHECK(!correct_save_dir(dir_new, right).change);                   // already the right one
        CHECK(!correct_save_dir(fs::path("D:/my saves"), right).change);   // typed on purpose: never touched
        SaveDirChoice guess;
        guess.how = DirHow::NewestFiles;
        guess.dir = dir_old;
        guess.account = 1055164497u;
        CHECK(!correct_save_dir(dir_new, guess).change);                   // a guess never overrides what is in the box
        CHECK(!correct_save_dir(dir_old, SaveDirChoice{}).change);         // nothing chosen: nothing changed
        SaveDirChoice last = right;
        last.how = DirHow::LastLogin;
        CHECK(correct_save_dir(dir_old, last).change);                     // the last sign-in counts too
    }
    // --- the manifest names both accounts and keeps the one in each entry ---
    {
        const fs::path mp = tmp / "acct_manifest.json";
        CoopManifest m(mp);
        CoopEntry e;
        e.slot = 4;
        e.label = "CO-OP Bob 2026-11-14 10:00";
        e.from = "Bob";
        e.partner = "Bob";
        e.role = "received";
        e.crc = 1234;
        e.size = 99;
        e.partner_account = 1055164497u;
        m.upsert(e);
        m.set_accounts(759758082u, 1055164497u);
        CHECK(m.save("ok", true, {1, 4}, "x"));
        const std::string txt = read_text(mp);
        double v = 0;
        CHECK(json_num(txt, "account", v) && v == 759758082.0);
        CHECK(txt.find("\"partner_account\":1055164497,\"why\"") != std::string::npos);  // the entry's own
        CHECK(txt.find("\"dir\":\"x\",\"account\":759758082,\"partner_account\":1055164497}") != std::string::npos);  // the manifest's
        CoopManifest back(mp);
        back.load();
        CHECK(back.entries().size() == 1 && back.entries()[0].partner_account == 1055164497u);
        CoopManifest fresh(tmp / "acct_manifest2.json");  // nobody told yet: 0, which the panel reads as "not known"
        fresh.save("ok", true);
        CHECK(json_num(read_text(tmp / "acct_manifest2.json"), "account", v) && v == 0.0);
        write_text(mp, "{\"enabled\":true,\"last\":\"\",\"entries\":[{\"slot\":2,\"label\":\"x\",\"crc\":5}],\"occupied\":[],\"dir\":\"\"}");  // a 9.41 file
        CoopManifest old(mp);
        old.load();
        CHECK(old.entries().size() == 1 && old.entries()[0].partner_account == 0);
    }
    // --- two re7mp.exe tell each other their account; the script never sees the message ---
    {
        AccountMark A, B;
        std::memcpy(A.format.data(), kReal_RE7_Block0, 8);
        B.format = A.format;
        for (int i = 0; i < 8; ++i) {
            A.account[static_cast<size_t>(i)] = static_cast<uint8_t>(0x10 + i);
            B.account[static_cast<size_t>(i)] = static_cast<uint8_t>(0xB0 + i);
        }
        const fs::path sa = tmp / "acct_a" / "userdata" / "111111" / "418370" / "remote" / "win64_save";
        const fs::path sb = tmp / "acct_b" / "userdata" / "222222" / "418370" / "remote" / "win64_save";
        fs::create_directories(sa);
        fs::create_directories(sb);
        write_bytes(sa / "data00-1.bin", make_fake_save(A, 500, 61));
        write_bytes(sb / "data00-1.bin", make_fake_save(B, 500, 62));
        Config ca, cb;
        ca.data_dir = tmp / "acct_st_a";
        cb.data_dir = tmp / "acct_st_b";
        ca.mode = cb.mode = Mode::Network;
        ca.transport = Transport::TcpHost;
        cb.transport = Transport::TcpJoin;
        ca.listen_port = 28961;
        cb.peer_host = "127.0.0.1";
        cb.peer_port = 28961;
        ca.name = "Alice";
        cb.name = "Bob";
        ca.save_sync = cb.save_sync = true; ca.share_save_files = true; cb.share_save_files = true;
        ca.save_dir = sa;
        cb.save_dir = sb;
        ca.save_stable_ms = cb.save_stable_ms = 300;
        Engine a, b;
        std::string err;
        CHECK(a.start(ca, err) && b.start(cb, err));
        for (int i = 0; i < 100 && !(a.status().peer_account != 0 && b.status().peer_account != 0); ++i) std::this_thread::sleep_for(milliseconds(100));
        CHECK(a.status().my_account == 111111u && b.status().my_account == 222222u);
        CHECK(a.status().peer_account == 222222u && b.status().peer_account == 111111u);
        std::this_thread::sleep_for(milliseconds(300));
        double v = 0;
        CHECK(json_num(read_text(ca.data_dir / "re7mp_coop_saves.json"), "account", v) && v == 111111.0);
        CHECK(json_num(read_text(ca.data_dir / "re7mp_coop_saves.json"), "partner_account", v) && v == 222222.0);
        CHECK(inbox_size(ca.data_dir) == 0 && inbox_size(cb.data_dir) == 0);  // exe to exe: nothing reached either script
        CHECK(a.status().messages_received == 0 && b.status().messages_received == 0);
        // A save made now carries the accounts into the manifests: Bob's received copy names Alice's account, Alice's sent one Bob's.
        write_bytes(sa / "data001Slot.bin", make_fake_save(A, 30000, 63));
        for (int i = 0; i < 80 && b.status().saves_received == 0; ++i) std::this_thread::sleep_for(milliseconds(100));
        std::this_thread::sleep_for(milliseconds(400));
        CoopManifest ma(ca.data_dir / "re7mp_coop_saves.json"), mb(cb.data_dir / "re7mp_coop_saves.json");
        ma.load();
        mb.load();
        CHECK(mb.entries().size() == 1 && mb.entries()[0].role == "received" && mb.entries()[0].partner_account == 111111u);
        CHECK(ma.entries().size() == 1 && ma.entries()[0].role == "sent" && ma.entries()[0].partner_account == 222222u);
        auto log = a.drain_log();
        CHECK(count_lines(log, "Steam account 111111") >= 1 && count_lines(log, "other player's PC uses Steam account 222222") == 1);
        CHECK(count_lines(log, "never confirmed") == 0);
        a.stop();
        b.stop();
    }
    // --- a folder that is not a userdata path: nothing is sent, and what arrives is still taken ---
    {
        const fs::path sa = tmp / "acct_c" / "userdata" / "333333" / "418370" / "remote" / "win64_save";
        const fs::path sb = tmp / "acct_d_plain";
        fs::create_directories(sa);
        fs::create_directories(sb);
        Config ca, cb;
        ca.data_dir = tmp / "acct_st_c";
        cb.data_dir = tmp / "acct_st_d";
        ca.mode = cb.mode = Mode::Network;
        ca.transport = Transport::TcpHost;
        cb.transport = Transport::TcpJoin;
        ca.listen_port = 28962;
        cb.peer_host = "127.0.0.1";
        cb.peer_port = 28962;
        ca.name = "Carol";
        cb.name = "Dan";
        ca.save_sync = cb.save_sync = true; ca.share_save_files = true; cb.share_save_files = true;
        ca.save_dir = sa;
        cb.save_dir = sb;
        Engine a, b;
        std::string err;
        CHECK(a.start(ca, err) && b.start(cb, err));
        for (int i = 0; i < 100 && b.status().peer_account == 0; ++i) std::this_thread::sleep_for(milliseconds(100));
        std::this_thread::sleep_for(milliseconds(500));
        CHECK(a.status().my_account == 333333u && b.status().my_account == 0);
        CHECK(b.status().peer_account == 333333u);  // Dan hears Carol's account
        CHECK(a.status().peer_account == 0);        // Dan's folder has no account in its path, so he says nothing
        const auto log = b.drain_log();
        CHECK(count_lines(log, "not a standard userdata") == 1);
        a.stop();
        b.stop();
    }
    // --- the loopback bot answers like a real player's exe: same PC, same account ---
    {
        const fs::path sl = tmp / "acct_l" / "userdata" / "444444" / "418370" / "remote" / "win64_save";
        fs::create_directories(sl);
        Config cl;
        cl.data_dir = tmp / "acct_st_l";
        cl.mode = Mode::Loopback;
        cl.transport = Transport::TcpHost;
        cl.listen_port = 28963;
        cl.save_sync = true; cl.share_save_files = true;
        cl.save_dir = sl;
        cl.name = "Me";
        Engine l;
        std::string err;
        CHECK(l.start(cl, err));
        for (int i = 0; i < 100 && l.status().peer_account == 0; ++i) std::this_thread::sleep_for(milliseconds(100));
        CHECK(l.status().my_account == 444444u && l.status().peer_account == 444444u);
        CHECK(count_lines(l.drain_log(), "the same as this PC's") == 1);
        l.stop();
    }
    std::printf("  steam accounts: folder by account, both ids swapped between two exes, manifest names them\n");
}

// (9.32) The game lists only 15 saves. A co-op save that arrives while all 15 slots hold a file replaces the OLDEST co-op copy that was
// installed here (and says so); when all 15 hold saves of your own it is not installed, and the message says why. Nothing is put past slot 15.
static void test_save_slots_full(const fs::path& tmp) {
    const fs::path sa = tmp / "full_a", sb = tmp / "full_b", sc = tmp / "full_c";
    fs::create_directories(sa);
    fs::create_directories(sb);
    fs::create_directories(sc);
    Config ca, cb;
    ca.data_dir = tmp / "full_st_a";
    cb.data_dir = tmp / "full_st_b";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost;
    cb.transport = Transport::TcpJoin;
    ca.listen_port = 28977;
    cb.peer_host = "127.0.0.1";
    cb.peer_port = 28977;
    ca.name = "Alice";
    cb.name = "Bob";
    ca.save_sync = cb.save_sync = true; ca.share_save_files = true; cb.share_save_files = true;
    ca.save_dir = sa;
    cb.save_dir = sb;
    ca.save_stable_ms = cb.save_stable_ms = 300;

    // Bob has all 15 slots taken. 2 and 9 are copies of saves of Zed's that were installed here (2 the older); 14 is a save of his own that he
    // sent to Zed long ago (never replaced, however old); the rest are saves of his own.
    std::vector<std::vector<uint8_t>> bob(static_cast<size_t>(kMaxSlot) + 1);
    for (int i = 1; i <= kMaxSlot; ++i) {
        bob[static_cast<size_t>(i)] = random_bytes(2000 + static_cast<size_t>(i), 700 + static_cast<uint32_t>(i));
        write_bytes(sb / slot_filename(i), bob[static_cast<size_t>(i)]);
    }
    fs::create_directories(cb.data_dir);
    {
        CoopManifest pre(cb.data_dir / "re7mp_coop_saves.json");
        auto add = [&](int slot, const char* when, const char* role, int from_slot) {
            CoopEntry c;
            c.slot = slot;
            c.when = when;
            c.label = std::string("CO-OP Zed ") + when;
            c.from = c.partner = "Zed";
            c.role = role;
            c.from_slot = from_slot;
            c.crc = crc32(bob[static_cast<size_t>(slot)].data(), bob[static_cast<size_t>(slot)].size());
            c.size = bob[static_cast<size_t>(slot)].size();
            pre.upsert(c);
        };
        add(9, "2020-03-01 10:00", "received", 1);
        add(2, "2019-10-15 08:00", "received", 3);
        add(14, "2018-01-01 00:00", "sent", 0);
        CHECK(pre.save("", true));
    }
    Engine a, b;
    std::string err;
    CHECK(a.start(ca, err) && b.start(cb, err));
    std::this_thread::sleep_for(milliseconds(1800));

    const auto first = random_bytes(50 * 1024, 71);
    write_bytes(sa / "data005Slot.bin", first);
    std::this_thread::sleep_for(milliseconds(3000));
    CHECK(read_bytes(sb / "data002Slot.bin") == first);  // the oldest co-op copy (2) was replaced
    bool untouched = true;
    for (int i = 1; i <= kMaxSlot; ++i) {
        if (i != 2 && read_bytes(sb / slot_filename(i)) != bob[static_cast<size_t>(i)]) untouched = false;
    }
    CHECK(untouched);                                        // ...and nothing else was touched: not the newer copy (9), not the one he sent (14), none of his own
    CHECK(!fs::exists(sb / "data016Slot.bin"));              // nothing past the 15th
    {
        CoopManifest mb(cb.data_dir / "re7mp_coop_saves.json");
        mb.load();
        const CoopEntry* got = nullptr;
        for (const auto& e : mb.entries()) {
            if (e.slot == 2) got = &e;
        }
        CHECK(mb.entries().size() == 3 && got != nullptr && got->from == "Alice" && got->role == "received" && got->from_slot == 5);
        CHECK(got != nullptr && got->why.find("all 15 save slots were taken, so it replaced your oldest co-op copy (from Zed, received 2019-10-15 08:00)") != std::string::npos);
        CHECK(mb.is_coop_slot(14) && !mb.is_received_slot(14) && mb.is_received_slot(9));
    }
    CHECK(b.status().last_save_event.find("installed in slot 2") != std::string::npos &&
          b.status().last_save_event.find("replaced your oldest co-op copy") != std::string::npos && b.status().saves_received == 1);

    // The next save goes the same way: the oldest copy now is slot 9 (the one in slot 2 is new).
    const auto second = random_bytes(40 * 1024, 72);
    write_bytes(sa / "data006Slot.bin", second);
    std::this_thread::sleep_for(milliseconds(3000));
    CHECK(read_bytes(sb / "data009Slot.bin") == second && read_bytes(sb / "data002Slot.bin") == first);
    CHECK(!fs::exists(sb / "data016Slot.bin") && read_bytes(sb / "data014Slot.bin") == bob[14]);
    a.stop();
    b.stop();

    // All 15 slots hold saves of Bob's own: no co-op copy that could be replaced, so the save is not installed and the message says what to do.
    std::vector<std::vector<uint8_t>> own(static_cast<size_t>(kMaxSlot) + 1);
    for (int i = 1; i <= kMaxSlot; ++i) {
        own[static_cast<size_t>(i)] = random_bytes(1500 + static_cast<size_t>(i), 900 + static_cast<uint32_t>(i));
        write_bytes(sc / slot_filename(i), own[static_cast<size_t>(i)]);
    }
    Config cc = cb;
    cc.data_dir = tmp / "full_st_c";
    cc.save_dir = sc;
    Config ca2 = ca;
    ca2.data_dir = tmp / "full_st_a2";
    Engine a2, c;
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(a2.start(ca2, err) && c.start(cc, err));
    std::this_thread::sleep_for(milliseconds(1800));
    write_bytes(sa / "data007Slot.bin", random_bytes(30 * 1024, 73));
    std::this_thread::sleep_for(milliseconds(3000));
    CHECK(c.status().saves_received == 0);
    CHECK(c.status().last_save_event.find("No save slot for the co-op save from Alice") != std::string::npos &&
          c.status().last_save_event.find("all of them hold saves of your own") != std::string::npos &&
          c.status().last_save_event.find("Delete one in the game") != std::string::npos);
    bool own_untouched = true;
    int n_files = 0;
    for (int i = 1; i <= kMaxSlot; ++i) {
        if (read_bytes(sc / slot_filename(i)) != own[static_cast<size_t>(i)]) own_untouched = false;
    }
    for (const auto& e : fs::directory_iterator(sc)) { (void)e; ++n_files; }
    CHECK(own_untouched && n_files == kMaxSlot);             // his own saves are never overwritten, and nothing was added
    a2.stop();
    c.stop();
    std::printf("  full save folder: the oldest co-op copy is replaced; with 15 saves of his own nothing is installed\n");
}

static void test_save_loopback_echo(const fs::path& tmp) {
    std::string err;
    // Loopback over TCP: the bot sends your save back as its own co-op save.
    const fs::path saves = tmp / "lb_saves";
    fs::create_directories(saves);
    write_bytes(saves / "data002Slot.bin", random_bytes(1000, 2));  // an existing single-player save
    Config cl;
    cl.data_dir = tmp / "lb_data";
    cl.mode = Mode::Loopback;
    cl.transport = Transport::TcpHost;
    cl.listen_port = 28995;
    cl.save_sync = true; cl.share_save_files = true;
    cl.save_dir = saves;
    cl.save_stable_ms = 300;
    cl.name = "Me";
    Engine l;
    CHECK(l.start(cl, err));
    // A save is only sent while the other player is there ("Saves you make while connected"). The bot appears about 2 s after the start, so
    // writing at a fixed 1.5 s raced it and failed about half the time: wait until its name has arrived.
    for (int i = 0; i < 100 && l.status().remote_name.empty(); ++i) std::this_thread::sleep_for(milliseconds(100));
    CHECK(l.status().remote_name == "Ethan's friend");
    std::this_thread::sleep_for(milliseconds(500));
    const auto mine = random_bytes(100 * 1024, 3);
    write_bytes(saves / "data002Slot.bin", mine);
    for (int i = 0; i < 100 && !(fs::exists(saves / "data003Slot.bin") && read_bytes(saves / "data003Slot.bin") == mine); ++i) {
        std::this_thread::sleep_for(milliseconds(100));  // up to 10 s: a slow or busy machine is fine
    }
    std::this_thread::sleep_for(milliseconds(300));
    CHECK(fs::exists(saves / "data003Slot.bin") && read_bytes(saves / "data003Slot.bin") == mine);
    CoopManifest ml(cl.data_dir / "re7mp_coop_saves.json");
    ml.load();
    CHECK(ml.entries().size() == 2);  // the copy in slot 3 from the bot (one past your highest), and your own slot 2, shared with the bot
    for (const auto& le : ml.entries()) {
        if (le.slot == 3) CHECK(le.role == "received" && le.partner == "Ethan's friend" && le.label.rfind("CO-OP Ethan's friend ", 0) == 0);
        else CHECK(le.slot == 2 && le.role == "sent" && le.partner == "Ethan's friend");
    }
    l.stop();
}

// Loopback over TCP: the bot plays the host and sends two pretend enemies, one circling it, one standing still.
static void test_loopback_enemies(const fs::path& tmp) {
    const fs::path dir = tmp / "lb_enemies";
    Engine e;
    Config cfg;
    cfg.data_dir = dir;
    cfg.mode = Mode::Loopback;
    cfg.transport = Transport::TcpHost;
    cfg.listen_port = 28987;
    std::string err;
    CHECK(e.start(cfg, err));
    fs::create_directories(dir);
    std::thread g([&] { fake_game(dir, 100.0, 200.0, 2600, nullptr); });
    std::this_thread::sleep_for(milliseconds(1200));
    std::string first, second;
    double n1 = 0, n2 = 0;
    CHECK(read_state(dir, first, &n1));
    std::this_thread::sleep_for(milliseconds(700));
    CHECK(read_state(dir, second, &n2));
    g.join();
    CHECK(n2 > n1 && n1 >= 1);  // snapshots keep arriving
    // two entries, "Em3000" (Jack's id, circling the bot; 9.35) and "Em9998" (8 m from where you first were, standing still), 13 fields each
    auto fields = [](const std::string& blob) {
        std::vector<std::vector<std::string>> rows;
        std::stringstream ss(blob);
        std::string entry;
        while (std::getline(ss, entry, ';')) {
            std::vector<std::string> f;
            std::stringstream es(entry);
            std::string x;
            while (std::getline(es, x, ',')) f.push_back(x);
            rows.push_back(f);
        }
        return rows;
    };
    const auto r1 = fields(first), r2 = fields(second);
    CHECK(r1.size() == 2 && r2.size() == 2 && r1[0].size() == 13 && r1[0][0] == "Em3000" && r1[1][0] == "Em9998");
    if (r1.size() == 2 && r2.size() == 2) {
        CHECK(r1[1][1] == r2[1][1] && r1[1][3] == r2[1][3]);   // the standing one has not moved
        CHECK(r1[0][1] != r2[0][1] || r1[0][3] != r2[0][3]);   // the moving one has
        CHECK(std::fabs(std::stod(r1[1][1]) - 108.0) < 1.0);  // 8 m along x from where the fake game first stood (x=100)
    }
    CHECK(e.status().states_received >= 2 && e.status().states_sent == 0);
    e.stop();
}


// ---- versions --------------------------------------------------------------------------------

// A datagram from a re7mp.exe with another protocol version, built the way the real one would be (same header).
static std::vector<uint8_t> packet_with_version(uint8_t version) {
    PositionPacket p = make_position(1234, 1, 1, 2, 3, 0, 0, 0, 1, 0);
    p.h.version = version;
    const auto* b = reinterpret_cast<const uint8_t*>(&p);
    return std::vector<uint8_t>(b, b + sizeof(p));
}

static void test_versions(const fs::path& tmp) {
    // The release number: "0.<n>", and the same in the Lua script as in src/version.hpp.
    CHECK(std::regex_match(std::string(kReleaseVersion), std::regex("[0-9]+\\.[0-9]+(\\.[0-9]+)?")));
    const std::string lua = read_text(RE7MP_LUA_PATH);
    std::smatch m;
    CHECK(std::regex_search(lua, m, std::regex("RELEASE = \"([0-9.]+)\"")));
    CHECK(m.size() > 1 && m[1].str() == kReleaseVersion);
    // (10.26) the labels re7mp.exe reads out of its own copy of the script, with the reader it uses: the release, the build and the alpha number (0 = a
    // normal release; the alpha packer sets it for an alpha release). The script of a normal release says ALPHA = "0".
    CHECK(script_release(lua) == kReleaseVersion && std::regex_match(script_build(lua), std::regex("[0-9]+\\.[0-9]+")) && script_alpha(lua) >= 0);
    CHECK(lua.find("\n    ALPHA = \"") != std::string::npos && lua.find("\n    ALPHA = \"") < 16384);  // inside the first 16 KB, where script_alpha looks

    // Foreign-version detection: ours is not "foreign", another protocol version is, garbage is neither.
    const auto ours = packet_with_version(kProtocolVersion);
    const auto old5 = packet_with_version(5);
    const auto new9 = packet_with_version(9);
    CHECK(peek_foreign_version(ours.data(), ours.size()) == -1 && peek_type(ours.data(), ours.size()) >= 0);
    CHECK(peek_foreign_version(old5.data(), old5.size()) == 5 && peek_type(old5.data(), old5.size()) == -1);
    CHECK(peek_foreign_version(new9.data(), new9.size()) == 9);
    CHECK(peek_foreign_version("hello world, this is not ours", 29) == -1);
    CHECK(peek_foreign_version(ours.data(), 4) == -1);

    // An engine receiving a packet from another protocol version reports it, and clears it when a good packet arrives.
    Engine e;
    Config c;
    c.data_dir = tmp / "ver";
    c.mode = Mode::Network;
    c.transport = Transport::TcpHost;
    c.listen_port = 28967;
    c.name = "Eve";
    std::string err;
    CHECK(e.start(c, err));
    std::string uerr;
    auto tcp = TcpTransport::create(TcpTransport::Role::Join, 0, "127.0.0.1", 28967, uerr);
    CHECK(tcp != nullptr);
    if (tcp) {
        uint8_t rb[512];
        for (int i = 0; i < 150 && !tcp->connected(); ++i) tcp->recv(rb, sizeof(rb), 20);  // the client connects while we poll it
        CHECK(tcp->connected());
        for (int i = 0; i < 20; ++i) {
            tcp->send(old5.data(), old5.size());
            tcp->recv(rb, sizeof(rb), 25);
        }
        CHECK(e.status().foreign_protocol == 5);
        CHECK(count_lines(e.drain_log(), "protocol 5, yours uses") == 1);  // said once, not for every packet
        for (int i = 0; i < 20; ++i) {
            tcp->send(ours.data(), ours.size());
            tcp->recv(rb, sizeof(rb), 25);
        }
        CHECK(e.status().foreign_protocol == 0);
    }
    e.stop();
}


// ============================================================================================
// Zip unpacking, the update check, the exe swap and the REFramework installer
// ============================================================================================
static std::vector<uint8_t> test_text_block(int n) {  // mirrors text_block() in tools/make_zip_fixtures.py
    std::string s;
    for (int i = 0; i < n; ++i) s += "The quick brown fox jumps over " + std::to_string(i) + " lazy dogs\n";
    return std::vector<uint8_t>(s.begin(), s.end());
}
static std::vector<uint8_t> test_fake_exe(size_t n, uint32_t seed) {  // mirrors fake_exe()
    auto v = random_bytes(n - 2, seed);
    v.insert(v.begin(), {'M', 'Z'});
    return v;
}
static std::string text_of_file(const fs::path& p) {
    const auto b = read_bytes(p);
    return std::string(b.begin(), b.end());
}
static std::vector<uint8_t> bytes_of(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }
// A zip with stored (uncompressed) entries, built here so these checks need no fixture file.
static std::vector<uint8_t> make_stored_zip(const std::vector<std::pair<std::string, std::string>>& files) {
    std::vector<uint8_t> out, central;
    const auto u16 = [](std::vector<uint8_t>& v, uint32_t x) {
        v.push_back(static_cast<uint8_t>(x & 255));
        v.push_back(static_cast<uint8_t>((x >> 8) & 255));
    };
    const auto u32 = [&](std::vector<uint8_t>& v, uint32_t x) {
        u16(v, x & 0xFFFF);
        u16(v, x >> 16);
    };
    for (const auto& f : files) {
        const uint32_t off = static_cast<uint32_t>(out.size()), size = static_cast<uint32_t>(f.second.size()), crc = crc32(f.second.data(), f.second.size());
        u32(out, 0x04034b50); u16(out, 20); u16(out, 0); u16(out, 0); u16(out, 0); u16(out, 0x21); u32(out, crc); u32(out, size); u32(out, size);
        u16(out, static_cast<uint32_t>(f.first.size())); u16(out, 0);
        out.insert(out.end(), f.first.begin(), f.first.end());
        out.insert(out.end(), f.second.begin(), f.second.end());
        u32(central, 0x02014b50); u16(central, 20); u16(central, 20); u16(central, 0); u16(central, 0); u16(central, 0); u16(central, 0x21); u32(central, crc);
        u32(central, size); u32(central, size); u16(central, static_cast<uint32_t>(f.first.size())); u16(central, 0); u16(central, 0); u16(central, 0); u16(central, 0);
        u32(central, 0); u32(central, off);
        central.insert(central.end(), f.first.begin(), f.first.end());
    }
    const uint32_t cd_off = static_cast<uint32_t>(out.size());
    out.insert(out.end(), central.begin(), central.end());
    u32(out, 0x06054b50); u16(out, 0); u16(out, 0); u16(out, static_cast<uint32_t>(files.size())); u16(out, static_cast<uint32_t>(files.size()));
    u32(out, static_cast<uint32_t>(central.size())); u32(out, cd_off); u16(out, 0);
    return out;
}

static std::vector<uint8_t> repeat_bytes(const std::string& s, int times) {
    std::string out;
    for (int i = 0; i < times; ++i) out += s;
    return bytes_of(out);
}

static const ZipEntry* find_entry(const std::vector<ZipEntry>& es, const std::string& name) {
    for (const auto& e : es) {
        if (e.name == name) return &e;
    }
    return nullptr;
}

static void test_zip_extract() {
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    const auto zip = read_bytes(data / "sample.zip");
    std::vector<ZipEntry> es;
    std::string err;
    CHECK(zip_list(zip, es, err));
    CHECK(es.size() == 11);

    struct Want {
        const char* name;
        std::vector<uint8_t> bytes;
    };
    const Want wants[] = {
        {"hello.txt", bytes_of("Hello, zip!\n")},
        {"big_text.txt", test_text_block(3000)},
        {"random.bin", random_bytes(40000, 5)},
        {"stored.txt", repeat_bytes("stored, not deflated\n", 50)},
        {"empty.txt", {}},
        {"dir/nested.txt", repeat_bytes("nested\n", 100)},
        {"fast.bin", [] {
             auto v = test_text_block(500);
             const auto r = random_bytes(3000, 8);
             v.insert(v.end(), r.begin(), r.end());
             return v;
         }()},
    };
    for (const auto& w : wants) {
        const ZipEntry* e = find_entry(es, w.name);
        std::vector<uint8_t> got;
        std::string e2;
        CHECK(e != nullptr);
        if (!e) continue;
        const bool ok = zip_read(zip, *e, got, 1 << 20, e2);
        if (!ok) std::printf("    %s: %s\n", w.name, e2.c_str());
        CHECK(ok && got == w.bytes);
    }
    const ZipEntry* big = find_entry(es, "big_text.txt");
    CHECK(big && big->method == 8 && big->compressed_size < big->size / 4);      // really compressed (dynamic Huffman)
    CHECK(find_entry(es, "stored.txt")->method == 0);                             // really stored
    CHECK(find_entry(es, "dir/") && find_entry(es, "dir/")->is_dir);

    // Too large for the cap, and a wrong size claim.
    std::vector<uint8_t> out;
    CHECK(!zip_read(zip, *big, out, 1000, err) && err.find("too large") != std::string::npos);

    // A damaged copy is caught by the checksum; garbage and truncated files are refused politely.
    {
        const auto bad = read_bytes(data / "damaged.zip");
        std::vector<ZipEntry> bes;
        CHECK(zip_list(bad, bes, err));
        const ZipEntry* r = find_entry(bes, "random.bin");
        CHECK(r && !zip_read(bad, *r, out, 1 << 20, err) && err.find("checksum") != std::string::npos);
        CHECK(zip_read(bad, *find_entry(bes, "hello.txt"), out, 1 << 20, err));  // the other entries are fine
    }
    CHECK(!zip_list(bytes_of("not a zip at all, just some text that is long enough"), es, err));
    CHECK(!zip_list(std::vector<uint8_t>(zip.begin(), zip.begin() + 1000), es, err));
    CHECK(!zip_list({}, es, err));

    // Unsafe names are recognised; ordinary ones are normalised.
    CHECK(zip_safe_name("../escape.txt").empty() && zip_safe_name("a/../../b").empty() && zip_safe_name("/abs.txt").empty() &&
          zip_safe_name("C:/drive.txt").empty() && zip_safe_name("").empty() && zip_safe_name("a/b?.txt").empty());
    CHECK(zip_safe_name("back\\slash.txt") == "back/slash.txt" && zip_safe_name("dir//x/./y.dll") == "dir/x/y.dll" &&
          zip_safe_name("reframework/autorun/a.lua") == "reframework/autorun/a.lua");
    CHECK(zip_name_is("Some/Folder/DINPUT8.DLL", "dinput8.dll") && !zip_name_is("dinput8.dll.bak", "dinput8.dll") &&
          !zip_name_is("../dinput8.dll", "dinput8.dll"));

    // Raw inflate edge cases: an empty stream, a truncated one, and an output cap.
    const uint8_t fixed_empty[] = {0x03, 0x00};  // final fixed block with only the end code
    std::vector<uint8_t> ie;
    CHECK(inflate_raw(fixed_empty, 2, ie, 10, err) && ie.empty());
    CHECK(!inflate_raw(fixed_empty, 1, ie, 10, err));
    const uint8_t stored_abc[] = {0x01, 0x03, 0x00, 0xFC, 0xFF, 'a', 'b', 'c'};
    ie.clear();
    CHECK(inflate_raw(stored_abc, sizeof(stored_abc), ie, 10, err) && ie == bytes_of("abc"));
    ie.clear();
    CHECK(!inflate_raw(stored_abc, sizeof(stored_abc), ie, 2, err));  // larger than allowed
}

// A fake network: url -> body, with a list of what was asked for.
struct FakeHttp : HttpClient {
    std::map<std::string, std::vector<uint8_t>> pages;
    std::vector<std::string> asked;
    bool get(const std::string& url, std::vector<uint8_t>& body, std::string& err, const Progress& progress) override {
        asked.push_back(url);
        const auto it = pages.find(url);
        if (it == pages.end()) {
            err = "HTTP 404 (not found)";
            return false;
        }
        body = it->second;
        if (progress) progress(body.size(), body.size());
        return true;
    }
};

static const char* kReleasesJson = R"([
 {"tag_name":"beta6","name":"v0.6","draft":false,"prerelease":true,"html_url":"https://github.com/kingkiller1195/re7mp/releases/tag/beta6","body":"Playtest build",
  "assets":[{"name":"re7mp.exe","size":120000,"browser_download_url":"https://github.com/kingkiller1195/re7mp/releases/download/beta6/re7mp.exe"}]},
 {"tag_name":"beta7","name":"v0.7","draft":true,"prerelease":false,"html_url":"x","body":"unpublished draft","assets":[]},
 {"tag_name":"beta5","name":"v0.5","draft":false,"prerelease":false,"html_url":"https://github.com/kingkiller1195/re7mp/releases/tag/beta5","body":"This has the new Item sync beta",
  "assets":[{"name":"re7mp.zip","size":90396,"browser_download_url":"https://github.com/kingkiller1195/re7mp/releases/download/beta5/re7mp.zip"}]},
 {"tag_name":"Beta","name":"v0.1","draft":false,"prerelease":false,"html_url":"y","body":"Unstable","assets":[]},
 {"tag_name":"mystery","name":"no version here","draft":false,"prerelease":false,"html_url":"z","body":"","assets":[]}
])";

static void test_update_check() {
    // Versions are compared as numbers; tags like "beta5" are not versions, the title is.
    CHECK(compare_versions("0.10", "0.9") > 0 && compare_versions("0.9", "0.10") < 0 && compare_versions("0.6", "0.6.0") == 0 &&
          compare_versions("1.0", "0.99") > 0 && compare_versions("0.6", "0.6") == 0 && compare_versions("2", "10") < 0);
    CHECK(release_version("v0.5", "beta5") == "0.5" && release_version("Beta", "Beta").empty() &&
          release_version("", "v0.6") == "0.6" && release_version("Version 0.7 beta", "x") == "0.7" &&
          release_version("", "beta5").empty() && release_version("Release 12", "").empty() &&
          release_version("v2", "") == "2" && release_version("", "0.6.1-rc1") == "0.6.1" && release_version("x", "0.6x").empty());

    // Picking from the release list: drafts never, pre-releases only on request, newest version wins (not newest position).
    ReleaseInfo r;
    std::string err;
    CHECK(pick_release(kReleasesJson, false, r, err) && r.version == "0.5" && r.tag == "beta5" && r.assets.size() == 1 &&
          r.assets[0].name == "re7mp.zip" && r.notes.find("Item sync") != std::string::npos);
    CHECK(pick_release(kReleasesJson, true, r, err) && r.version == "0.6" && r.prerelease && r.assets[0].name == "re7mp.exe");
    CHECK(pick_release(R"({"tag_name":"beta5","name":"v0.5","assets":[]})", false, r, err) && r.version == "0.5");  // "latest" returns one object
    CHECK(!pick_release(R"({"message":"Not Found"})", false, r, err) && err.find("Not Found") != std::string::npos);
    CHECK(!pick_release(R"({"message":"API rate limit exceeded for 1.2.3.4."})", false, r, err) && err.find("rate limit") != std::string::npos);
    CHECK(!pick_release("[]", false, r, err) && !pick_release("this is not json", false, r, err));

    // Only github links are followed.
    CHECK(url_is_github("https://github.com/a/b/releases/download/x/re7mp.exe") &&
          url_is_github("https://objects.githubusercontent.com/github-production-release-asset/abc") &&
          url_is_github("https://api.github.com/repos/a/b") && url_is_github("https://release-assets.githubusercontent.com/x?y=1"));
    CHECK(!url_is_github("http://github.com/x") && !url_is_github("https://evilgithub.com/x") && !url_is_github("https://github.com.evil.io/x") &&
          !url_is_github("https://github.com@evil.io/x") && !url_is_github("https://evil.io/github.com") && !url_is_github("ftp://github.com/x") &&
          !url_is_github("https://githubusercontent.com.evil.io/x"));

    // Which file of a release is the program.
    ReleaseInfo a;
    ReleaseAsset ch;
    a.assets = {{"notes.txt", "u1", 1}, {"re7mp-windows.zip", "u2", 1}, {"RE7MP.EXE", "u3", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::Exe && ch.url == "u3");                 // an exe beats a zip
    a.assets = {{"source.zip", "u1", 1}, {"re7mp_v0.7.exe", "u2", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::Exe && ch.url == "u2");
    a.assets = {{"re7mp-src.zip", "u1", 1}, {"re7mp.zip", "u2", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::Zip && ch.url == "u2");
    a.assets = {{"notes.txt", "u1", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::None);
    // (12.31, 29 Nov) The program is "Molded Together Launcher.exe" now. GitHub writes the spaces of an uploaded name as dots; the old name still counts (a release may
    // carry both for a while, so a player on an older re7mp.exe can still update).
    a.assets = {{"notes.txt", "u1", 1}, {"Molded.Together.Launcher.exe", "u2", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::Exe && ch.url == "u2");
    a.assets = {{"Molded Together Launcher.exe", "u1", 1}, {"re7mp-src.zip", "u2", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::Exe && ch.url == "u1");
    a.assets = {{"Molded-Together-Launcher.zip", "u1", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::Zip);
    a.assets = {{"Molded.Together.Launcher.Setup.exe", "u1", 1}};
    CHECK(choose_asset(a, ch) == AssetKind::None);  // only the program itself, not some other file with a similar name

    // The whole check, against a fake GitHub.
    FakeHttp http;
    http.pages[kReleasesApiLatest] = bytes_of(R"({"tag_name":"beta5","name":"v0.5","assets":[]})");
    http.pages[kReleasesApiList] = bytes_of(kReleasesJson);
    auto c = check_for_update(http, "0.4", false);
    CHECK(c.state == UpdateCheck::State::Available && c.release.version == "0.5" && c.message.find("0.5") != std::string::npos);
    c = check_for_update(http, "0.5", false);
    CHECK(c.state == UpdateCheck::State::UpToDate);
    c = check_for_update(http, "0.6", false);  // a newer internal build than the newest release: nothing to offer
    CHECK(c.state == UpdateCheck::State::UpToDate);
    c = check_for_update(http, "0.5", true);   // a playtester who opted in sees the pre-release
    CHECK(c.state == UpdateCheck::State::Available && c.release.version == "0.6" && http.asked.back() == kReleasesApiList);
    http.pages.clear();
    c = check_for_update(http, "0.5", false);
    CHECK(c.state == UpdateCheck::State::Failed && c.message.find("Could not check") != std::string::npos);
    http.pages[kReleasesApiLatest] = bytes_of("<html>captive portal</html>");
    CHECK(check_for_update(http, "0.5", false).state == UpdateCheck::State::Failed);
}

static void test_fetch_and_swap(const fs::path& tmp) {
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    FakeHttp http;
    const std::string base = "https://github.com/kingkiller1195/re7mp/releases/download/beta6/";
    ReleaseInfo r;
    std::vector<uint8_t> exe;
    std::string err;

    // A plain exe asset.
    const auto the_exe = test_fake_exe(120000, 41);
    http.pages[base + "re7mp.exe"] = the_exe;
    r.assets = {{"re7mp.exe", base + "re7mp.exe", the_exe.size()}};
    CHECK(fetch_new_exe(http, r, exe, err, nullptr) && exe == the_exe);

    // A zip with re7mp.exe inside a folder.
    http.pages[base + "re7mp.zip"] = read_bytes(data / "release.zip");
    r.assets = {{"re7mp.zip", base + "re7mp.zip", 1}};
    CHECK(fetch_new_exe(http, r, exe, err, nullptr) && exe == test_fake_exe(90000, 31));

    // (12.31, 29 Nov) A zip whose program has the new name, inside a folder (what a release of Molded Together Launcher would carry).
    http.pages[base + "launcher.zip"] = make_stored_zip({{"notes.txt", "hello"}, {"Molded Together Launcher/Molded Together Launcher.exe", std::string(the_exe.begin(), the_exe.end())}});
    r.assets = {{"launcher.zip", base + "launcher.zip", 1}};
    CHECK(fetch_new_exe(http, r, exe, err, nullptr) && exe == the_exe);

    // Things that must be refused.
    http.pages[base + "no.zip"] = read_bytes(data / "release_noexe.zip");
    r.assets = {{"no.zip", base + "no.zip", 1}};
    CHECK(!fetch_new_exe(http, r, exe, err, nullptr) && err.find("does not contain the launcher program") != std::string::npos);
    http.pages[base + "bad.exe"] = bytes_of(std::string(200000, 'x'));
    r.assets = {{"re7mp.exe", base + "bad.exe", 1}};
    CHECK(!fetch_new_exe(http, r, exe, err, nullptr) && err.find("Windows program") != std::string::npos && exe.empty());
    http.pages["https://evil.example/re7mp.exe"] = the_exe;
    r.assets = {{"re7mp.exe", "https://evil.example/re7mp.exe", 1}};
    CHECK(!fetch_new_exe(http, r, exe, err, nullptr) && err.find("not on github.com") != std::string::npos);
    r.assets = {{"notes.txt", base + "notes.txt", 1}};
    CHECK(!fetch_new_exe(http, r, exe, err, nullptr) && err.find("no launcher program") != std::string::npos);
    r.assets = {{"re7mp.exe", base + "missing.exe", 1}};
    CHECK(!fetch_new_exe(http, r, exe, err, nullptr) && err.find("404") != std::string::npos);

    // Swapping the program: the old one is kept as .old, a second update replaces that, a failure leaves things as they were.
    const fs::path dir = tmp / "swap";
    fs::create_directories(dir);
    const fs::path cur = dir / "re7mp.exe";
    write_bytes(cur, test_fake_exe(70000, 1));
    CHECK(swap_in_new_exe(cur, test_fake_exe(70000, 2), err));
    CHECK(read_bytes(cur) == test_fake_exe(70000, 2) && read_bytes(dir / "re7mp.exe.old") == test_fake_exe(70000, 1) && !fs::exists(dir / "re7mp.exe.new"));
    CHECK(swap_in_new_exe(cur, test_fake_exe(70000, 3), err));
    CHECK(read_bytes(cur) == test_fake_exe(70000, 3) && read_bytes(dir / "re7mp.exe.old") == test_fake_exe(70000, 2));
    cleanup_old_exe(cur);
    CHECK(fs::exists(cur) && !fs::exists(dir / "re7mp.exe.old"));
    CHECK(!swap_in_new_exe(dir / "nothere" / "re7mp.exe", test_fake_exe(70000, 4), err) && !fs::exists(dir / "nothere"));
    fs::remove(cur);
    CHECK(!swap_in_new_exe(cur, test_fake_exe(70000, 5), err) && !fs::exists(cur) && !fs::exists(dir / "re7mp.exe.new"));  // no program to move aside
    // (13.135) the new one is gone at the last moment and ".old" is a program of the update before: the one that ran a moment ago (.old1) comes back, not that
    write_bytes(dir / "re7mp.exe.old", test_fake_exe(70000, 6));
    write_bytes(dir / "re7mp.exe.old1", test_fake_exe(70000, 7));
    CHECK(!put_new_exe_in_place(dir / "re7mp.exe.new", cur, dir / "re7mp.exe.old1", err) && read_bytes(cur) == test_fake_exe(70000, 7));
    // (13.135) GitHub's checksum: the right file, a file cut short, and a list without one
    ReleaseAsset whole{"re7mp.exe", base + "re7mp.exe", 3, sha256_hex(reinterpret_cast<const uint8_t*>("abc"), 3)};
    CHECK(whole.sha256 == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(asset_is_whole(whole, {'a', 'b', 'c'}, err) && !asset_is_whole(whole, {'a', 'b'}, err) && err.find("did not arrive whole") != std::string::npos);
    whole.sha256.clear();
    CHECK(asset_is_whole(whole, {'a'}, err));
    std::vector<ReleaseInfo> listed;
    CHECK(parse_release_list(R"([{"tag_name":"v1","name":"v1","assets":[{"name":"re7mp.exe","browser_download_url":"u","size":3,"digest":"sha256:BA7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},{"name":"b","browser_download_url":"u","digest":null}]}])", listed, err) &&
          listed.size() == 1 && listed[0].assets[0].sha256.compare(0, 8, "ba7816bf") == 0 && listed[0].assets[1].sha256.empty());
}

// ---- (12.53, 4 Dec) REFramework NIGHTLY: the newest nightly with a REFramework.zip, its address, and "any nightly we installed is ready" ------------------------
// ---- (12.54) the developer probe: installed only by its button, refreshed by "Install / update mod" when it is there, removed by its button --------------------
static void test_probe_install(const fs::path& tmp) {
    const fs::path game = tmp / "probe_game";
    fs::create_directories(game);
    write_text(game / "re7.exe", "pretend game");
    std::vector<std::string> lines;
    const std::string probe1 = "-- re7mp_probe.lua (one)\nprint(1)\n", probe2 = "-- re7mp_probe.lua (two)\nprint(2)\n";
    CHECK(!probe_installed(game));
    CHECK(!install_probe(game, "", lines) && !probe_installed(game));                       // nothing carried: nothing written
    CHECK(!install_probe(game, "print('not the probe')", lines) && !probe_installed(game));  // not the probe script: refused
    CHECK(install_probe(game, probe1, lines) && probe_installed(game) && read_text(probe_path(game)) == probe1);
    CHECK(probe_path(game) == game / "reframework" / "autorun" / "re7mp_probe.lua");
    CHECK(!fs::exists(game / "reframework" / "autorun" / "re7mp_probe.lua.re7mp-new"));
    // "Install / update mod" refreshes it, and never adds it to a folder that does not have it
    ModFiles files;
    files.lua = "-- BUILD = \"12.54\"\nprint('x')\n";
    files.probe = probe2;
    InstallOptions opt;
    opt.prompt_refw = false;
    opt.install_models = false;
    InstallReport rep = install_mod(*std::make_unique<FakeHttp>(), game, files, opt);
    CHECK(rep.ok && read_text(probe_path(game)) == probe2);
    const fs::path game2 = tmp / "probe_game2";
    fs::create_directories(game2);
    write_text(game2 / "re7.exe", "pretend game");
    rep = install_mod(*std::make_unique<FakeHttp>(), game2, files, opt);
    CHECK(rep.ok && !probe_installed(game2));
    // removed by its button; removing twice is fine
    CHECK(remove_probe(game, lines) && !probe_installed(game));
    CHECK(remove_probe(game, lines) && !lines.empty() && lines.back().find("not installed") != std::string::npos);
    CHECK(!install_probe(tmp / "no_such_game", probe1, lines));
    // (12.157) Ethan's friend: the same rules, in a subfolder REFramework does not run by itself
    const std::string f1 = "-- re7mp-addon: friend\nreturn 1\n", f2 = "-- re7mp-addon: friend\nreturn 2\n";
    CHECK(!install_friend(game, "return 0", lines) && !friend_installed(game));  // not the add-on: refused
    CHECK(install_friend(game, f1, lines) && friend_up_to_date(game, f1) && !friend_up_to_date(game, f2));
    CHECK(friend_path(game) == game / "reframework" / "autorun" / "re7mp" / "friend.lua");
    files.friend_lua = f2;
    rep = install_mod(*std::make_unique<FakeHttp>(), game, files, opt);
    CHECK(rep.ok && friend_up_to_date(game, f2));  // refreshed when it is there
    rep = install_mod(*std::make_unique<FakeHttp>(), game2, files, opt);
    CHECK(rep.ok && !friend_installed(game2));  // never added
    CHECK(remove_friend(game, lines) && !friend_installed(game) && remove_friend(game, lines));
    // (13.36) the VR add-on: the friend's rules, and the VR support box (vr_wanted) puts a missing one in
    const std::string v1 = "-- re7mp-addon: vr\nreturn 1\n", v2 = "-- re7mp-addon: vr\nreturn 2\n";
    CHECK(!install_vr(game, f1, lines) && !vr_installed(game));  // the friend's file is not the VR add-on: refused
    CHECK(install_vr(game, v1, lines) && vr_up_to_date(game, v1) && !vr_up_to_date(game, v2));
    CHECK(vr_path(game) == game / "reframework" / "autorun" / "re7mp" / "vr.lua");
    files.vr_lua = v2;
    rep = install_mod(*std::make_unique<FakeHttp>(), game, files, opt);
    CHECK(rep.ok && vr_up_to_date(game, v2));  // refreshed when it is there
    rep = install_mod(*std::make_unique<FakeHttp>(), game2, files, opt);
    CHECK(rep.ok && !vr_installed(game2));  // the box is not ticked: never added
    files.vr_wanted = true;
    rep = install_mod(*std::make_unique<FakeHttp>(), game2, files, opt);
    CHECK(rep.ok && vr_up_to_date(game2, v2));  // the box is ticked: put in
    CHECK(remove_vr(game, lines) && !vr_installed(game) && remove_vr(game, lines) && remove_vr(game2, lines) && !vr_installed(game2));
}

static void test_reframework_nightly(const fs::path& tmp) {
    const char* list = R"([
      {"tag_name":"nightly-01395-aaaa","name":"REF Nightly 01395","prerelease":false,"assets":[{"name":"csharp-api.zip","browser_download_url":"https://x/csharp-api.zip","size":10}]},
      {"tag_name":"nightly-01394-ec6c81fd","name":"REF Nightly 01394","prerelease":false,"assets":[{"name":"csharp-api.zip","browser_download_url":"https://x/c.zip","size":10},
        {"name":"REFramework.zip","browser_download_url":"https://x/REFramework.zip","size":20}]},
      {"tag_name":"nightly-01393-bbbb","name":"REF Nightly 01393","prerelease":false,"assets":[{"name":"REFramework.zip","browser_download_url":"https://x/r.zip","size":20}]}
    ])";
    CHECK(pick_reframework_nightly(list) == "nightly-01394-ec6c81fd");  // the newest one that HAS the zip (01395 is still uploading, say)
    CHECK(pick_reframework_nightly("[]").empty() && pick_reframework_nightly("not json").empty());
    CHECK(pick_reframework_nightly(R"([{"tag_name":"v1.5.9.1","name":"x","assets":[{"name":"REFramework.zip","browser_download_url":"u","size":1}]}])").empty());  // not a nightly tag
    CHECK(reframework_url("nightly-01394-ec6c81fd") == "https://github.com/praydog/REFramework-nightly/releases/download/nightly-01394-ec6c81fd/REFramework.zip");
    CHECK(reframework_url(kReframeworkTag) == std::string("https://github.com/praydog/REFramework/releases/download/") + kReframeworkTag + "/RE7.zip");  // stable unchanged
    FakeHttp http;
    std::string err;
    CHECK(newest_reframework_nightly(http, err).empty() && !err.empty());  // GitHub unreachable: "" and why
    http.pages[kReframeworkNightlyApi] = std::vector<uint8_t>(list, list + std::strlen(list));
    CHECK(newest_reframework_nightly(http, err) == "nightly-01394-ec6c81fd");

    // install_mod with refw_nightly: the nightly is downloaded and installed; a newer nightly later is "ready" with a note, not a question
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    http.pages[reframework_url("nightly-01394-ec6c81fd")] = read_bytes(data / "refw.zip");
    const fs::path game = tmp / "refw_nightly_game";
    fs::create_directories(game);
    write_text(game / "re7.exe", "pretend game");
    ModFiles files;
    files.lua = "-- BUILD = \"12.53\"\nprint('x')\n";
    InstallOptions opt;
    opt.refw_nightly = true;
    int asked = 0;
    opt.ask = [&asked](const std::string&, const std::string&) { ++asked; return true; };
    opt.install_models = false;
    InstallReport rep = install_mod(http, game, files, opt);
    CHECK(rep.ok && rep.refw_ready && rep.refw_installed_now && asked == 1);
    CHECK(reframework_state(game).kind == RefwState::Kind::InstalledByUs && reframework_state(game).tag == "nightly-01394-ec6c81fd");
    CHECK(check_reframework(game, "nightly-01394-ec6c81fd").verdict == RefwVerdict::Correct);
    const RefwCheck newer = check_reframework(game, "nightly-01399-cccc");
    CHECK(newer.verdict == RefwVerdict::Correct && newer.text.find("a newer nightly is out (nightly-01399-cccc)") != std::string::npos);
    CHECK(check_reframework(game, kReframeworkTag).verdict == RefwVerdict::Correct);  // GitHub not reachable later: the nightly we put in still counts
    asked = 0;
    rep = install_mod(http, game, files, opt);
    CHECK(rep.refw_ready && !rep.refw_installed_now && asked == 0);  // nothing asked the second time
    // the stable one installed by us earlier: the nightly is offered in its place
    const fs::path game2 = tmp / "refw_nightly_game2";
    fs::create_directories(game2);
    write_text(game2 / "re7.exe", "pretend game");
    http.pages[reframework_url(kReframeworkTag)] = read_bytes(data / "refw.zip");
    std::string msg;
    CHECK(install_reframework(http, game2, kReframeworkTag, false, false, msg, nullptr));
    const RefwCheck old = check_reframework(game2, "nightly-01394-ec6c81fd");
    CHECK(old.verdict == RefwVerdict::OtherVersion && old.found == kReframeworkTag);
    // refw_nightly with GitHub unreachable: the stable tag, and the log says why
    FakeHttp off;
    off.pages[reframework_url(kReframeworkTag)] = read_bytes(data / "refw.zip");
    const fs::path game3 = tmp / "refw_nightly_game3";
    fs::create_directories(game3);
    write_text(game3 / "re7.exe", "pretend game");
    asked = 0;
    rep = install_mod(off, game3, files, opt);
    bool said = false;
    for (const auto& l : rep.lines) if (l.find("Could not ask GitHub for the newest REFramework nightly") != std::string::npos) said = true;
    CHECK(rep.refw_ready && said && reframework_state(game3).tag == kReframeworkTag);
}

static void test_reframework_install(const fs::path& tmp) {
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    const std::string url = reframework_url(kReframeworkTag);
    CHECK(url == std::string("https://github.com/praydog/REFramework/releases/download/") + kReframeworkTag + "/RE7.zip");
    FakeHttp http;
    http.pages[url] = read_bytes(data / "refw.zip");
    std::string msg;

    // A clean game folder: everything in the zip lands where it belongs, and nothing escapes the folder.
    const fs::path game = tmp / "refw_game";
    fs::create_directories(game);
    write_text(game / "re7.exe", "pretend game");
    CHECK(reframework_state(game).kind == RefwState::Kind::Missing);
    CHECK(install_reframework(http, game, kReframeworkTag, false, false, msg, nullptr));
    std::printf("  refw: %s\n", msg.c_str());
    CHECK(read_bytes(game / "dinput8.dll") == test_fake_exe(80000, 21) && read_bytes(game / "openvr_api.dll") == test_fake_exe(70000, 22));
    CHECK(fs::exists(game / "reframework" / "autorun" / "example.lua") && fs::exists(game / "reframework" / "data" / "readme.txt"));
    CHECK(!fs::exists(tmp / "outside.dll") && !fs::exists(tmp.parent_path() / "outside.dll") && msg.find("unsafe") != std::string::npos);
    CHECK(reframework_state(game).kind == RefwState::Kind::InstalledByUs && reframework_state(game).tag == kReframeworkTag);
    CHECK(msg.find("Installed REFramework") != std::string::npos && msg.find("3 files") == std::string::npos);

    // Doing it again changes nothing and says so; a script of yours in the reframework folder is never overwritten.
    write_text(game / "reframework" / "autorun" / "example.lua", "-- my own version\n");
    write_text(game / "reframework" / "autorun" / "re7mp.lua", "-- the mod's script\n");
    CHECK(install_reframework(http, game, kReframeworkTag, true, false, msg, nullptr));
    CHECK(msg.find("already installed and up to date") != std::string::npos || msg.find("left as they are") != std::string::npos);
    CHECK(read_bytes(game / "reframework" / "autorun" / "example.lua") == bytes_of("-- my own version\n"));
    CHECK(fs::exists(game / "reframework" / "autorun" / "re7mp.lua") && !fs::exists(game / "dinput8.dll.bak"));

    // Someone else's dinput8.dll: left alone unless you say replace, then kept as a backup.
    const fs::path game2 = tmp / "refw_game2";
    fs::create_directories(game2);
    write_bytes(game2 / "dinput8.dll", test_fake_exe(60000, 99));
    CHECK(reframework_state(game2).kind == RefwState::Kind::InstalledOther);
    http.asked.clear();
    CHECK(!install_reframework(http, game2, kReframeworkTag, false, false, msg, nullptr) && http.asked.empty());  // not even downloaded
    CHECK(read_bytes(game2 / "dinput8.dll") == test_fake_exe(60000, 99) && !fs::exists(game2 / "openvr_api.dll"));
    CHECK(install_reframework(http, game2, kReframeworkTag, true, false, msg, nullptr));
    CHECK(read_bytes(game2 / "dinput8.dll") == test_fake_exe(80000, 21) && read_bytes(game2 / "dinput8.dll.bak") == test_fake_exe(60000, 99));
    CHECK(msg.find("dinput8.dll.bak") != std::string::npos && reframework_state(game2).kind == RefwState::Kind::InstalledByUs);
    // A later manual change makes it "someone else's" again.
    write_bytes(game2 / "dinput8.dll", test_fake_exe(80001, 5));
    CHECK(reframework_state(game2).kind == RefwState::Kind::InstalledOther);

    // dll-only mode.
    const fs::path game3 = tmp / "refw_game3";
    fs::create_directories(game3);
    CHECK(install_reframework(http, game3, kReframeworkTag, false, true, msg, nullptr));
    CHECK(fs::exists(game3 / "dinput8.dll") && !fs::exists(game3 / "openvr_api.dll") && !fs::exists(game3 / "reframework" / "data" / "readme.txt"));
    CHECK(fs::is_directory(game3 / "reframework" / "autorun"));  // the script still has its folder

    // Failures change nothing: no download, a zip without the loader, a damaged download, a missing game folder.
    const fs::path game4 = tmp / "refw_game4";
    fs::create_directories(game4);
    http.pages.clear();
    CHECK(!install_reframework(http, game4, kReframeworkTag, false, false, msg, nullptr) && msg.find("Could not download") != std::string::npos);
    http.pages[url] = read_bytes(data / "refw_noloader.zip");
    CHECK(!install_reframework(http, game4, kReframeworkTag, false, false, msg, nullptr) && msg.find("dinput8.dll") != std::string::npos);
    http.pages[url] = read_bytes(data / "damaged.zip");
    CHECK(!install_reframework(http, game4, kReframeworkTag, false, false, msg, nullptr));
    http.pages[url] = bytes_of("<html>not a zip</html> and long enough to pass the size check");
    CHECK(!install_reframework(http, game4, kReframeworkTag, false, false, msg, nullptr));
    CHECK(fs::is_empty(game4));
    CHECK(!install_reframework(http, tmp / "no_such_folder", kReframeworkTag, false, false, msg, nullptr));
}

// 9.45: one install (REFramework check and prompt, script, data, models) and the updater bringing the script with the program
static ModFiles test_mod_files(const char* build, const char* defaults = "{\"format\":1,\"clips\":{}}") {
    ModFiles f;
    f.lua = std::string("local CFG = {\n    RELEASE = \"0.6\",\n    BUILD = \"") + build + "\",\n}\n";
    f.defaults = defaults;
    return f;
}

static void test_installer(const fs::path& tmp) {
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    FakeHttp http;
    http.pages[reframework_url(kReframeworkTag)] = read_bytes(data / "refw.zip");

    // The labels a script carries.
    CHECK(script_build("local CFG = {\n    BUILD = \"9.44\",\n}\n") == "9.44" && script_release("x\n    RELEASE = \"0.9\", -- y\n") == "0.9");
    CHECK(script_build("PREBUILD = \"1\"").empty() && script_build("-- nothing here").empty() && script_build("BUILD = \"unterminated").empty() &&
          script_build("BUILD = \"9.1\"\nBUILD = \"2\"") == "9.1" && script_build("CFG.BUILD = \"9.3\"").empty());

    // Checking REFramework: missing, ours at the tested version, ours at another version, someone else's.
    const fs::path g1 = tmp / "inst_a";
    fs::create_directories(g1);
    write_text(g1 / "re7.exe", "pretend game");
    CHECK(check_reframework(g1).verdict == RefwVerdict::Missing && check_reframework(g1).wanted == kReframeworkTag);

    // Yes: REFramework, the script and the data all land, in one call, and the question names the version.
    std::vector<std::string> asked;
    InstallOptions yes;
    yes.ask = [&](const std::string& title, const std::string& q) {
        asked.push_back(title + "|" + q);
        return true;
    };
    yes.install_models = false;
    InstallReport rep = install_mod(http, g1, test_mod_files("9.45"), yes);
    for (const auto& l : rep.lines) std::printf("  install: %s\n", l.c_str());
    CHECK(rep.ok && rep.refw_ready && rep.refw_installed_now && rep.lua_changed && rep.lua_after == "9.45" && rep.lua_before.empty());
    CHECK(asked.size() == 1 && asked[0].find(kReframeworkTag) != std::string::npos && asked[0].find("not installed") != std::string::npos);
    CHECK(fs::exists(g1 / "dinput8.dll") && check_reframework(g1).verdict == RefwVerdict::Correct);
    CHECK(read_bytes(g1 / "reframework" / "autorun" / "re7mp.lua") == bytes_of(test_mod_files("9.45").lua));
    CHECK(read_bytes(g1 / "reframework" / "data" / "re7mp" / "defaults.json") == bytes_of(test_mod_files("9.45").defaults));

    // Run again: nothing to ask, nothing downloaded, and it says the script is up to date.
    asked.clear();
    http.asked.clear();
    rep = install_mod(http, g1, test_mod_files("9.45"), yes);
    CHECK(rep.ok && rep.refw_ready && !rep.refw_installed_now && !rep.lua_changed && asked.empty() && http.asked.empty());
    CHECK(rep.lines.size() >= 2 && rep.lines[0].find("is installed") != std::string::npos);
    bool said_current = false;
    for (const auto& l : rep.lines) said_current = said_current || l.find("script is up to date (build 9.45)") != std::string::npos;
    CHECK(said_current);

    // A newer script replaces the old one and the log names both builds.
    rep = install_mod(http, g1, test_mod_files("9.46"), yes);
    bool said_move = false;
    for (const auto& l : rep.lines) said_move = said_move || l.find("build 9.45 -> 9.46") != std::string::npos;
    CHECK(rep.ok && rep.lua_changed && rep.lua_before == "9.45" && rep.lua_after == "9.46" && said_move);

    // Another version of ours: the question says so, and the old dll is kept.
    {
        const fs::path rec = g1 / "reframework" / "data" / "re7mp_reframework.json";
        std::string t = text_of_file(rec);
        const size_t i = t.find(kReframeworkTag);
        CHECK(i != std::string::npos);
        t.replace(i, std::string(kReframeworkTag).size(), "v1.5.8");
        write_text(rec, t);
        const RefwCheck c = check_reframework(g1);
        CHECK(c.verdict == RefwVerdict::OtherVersion && c.found == "v1.5.8");
        asked.clear();
        rep = install_mod(http, g1, test_mod_files("9.46"), yes);
        CHECK(asked.size() == 1 && asked[0].find("v1.5.8") != std::string::npos && asked[0].find(kReframeworkTag) != std::string::npos);
        CHECK(rep.refw_installed_now && check_reframework(g1).verdict == RefwVerdict::Correct);  // the same dll again: no backup needed
    }

    // No: nothing is downloaded or replaced, the script still goes in, and the log says the mod will not run yet.
    const fs::path g2 = tmp / "inst_b";
    fs::create_directories(g2);
    write_text(g2 / "re7.exe", "pretend game");
    InstallOptions no = yes;
    no.ask = [&](const std::string&, const std::string&) { return false; };
    http.asked.clear();
    rep = install_mod(http, g2, test_mod_files("9.45"), no);
    CHECK(rep.ok && !rep.refw_ready && !fs::exists(g2 / "dinput8.dll") && http.asked.empty() && fs::exists(g2 / "reframework" / "autorun" / "re7mp.lua"));
    bool said_wont_run = false;
    for (const auto& l : rep.lines) said_wont_run = said_wont_run || l.find("will not run until") != std::string::npos;
    CHECK(said_wont_run);

    // (13.97) VR Reloaded's own REFramework: nothing asked, nothing downloaded, its files untouched, the script goes in. Without its scripts the same dll is asked about.
    const fs::path gv = tmp / "inst_vrr";
    fs::create_directories(gv / "reframework" / "autorun");
    write_text(gv / "re7.exe", "pretend game");
    write_text(gv / "dinput8.dll", "their dll");
    write_text(gv / "reframework" / "autorun" / "re8_vr.lua", "their script");
    int vr_asked = 0;
    InstallOptions vo = yes;
    vo.ask = [&](const std::string&, const std::string&) { ++vr_asked; return false; };
    http.asked.clear();
    CHECK(!vr_reloaded_installed(gv) && install_mod(http, gv, test_mod_files("9.45"), vo).ok && vr_asked == 1);
    write_text(gv / "reframework" / "autorun" / "re7_vr_holster.lua", "x");
    write_text(gv / "reframework" / "autorun" / "re7_vr_reload.lua", "x");
    rep = install_mod(http, gv, test_mod_files("9.46"), vo);
    CHECK(vr_reloaded_installed(gv) && rep.ok && rep.refw_ready && vr_asked == 1 && http.asked.empty());
    CHECK(fs::file_size(gv / "dinput8.dll") == 9 && fs::file_size(gv / "reframework" / "autorun" / "re8_vr.lua") == 12 && !fs::exists(gv / "dinput8.dll.bak"));

    // No question to ask (the window's start-up, or no callback): the check is reported and nothing is downloaded.
    InstallOptions quiet;
    quiet.install_models = false;
    quiet.prompt_refw = false;
    quiet.ask = [&](const std::string&, const std::string&) {
        CHECK(false);  // must not be asked
        return true;
    };
    rep = install_mod(http, g2, test_mod_files("9.45"), quiet);
    CHECK(rep.ok && !rep.refw_ready && http.asked.empty());
    InstallOptions noask;
    noask.install_models = false;
    rep = install_mod(http, g2, test_mod_files("9.45"), noask);
    CHECK(rep.ok && !rep.refw_ready && http.asked.empty());

    // Someone else's dinput8.dll: the question says its version can't be checked; yes replaces it and keeps a backup.
    const fs::path g3 = tmp / "inst_c";
    fs::create_directories(g3);
    write_bytes(g3 / "dinput8.dll", test_fake_exe(60000, 99));
    CHECK(check_reframework(g3).verdict == RefwVerdict::Unknown);
    asked.clear();
    rep = install_mod(http, g3, test_mod_files("9.45"), yes);
    CHECK(asked.size() == 1 && asked[0].find("can't be checked") != std::string::npos && rep.refw_installed_now);
    CHECK(read_bytes(g3 / "dinput8.dll.bak") == test_fake_exe(60000, 99) && check_reframework(g3).verdict == RefwVerdict::Correct);
    // ... and no leaves it as it was.
    const fs::path g3b = tmp / "inst_c2";
    fs::create_directories(g3b);
    write_bytes(g3b / "dinput8.dll", test_fake_exe(60000, 99));
    rep = install_mod(http, g3b, test_mod_files("9.45"), no);
    CHECK(rep.ok && !rep.refw_ready && read_bytes(g3b / "dinput8.dll") == test_fake_exe(60000, 99) && !fs::exists(g3b / "dinput8.dll.bak"));

    // A download that fails: the script is still installed and the log says REFramework is not.
    {
        FakeHttp offline;
        const fs::path g4 = tmp / "inst_d";
        fs::create_directories(g4);
        rep = install_mod(offline, g4, test_mod_files("9.45"), yes);
        bool said = false;
        for (const auto& l : rep.lines) said = said || l.find("REFramework was not installed") != std::string::npos;
        CHECK(rep.ok && !rep.refw_ready && said && fs::exists(g4 / "reframework" / "autorun" / "re7mp.lua"));
    }

    // Refusals: no script to install (nothing is downloaded for it), no such folder.
    ModFiles none;
    http.asked.clear();
    CHECK(!install_mod(http, g2, none, yes).ok && http.asked.empty());
    CHECK(!install_mod(http, tmp / "no_such_folder", test_mod_files("9.45"), yes).ok);

    // No built-in clips: said, not an error.
    {
        const fs::path g5 = tmp / "inst_e";
        fs::create_directories(g5);
        ModFiles f = test_mod_files("9.45", "");
        rep = install_mod(http, g5, f, quiet);
        bool said = false;
        for (const auto& l : rep.lines) said = said || l.find("no built-in clips") != std::string::npos;
        CHECK(rep.ok && said && !fs::exists(g5 / "reframework" / "data" / "re7mp" / "defaults.json"));
    }

    // Start-up refresh: nothing installed -> nothing happens; current -> silent; older -> brought up to date and said.
    {
        const fs::path g6 = tmp / "inst_f";
        fs::create_directories(g6);
        std::vector<std::string> lines;
        CHECK(!refresh_existing_install(g6, test_mod_files("9.45"), lines) && lines.empty() && !fs::exists(g6 / "reframework"));
        CHECK(refresh_existing_install(g1, test_mod_files("9.46"), lines) == false && lines.empty());  // already current
        CHECK(refresh_existing_install(g1, test_mod_files("9.47"), lines) && !lines.empty() && lines[0].find("build 9.46 -> 9.47") != std::string::npos);
        CHECK(!refresh_existing_install(g1, ModFiles{}, lines));
    }

    {   // (13.15) REFramework's log in a bug report: no Windows user name, the start and the end kept
        const std::string l = framework_log_for_report("a C:\\Users\\some one\\AppData\\x.log\r\nb c:/users/other/y \"C:\\Users\\third\" end");
        CHECK(l == "a C:\\Users\\(name)\\AppData\\x.log\r\nb c:/users/(name)/y \"C:\\Users\\(name)\" end");
        const std::string big = framework_log_for_report("START" + std::string(5000, 'x') + "END", 100, 200);
        CHECK(big.size() < 400 && big.rfind("START", 0) == 0 && big.substr(big.size() - 3) == "END" && big.find("left out by the launcher") != std::string::npos);
        CHECK(framework_log_for_report("").empty());
        // (13.197) too long: the chatter goes first, the story stays whole
        std::string chat = "the opening\n";
        for (int i = 0; i < 50; ++i) chat += "x small actions: I play something: sent\n";
        const std::string kept = framework_log_for_report(chat + "the boat\n", 100, 200);
        CHECK(kept.rfind("the opening\nthe boat\n", 0) == 0 && kept.find("I play something") == std::string::npos && kept.find("50 lines") != std::string::npos);
        CHECK(framework_log_for_report(chat).size() == chat.size());
        // (13.197) the files for the other launcher, zipped and unpacked again; what does not shrink, and nothing at all, too
        std::string noise, all, text;
        uint32_t x = 12345;
        for (int i = 0; i < 70000; ++i) { x = x * 1664525u + 1013904223u; noise.push_back(static_cast<char>(x >> 24)); }
        for (int i = 0; i < 256; ++i) all.append(static_cast<size_t>(i % 7 + 1), static_cast<char>(i));
        for (int i = 0; i < 20000; ++i) text += "[2027-01-02 00:" + std::to_string(i % 60) + "] line " + std::to_string(i * 7919) + " of the log\r\n";
        const std::vector<std::pair<std::string, std::string>> sent = {{"a.txt", text}, {"b.bin", noise}, {"none.txt", ""}, {"c", all}, {"d", std::string(100000, 'x')}, {"e", "q"}, {"other player/f.json", "{}"}};
        const std::string z = make_zip(sent);
        std::vector<std::pair<std::string, std::string>> got;
        std::string zerr;
        CHECK(z.size() < text.size() / 4 + noise.size() + 4000);
        CHECK(unpack_bug_zip(z, got, zerr) && got == sent);
        std::string hurt = z;
        hurt[500] = static_cast<char>(hurt[500] ^ 0x55);
        CHECK(!unpack_bug_zip(hurt, got, zerr) && got.empty() && !zerr.empty());
        std::string bid, bnote;
        CHECK(parse_bug_message(bug_message("1-2", kBugZipWord + std::string("it broke"), 900), bid, bnote) && take_zip_word(bnote) && bnote == "it broke" && !take_zip_word(bnote));
    }
    {   // (13.49) personal data out of the reports: they are posted on a public Discord. Every value here is made up.
        ReportCleaner c;
        c.me("Quill Bo");
        c.other("Zed\"9");
        c.someone("Quill");
        c.someone("Jack");  // the game's own word: stays
        c.account(12345678);
        c.secret("coop.example.net");
        std::vector<std::pair<std::string, std::string>> f = {
            {"launcher_log.txt",
             "Steam: signed in as Quill Bo (Steam ID 76561197972611406, app id 480)\r\nSteam: friend Tova-K (76561197999999999) picked.\r\nWatching c:/steam\\userdata\\12345678\\418370\\remote\r\n"
             "The other player's PC uses Steam account 87654321.\r\nlobby 109775241234567890 at 81.2.69.142:27015, me 127.0.0.1:7777, coop.example.net\r\nQuill and Quilling, mail a.b@example.org\r\n"
             "Found RE7: C:\\Users\\some one\\Games, /home/someone/x\r\nSteam: Orla P (76561197999999998) asked you to join them through Steam.\r\n"},
            {"debug.json",
             "{\"car\": {\"from\": \"WaitPlayer\"}, \"s\": {\"from\": \"Third One\", \"partner\": \"Old Pal\"}, \"tag\": \"with Old Pal, host\", \"partner_account\": 87654321, \"id\": 76561197972611406, \"n\": 418370, \"v\": \"REFramework v1.5.9.1\", "
             "\"p\": \"C:\\\\Users\\\\some one\\\\x\", \"line\": \"a\\nZed\\\"9 hit Jack at sm2163_CoinBox@52.2, Tova-K\"}"}};
        c.clean_files(f);
        const std::string all = f[0].second + f[1].second;
        for (const char* gone : {"Quill Bo", "Zed", "Tova", "Orla", "Old Pal", "Third One", "7656119", "12345678", "87654321", "109775", "81.2", "27015", "example", "some one", "someone"}) CHECK(all.find(gone) == std::string::npos);
        const auto has = [&](int i, const char* s) { return f[static_cast<size_t>(i)].second.find(s) != std::string::npos; };
        CHECK(has(0, "signed in as (this player) (Steam ID (Steam ID 1), app id 480)") && has(0, "userdata\\(Steam ID 1)\\418370\\remote") && has(0, "Quilling") && has(0, "127.0.0.1:7777") && has(0, "(e-mail)"));
        CHECK(has(0, "Users\\(name)\\Games, /home/(name)/x"));
        CHECK(has(1, "\"partner_account\": 2") || has(1, "\"partner_account\": 3"));  // still a number, and the same one as in the log
        CHECK(has(1, "\"from\": \"WaitPlayer\"") && has(1, "\"id\": 1,") && has(1, "\"n\": 418370") && has(1, "v1.5.9.1") && has(1, "C:\\\\Users\\\\(name)\\\\x") && has(1, "a\\n(the other player) hit Jack at sm2163_CoinBox@52.2"));
        ReportCleaner v;  // Resident Evil 8's log
        std::vector<std::pair<std::string, std::string>> r = {{"re2_framework_log.txt", "[CoopNet] steam self=76561197972611406 (Ana (x)) peers=steam:76561197999999999\r\nAna (x) is up\r\n"}};
        v.clean_files(r);
        CHECK(r[0].second == "[CoopNet] steam self=(Steam ID 1) ((name 1)) peers=steam:(Steam ID 2)\r\n(name 1) is up\r\n");
    }
    {   // (13.49, 13.98) the Resident Evil 8 report: the note, the log, coopnet_status.txt and the crash dump, as they are
        const fs::path g8 = tmp / "re8_bug";
        fs::create_directories(g8);
        std::string why;
        CHECK(re8_bug_files(fs::path(), "n", why).empty() && why.find("re8.exe") != std::string::npos);
        CHECK(re8_bug_files(g8, "n", why).empty() && why.find("re8.exe") != std::string::npos);  // a folder without the game
        std::ofstream(g8 / "re8.exe") << "x";
        CHECK(re8_bug_files(g8, "n", why).empty() && why.find("re2_framework_log.txt") != std::string::npos);  // no log yet
        std::ofstream(g8 / "re2_framework_log.txt", std::ios::binary) << "[info] at C:\\Users\\some one\\x\r\n[CoopNet] up\r\n";
        std::ofstream(g8 / "other.txt") << "not this one";
        const auto fl = re8_bug_files(g8, "it broke", why);
        CHECK(fl.size() == 2 && why.empty() && fl[0].first == "note.txt" && fl[0].second.rfind("it broke", 0) == 0 && fl[1].first == "re2_framework_log.txt" &&
              fl[1].second == "[info] at C:\\Users\\some one\\x\r\n[CoopNet] up\r\n");
        CHECK(fl[0].second.find("coopnet_status.txt: not there") != std::string::npos && fl[0].second.find("reframework_crash.dmp: none") != std::string::npos);
        fs::create_directories(g8 / "reframework" / "data");
        std::ofstream(g8 / "reframework" / "data" / "coopnet_status.txt", std::ios::binary) << "peer Ana 76561197999999999\r\n";
        const std::string dump("MDMP\0\x1a\r\n\xff", 9);
        std::ofstream(g8 / "reframework_crash.dmp", std::ios::binary).write(dump.data(), static_cast<std::streamsize>(dump.size()));
        const auto f4 = re8_bug_files(g8, "it broke", why);
        CHECK(f4.size() == 4 && f4[2].first == "coopnet_status.txt" && f4[2].second == "peer Ana 76561197999999999\r\n" && f4[3].first == "reframework_crash.dmp" && f4[3].second == dump);
        CHECK(f4[0].second.find("reframework_crash.dmp: 0 KB, written 0 minutes ago") != std::string::npos);
    }
    // (13.14) Is the mod in the folder this program's? (what the window asks when it opens, when a folder is picked and on Start)
    {
        CHECK(compare_builds("13.8", "13.13") < 0 && compare_builds("13.13", "13.13") == 0 && compare_builds("12.178", "13.1") < 0);
        CHECK(compare_builds("13.100", "13.999994") > 0 && compare_builds("13.999994", "13.100") < 0 && compare_builds("13.101", "13.100") > 0 && compare_builds("13.99", "13.991") < 0);  // (13.100)
        CHECK(compare_builds("13.998", "13.9991") < 0 && compare_builds("13.999993", "13.999994") < 0 && compare_builds("13.99", "13.100") < 0 && compare_builds("13.98", "13.991") < 0 && compare_builds("14.1", "13.999994") > 0);
        CHECK(compare_builds("12.31g", "12.31") > 0 && compare_builds("12.31g", "12.32") < 0 && compare_builds("", "13.1") < 0 && compare_builds("13", "13.1") < 0);
        const fs::path g7 = tmp / "inst_g";
        fs::create_directories(g7);
        std::vector<std::string> lines;
        ModFiles f = test_mod_files("13.13");
        CHECK(check_mod_files(g7, f).state == ModFilesState::Missing);
        CHECK(install_script_files(g7, f, lines));
        CHECK(check_mod_files(g7, f).state == ModFilesState::Current);
        const ModFilesCheck up = check_mod_files(g7, test_mod_files("13.14"));  // a new launcher, the old script
        CHECK(up.state == ModFilesState::Older && up.there == "13.13" && up.here == "13.14");
        CHECK(check_mod_files(g7, test_mod_files("13.8")).state == ModFilesState::Newer);
        CHECK(check_mod_files(g7, test_mod_files("13.13", "{\"format\":1}")).state == ModFilesState::Older);  // only the defaults differ
        ModFiles same = f;
        same.lua += "-- edited\n";  // the same build number, another text
        CHECK(check_mod_files(g7, same).state == ModFilesState::Older);
        write_text(g7 / "reframework" / "autorun" / "re7mp.lua", "");  // a write that was cut off
        CHECK(check_mod_files(g7, f).state == ModFilesState::Older);
        CHECK(install_script_files(g7, f, lines) && check_mod_files(g7, f).state == ModFilesState::Current);
        f.friend_lua = "-- re7mp-addon: friend 2";
        CHECK(check_mod_files(g7, f).state == ModFilesState::Current);  // not installed: nothing to update
        CHECK(install_friend(g7, "-- re7mp-addon: friend 1", lines) && check_mod_files(g7, f).state == ModFilesState::Older);
        CHECK(remove_friend(g7, lines) && check_mod_files(g7, f).state == ModFilesState::Current);
        f.vr_lua = "-- re7mp-addon: vr 2";
        CHECK(check_mod_files(g7, f).state == ModFilesState::Current);  // (13.36) not there and the box not ticked: nothing to do
        f.vr_wanted = true;
        CHECK(check_mod_files(g7, f).state == ModFilesState::Older);  // the box is ticked and the add-on is missing
        CHECK(install_vr(g7, f.vr_lua, lines) && check_mod_files(g7, f).state == ModFilesState::Current);
        f.vr_wanted = false;
        f.vr_lua = "-- re7mp-addon: vr 3";
        CHECK(check_mod_files(g7, f).state == ModFilesState::Older);  // there and out of date
    }
}

// (10.9) The invite line: Steam ID and / or a direct address in one short text.
static void test_invite() {
    Invite v;
    v.steam_id = 76561198719023810ULL;
    v.host = "192.168.1.20";
    v.port = 27015;
    v.protocol = kProtocolVersion;
    v.name = "Jonny A";
    const std::string line = make_invite(v);
    CHECK(line == "re7mp1;s=76561198719023810;a=192.168.1.20:27015;p=6;n=Jonny%20A");
    CHECK(line.size() <= kInviteMaxChars);
    Invite r;
    std::string why;
    CHECK(parse_invite(line, r, &why));
    CHECK(r.steam_id == v.steam_id && r.host == v.host && r.port == 27015 && r.protocol == 6 && r.name == "Jonny A");
    CHECK(r.has_steam() && r.has_direct());
    // Steam only, direct only
    Invite so;
    so.steam_id = v.steam_id;
    CHECK(make_invite(so) == "re7mp1;s=76561198719023810");
    Invite d;
    d.host = "fe80::1";
    d.port = 1;
    CHECK(make_invite(d) == "re7mp1;a=fe80::1:1");
    CHECK(parse_invite("  re7mp1;a=host.example.com:65535\r\n", r, &why) && r.host == "host.example.com" && r.port == 65535 && !r.has_steam());
    CHECK(parse_invite("re7mp1;a=fe80::1:1", r) && r.host == "fe80::1" && r.port == 1);  // the port is after the LAST colon
    // an unknown field is skipped (a newer build's line still reads); the order does not matter
    CHECK(parse_invite("re7mp1;x=1;n=Bob;future=yes;s=76561198719023810;", r) && r.steam_id == v.steam_id && r.name == "Bob");
    // nothing to connect to, out-of-range and damaged lines are refused (and say why)
    CHECK(make_invite(Invite()).empty());
    Invite bad = v;
    bad.steam_id = 12345;
    CHECK(make_invite(bad).empty());
    bad = v;
    bad.port = 70000;
    CHECK(make_invite(bad).empty());
    bad = v;
    bad.host = "bad host;x";
    CHECK(make_invite(bad).empty());
    const char* junk[] = {"", "   ", "hello", "re7mp2;s=76561198719023810", "re7mp1", "re7mp1;n=Bob", "re7mp1;s=abc", "re7mp1;s=12345",
                          "re7mp1;s=76561198719023810123456", "re7mp1;a=host", "re7mp1;a=:27015", "re7mp1;a=host:0", "re7mp1;a=host:65536",
                          "re7mp1;a=ho st:27015", "re7mp1;a=host:27015;p=abc", "re7mp1;s=76561198719023810;n=%ZZ", "re7mp1;s=76561198719023810;n=%4",
                          "re7mp1;s=76561198719023810;n=%00", "re7mp1;s=76561198719023810;p=1234"};
    for (const char* j : junk) {
        std::string w;
        CHECK(!parse_invite(j, r, &w));
        CHECK(!w.empty());
    }
    CHECK(!parse_invite(std::string("re7mp1;s=76561198719023810;n=") + std::string(300, 'a'), r));  // longer than a Steam connect string allows
    // a name with odd bytes survives the round trip
    Invite o;
    o.host = "h";
    o.port = 5;
    o.name = std::string("a;b=c%d\xc3\xa9", 9);
    const std::string ol = make_invite(o);
    CHECK(ol.find("n=a%3Bb%3Dc%25d%C3%A9") != std::string::npos);
    CHECK(parse_invite(ol, r) && r.name == o.name);
    // the 24-byte name limit
    Invite l = o;
    l.name = std::string(40, 'z');
    CHECK(parse_invite(make_invite(l), r) && r.name.size() == 24);
}

static void test_model_pack(const fs::path& tmp) {
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    const auto zip = read_bytes(data / "models.zip");

    // Meshes and materials under character, ch8 and ch9 go under natives/stm/coop; textures stay; the rest of the zip is left out.
    const fs::path g = tmp / "models_game";
    fs::create_directories(g);
    const ModelPackResult r = install_model_pack(g, zip);
    std::printf("  models: %s\n", r.message.c_str());
    const fs::path stm = g / "natives" / "stm";
    CHECK(r.ok && r.written == 5 && r.unchanged == 0 && r.models_moved == 4);
    CHECK(read_bytes(stm / "coop" / "character" / "player" / "pl2000" / "pl2001" / "pl2001.mesh.220128762") == repeat_bytes("mia mesh\n", 500));
    CHECK(fs::exists(stm / "coop" / "character" / "player" / "pl2000" / "pl2001" / "pl2001.mdf2.21"));
    CHECK(read_bytes(stm / "coop" / "ch8" / "character" / "player" / "pl1000" / "pl1001" / "pl1001.mesh.220128762") == repeat_bytes("chris mesh\n", 400));
    CHECK(read_bytes(stm / "character" / "player" / "pl2000" / "pl2001" / "pl2001_BM.tex.35") == repeat_bytes("mia texture\n", 300));
    CHECK(!fs::exists(stm / "character" / "player" / "pl2000" / "pl2001" / "pl2001.mesh.220128762"));  // not where it would replace the first-person body
    CHECK(read_bytes(stm / "coop" / "character" / "enemy" / "em0000.mesh.1") == bytes_of("not a player part\n") && !fs::exists(stm / "character" / "enemy" / "em0000.mesh.1"));  // Mia's model lives in the enemy folder: every mesh under character, ch8 and ch9 moves
    CHECK(!fs::exists(g / "modinfo.ini") && !fs::exists(g / "screenshot.jpg") && !fs::exists(tmp / "outside.mesh.1") && !fs::exists(tmp.parent_path() / "outside.mesh.1"));
    CHECK(fs::exists(g / fs::path(kModelsProbe)));

    // Again: everything is already in place.
    const ModelPackResult r2 = install_model_pack(g, zip);
    CHECK(r2.ok && r2.written == 0 && r2.unchanged == 5 && r2.models_moved == 4);
    // A zip with no natives folder, a damaged one and garbage change nothing.
    const fs::path g2 = tmp / "models_game2";
    fs::create_directories(g2);
    CHECK(!install_model_pack(g2, read_bytes(data / "refw_noloader.zip")).ok && !install_model_pack(g2, read_bytes(data / "damaged.zip")).ok &&
          !install_model_pack(g2, bytes_of("not a zip at all, but long enough")).ok && fs::is_empty(g2));

    // Finding the author's download: the newest valid zip with the right name, wherever it is.
    const fs::path dl = tmp / "downloads", beside = tmp / "beside_exe";
    fs::create_directories(dl);
    fs::create_directories(beside);
    write_bytes(dl / "Third Person Full Model Placeholders RT (2022)-86-1-0-1669700000.zip", zip);
    write_bytes(dl / "other mod.zip", zip);
    write_bytes(dl / "Third Person Full Model Placeholders RT (2022)-86-1-0-1.zip.part", zip);
    CHECK(find_model_pack({dl, beside}).filename() == "Third Person Full Model Placeholders RT (2022)-86-1-0-1669700000.zip");
    write_bytes(dl / "Third Person Full Model Placeholders broken.zip", bytes_of("half a download"));  // newer, but does not open
    CHECK(find_model_pack({dl}).filename() == "Third Person Full Model Placeholders RT (2022)-86-1-0-1669700000.zip");
    CHECK(find_model_pack({beside, tmp / "no_such_dir"}).empty() && find_model_pack({}).empty());

    // The pack that ships beside the program (modpack/third-person-full-models/natives/...): found, installed the same way.
    {
        const fs::path app = tmp / "app_dir";
        const fs::path pack = app / "modpack" / "third-person-full-models";
        CHECK(find_model_folder({app}).empty());
        write_bytes(pack / "natives" / "stm" / "character" / "player" / "pl2000" / "pl2001" / "pl2001.mesh.220128762", repeat_bytes("shipped mesh\n", 50));
        write_bytes(pack / "natives" / "stm" / "character" / "player" / "pl2000" / "pl2001" / "pl2001_BM.tex.35", repeat_bytes("shipped tex\n", 20));
        write_bytes(pack / "natives" / "stm" / "ch9" / "character" / "player" / "pl9000" / "pl9001" / "pl9001.mdf2.21", bytes_of("joe material\n"));
        write_text(pack / "CREDITS.txt", "AfroJackX\n");
        CHECK(find_model_folder({tmp / "downloads", app}) == pack && find_model_folder({tmp / "nowhere"}).empty());
        const fs::path gf = tmp / "models_folder_game";
        fs::create_directories(gf);
        const ModelPackResult rf = install_model_folder(gf, pack);
        CHECK(rf.ok && rf.written == 3 && rf.models_moved == 2 && rf.unchanged == 0);
        CHECK(read_bytes(gf / "natives" / "stm" / "coop" / "character" / "player" / "pl2000" / "pl2001" / "pl2001.mesh.220128762") == repeat_bytes("shipped mesh\n", 50));
        CHECK(fs::exists(gf / "natives" / "stm" / "coop" / "ch9" / "character" / "player" / "pl9000" / "pl9001" / "pl9001.mdf2.21"));
        CHECK(fs::exists(gf / "natives" / "stm" / "character" / "player" / "pl2000" / "pl2001" / "pl2001_BM.tex.35") && !fs::exists(gf / "CREDITS.txt"));
        CHECK(install_model_folder(gf, pack).unchanged == 3 && !install_model_folder(gf, tmp / "nowhere").ok);

        // Inside the one install the shipped pack wins over a zip in Downloads, and the author is credited.
        FakeHttp h2;
        h2.pages[reframework_url(kReframeworkTag)] = read_bytes(data / "refw.zip");
        InstallOptions o2;
        o2.ask = [&](const std::string&, const std::string&) { return true; };
        o2.model_dirs = {app, dl};
        const fs::path gi = tmp / "models_folder_game2";
        fs::create_directories(gi);
        const InstallReport ri = install_mod(h2, gi, test_mod_files("9.45"), o2);
        std::string all2;
        for (const auto& l : ri.lines) all2 += l + "\n";
        CHECK(ri.ok && ri.models_installed && all2.find("AfroJackX") != std::string::npos && all2.find("Loose File Loader") != std::string::npos);
        CHECK(read_bytes(gi / fs::path(kModelsProbe)) == repeat_bytes("shipped mesh\n", 50));  // from the folder, not the zip
    }

    // The pack this project really ships: every file lands, byte for byte, and the first-person body is not replaced.
    if (fs::is_directory(fs::path(RE7MP_TEST_DATA).parent_path().parent_path() / "modpack" / "third-person-full-models")) {  // (the repository holds only the zip now)
        const fs::path real = fs::path(RE7MP_TEST_DATA).parent_path().parent_path() / "modpack" / "third-person-full-models";
        const fs::path gr = tmp / "models_real_game";
        fs::create_directories(gr);
        const ModelPackResult rr = install_model_folder(gr, real);
        std::printf("  shipped models: %s\n", rr.message.c_str());
        CHECK(rr.ok && rr.models_moved == 44 && rr.written == 49 && rr.unchanged == 0);
        CHECK(fs::exists(gr / fs::path(kModelsProbe)));
        CHECK(!fs::exists(gr / "natives" / "stm" / "character" / "player" / "pl0000" / "pl0001" / "pl0001.mesh.220128762"));  // not where it would replace the first-person body
        CHECK(fs::exists(gr / "natives" / "stm" / "coop" / "character" / "player" / "pl0000" / "pl0001" / "pl0001.mesh.220128762"));
        CHECK(fs::exists(gr / "natives" / "stm" / "character" / "player" / "pl3400" / "pl3450" / "pl3450_face_albm.tex.35"));  // textures stay
        CHECK(read_bytes(gr / "natives" / "stm" / "coop" / "ch8" / "character" / "player" / "pl1000" / "pl1001" / "pl1001.mesh.220128762") ==
              read_bytes(real / "natives" / "stm" / "ch8" / "character" / "player" / "pl1000" / "pl1001" / "pl1001.mesh.220128762"));
        CHECK(fs::exists(real / "CREDITS.txt") && fs::exists(real / "modinfo.ini"));
    }

    // (10.13) The pack the exe carries (modpack/third-person-full-models.zip, made by tools/pack_models.py) installs the very same files as the folder.
    if (fs::is_directory(fs::path(RE7MP_TEST_DATA).parent_path().parent_path() / "modpack" / "third-person-full-models")) {  // (the repository holds only the zip now)
        const fs::path real = fs::path(RE7MP_TEST_DATA).parent_path().parent_path() / "modpack" / "third-person-full-models";
        const std::vector<uint8_t> zip = read_bytes(fs::path(RE7MP_MODELS_ZIP));
        CHECK(zip.size() > 1000000);  // (run tools/pack_models.py when this fails: the zip is missing)
        const fs::path gf = tmp / "models_embedded_folder", gz = tmp / "models_embedded_zip";
        fs::create_directories(gf);
        fs::create_directories(gz);
        const ModelPackResult rf = install_model_folder(gf, real);
        const ModelPackResult rz = install_model_pack(gz, zip);
        std::printf("  embedded models: %s\n", rz.message.c_str());
        CHECK(rf.ok && rz.ok && rz.written == rf.written && rz.models_moved == rf.models_moved && rz.written == 49);
        // the same files, byte for byte (so the zip is not out of date with the folder)
        std::map<std::string, std::vector<uint8_t>> a, b;
        for (fs::recursive_directory_iterator it(gf / "natives"), end; it != end; ++it)
            if (it->is_regular_file()) a[fs::relative(it->path(), gf).generic_string()] = read_bytes(it->path());
        for (fs::recursive_directory_iterator it(gz / "natives"), end; it != end; ++it)
            if (it->is_regular_file()) b[fs::relative(it->path(), gz).generic_string()] = read_bytes(it->path());
        CHECK(!a.empty() && a == b);
        CHECK(!fs::exists(gz / "CREDITS.txt") && !fs::exists(gz / "modinfo.ini"));  // credits travel inside the zip, not in the game folder
        // and in the one install the pack in the program wins, with the author credited
        std::vector<uint8_t> credits;
        {
            std::vector<ZipEntry> es;
            std::string zerr;
            CHECK(zip_list(zip, es, zerr));
            bool has_credits = false;
            for (const auto& e : es) if (e.name == "CREDITS.txt") has_credits = true;
            CHECK(has_credits);
        }
        FakeHttp hp;
        hp.pages[reframework_url(kReframeworkTag)] = read_bytes(data / "refw.zip");
        InstallOptions op;
        op.ask = [&](const std::string&, const std::string&) { return true; };
        ModFiles mf = test_mod_files("9.45");
        mf.models_zip = zip;
        const fs::path gi = tmp / "models_embedded_game";
        fs::create_directories(gi);
        const InstallReport rr = install_mod(hp, gi, mf, op);  // (no model_dirs at all: nothing beside the program, nothing in Downloads)
        std::string joined;
        for (const auto& l : rr.lines) joined += l + "\n";
        CHECK(rr.ok && rr.models_installed && joined.find("AfroJackX") != std::string::npos && joined.find("Loose File Loader") != std::string::npos);
        CHECK(fs::exists(gi / fs::path(kModelsProbe)));
    }

    // The Loose File Loader switch: created, flipped (other lines and line endings kept), already on, added.
    std::string note;
    const fs::path cfgdir = tmp / "loose";
    fs::create_directories(cfgdir);
    CHECK(enable_loose_file_loader(cfgdir, note) && text_of_file(cfgdir / "re2_fw_config.txt") == "LooseFileLoader_Enabled=true\n" && note.find("Created") != std::string::npos);
    write_text(cfgdir / "re2_fw_config.txt", "Fps=60\r\nLooseFileLoader_Enabled=false\r\nVsync=1\r\n");
    CHECK(enable_loose_file_loader(cfgdir, note) && text_of_file(cfgdir / "re2_fw_config.txt") == "Fps=60\r\nLooseFileLoader_Enabled=true\r\nVsync=1\r\n" &&
          note.find("Switched on") != std::string::npos);
    CHECK(enable_loose_file_loader(cfgdir, note) && note.find("already on") != std::string::npos);
    write_text(cfgdir / "re2_fw_config.txt", "Fps=60");
    CHECK(enable_loose_file_loader(cfgdir, note) && text_of_file(cfgdir / "re2_fw_config.txt") == "Fps=60\nLooseFileLoader_Enabled=true\n");

    // Inside the one install: found in Downloads -> installed with the author credited; not found -> how to get it; already there -> said.
    FakeHttp http;
    http.pages[reframework_url(kReframeworkTag)] = read_bytes(data / "refw.zip");
    InstallOptions o;
    o.ask = [&](const std::string&, const std::string&) { return true; };
    o.model_dirs = {dl, beside};
    const fs::path g3 = tmp / "models_game3";
    fs::create_directories(g3);
    InstallReport rep = install_mod(http, g3, test_mod_files("9.45"), o);
    std::string all;
    for (const auto& l : rep.lines) all += l + "\n";
    CHECK(rep.ok && rep.models_installed && all.find("AfroJackX") != std::string::npos && all.find("nexusmods.com/residentevil7/mods/86") != std::string::npos);
    CHECK(text_of_file(g3 / "re2_fw_config.txt").find("LooseFileLoader_Enabled=true") != std::string::npos && fs::exists(g3 / fs::path(kModelsProbe)));
    // (10.1) the script cannot look into natives\\stm, so the install leaves it a note that the models are there
    CHECK(text_of_file(g3 / "reframework" / "data" / "re7mp" / "modpack.json").find("\"models\": \"coop\"") != std::string::npos);

    const fs::path g4 = tmp / "models_game4";
    fs::create_directories(g4);
    o.model_dirs = {beside};
    rep = install_mod(http, g4, test_mod_files("9.45"), o);
    all.clear();
    for (const auto& l : rep.lines) all += l + "\n";
    CHECK(rep.ok && !rep.models_installed && all.find("optional") != std::string::npos && all.find("Manual download") != std::string::npos && !fs::exists(g4 / "re2_fw_config.txt"));
    CHECK(!fs::exists(g4 / "reframework" / "data" / "re7mp" / "modpack.json"));  // no pack, no note
    rep = install_mod(http, g3, test_mod_files("9.45"), o);  // the pack is gone from Downloads but was set up before
    all.clear();
    for (const auto& l : rep.lines) all += l + "\n";
    CHECK(rep.ok && !rep.models_installed && all.find("already set up") != std::string::npos);
    CHECK(fs::exists(g3 / "reframework" / "data" / "re7mp" / "modpack.json"));
    o.install_models = false;
    rep = install_mod(http, g4, test_mod_files("9.45"), o);
    all.clear();
    for (const auto& l : rep.lines) all += l + "\n";
    CHECK(rep.ok && all.find("Full character models") == std::string::npos);
}

static void test_update_package(const fs::path& tmp) {
    const fs::path data = fs::path(RE7MP_TEST_DATA);
    const std::string base = "https://github.com/kingkiller1195/re7mp/releases/download/beta6/";
    ReleaseInfo r;
    r.version = "0.6";
    r.assets = {{"re7mp.zip", base + "re7mp.zip", 1}};
    FakeHttp http;
    UpdatePackage pkg;
    std::string err;

    // A release zip with the script and the defaults inside: all three come out, and the script is this release's.
    http.pages[base + "re7mp.zip"] = read_bytes(data / "release_pkg.zip");
    CHECK(fetch_update_package(http, r, pkg, err, nullptr) && pkg.exe == test_fake_exe(90000, 31));
    CHECK(pkg.lua == test_mod_files("9.45").lua && pkg.defaults == "{\"format\":1,\"clips\":{}}" && pkg.note.empty());

    // A script from another release is not used (and the program is still fetched).
    http.pages[base + "re7mp.zip"] = read_bytes(data / "release_pkg_wrong.zip");
    CHECK(fetch_update_package(http, r, pkg, err, nullptr) && pkg.exe.size() == 90000 && pkg.lua.empty() && pkg.defaults.empty() && pkg.note.find("0.5") != std::string::npos);
    // A zip whose script has no labels, and a zip with none.
    http.pages[base + "re7mp.zip"] = read_bytes(data / "release.zip");
    CHECK(fetch_update_package(http, r, pkg, err, nullptr) && pkg.exe.size() == 90000 && pkg.lua.empty() && !pkg.note.empty());
    http.pages[base + "re7mp.zip"] = read_bytes(data / "release_noexe.zip");
    CHECK(!fetch_update_package(http, r, pkg, err, nullptr) && err.find("does not contain the launcher program") != std::string::npos && pkg.exe.empty());

    // A bare re7mp.exe with re7mp.lua and defaults.json as release files.
    ReleaseInfo r2;
    r2.version = "0.6";
    r2.assets = {{"re7mp.exe", base + "re7mp.exe", 1}, {"re7mp.lua", base + "re7mp.lua", 1}, {"defaults.json", base + "defaults.json", 1},
                 {"evil.lua", "https://evil.example/re7mp.lua", 1}};
    http.pages[base + "re7mp.exe"] = test_fake_exe(95000, 7);
    http.pages[base + "re7mp.lua"] = bytes_of(test_mod_files("9.45").lua);
    http.pages[base + "defaults.json"] = bytes_of("{\"format\":1}");
    CHECK(fetch_update_package(http, r2, pkg, err, nullptr) && pkg.exe == test_fake_exe(95000, 7) && pkg.lua == test_mod_files("9.45").lua && pkg.defaults == "{\"format\":1}");
    r2.assets.erase(r2.assets.begin() + 1, r2.assets.begin() + 3);  // no script attached
    CHECK(fetch_update_package(http, r2, pkg, err, nullptr) && pkg.lua.empty() && pkg.note.find("no re7mp.lua") != std::string::npos);
    // The same release without the exe is refused as before.
    ReleaseInfo r3;
    r3.version = "0.6";
    r3.assets = {{"notes.txt", base + "notes.txt", 1}};
    CHECK(!fetch_update_package(http, r3, pkg, err, nullptr) && err.find("no launcher program") != std::string::npos);

    // Applying it: the program is swapped, then the script lands in the game folder with the build change said.
    const fs::path dir = tmp / "apply_update";
    fs::create_directories(dir / "game" / "reframework" / "autorun");
    write_text(dir / "game" / "reframework" / "autorun" / "re7mp.lua", test_mod_files("9.44").lua);
    write_bytes(dir / "re7mp.exe", test_fake_exe(80000, 1));
    UpdatePackage good;
    good.exe = test_fake_exe(85000, 2);
    good.lua = test_mod_files("9.45").lua;
    good.defaults = "{\"format\":1,\"clips\":{}}";
    UpdateApply a = apply_update_package(dir / "re7mp.exe", good, dir / "game");
    CHECK(a.ok && read_bytes(dir / "re7mp.exe") == test_fake_exe(85000, 2));
    CHECK(read_bytes(dir / "game" / "reframework" / "autorun" / "re7mp.lua") == bytes_of(test_mod_files("9.45").lua));
    CHECK(!a.lines.empty() && a.lines[0].find("build 9.44 -> 9.45") != std::string::npos && fs::exists(dir / "game" / "reframework" / "data" / "re7mp" / "defaults.json"));

    // No game folder set: the program still updates and the log says when the script follows.
    write_bytes(dir / "re7mp.exe", test_fake_exe(80000, 1));
    a = apply_update_package(dir / "re7mp.exe", good, fs::path());
    CHECK(a.ok && a.lines.size() == 1 && a.lines[0].find("Install / update mod") != std::string::npos);
    // The release has no script: the log says the new program installs its own.
    UpdatePackage bare;
    bare.exe = test_fake_exe(85000, 3);
    bare.note = "this release has no re7mp.lua attached";
    a = apply_update_package(dir / "re7mp.exe", bare, dir / "game");
    CHECK(a.ok && a.lines.size() == 1 && a.lines[0].find("installs its own copy") != std::string::npos);
    CHECK(read_bytes(dir / "game" / "reframework" / "autorun" / "re7mp.lua") == bytes_of(test_mod_files("9.45").lua));  // untouched
    // The swap fails (no program to move aside): nothing else is touched, so the script and the program still agree.
    write_text(dir / "game" / "reframework" / "autorun" / "re7mp.lua", test_mod_files("9.40").lua);
    a = apply_update_package(dir / "nothere" / "re7mp.exe", good, dir / "game");
    CHECK(!a.ok && !a.err.empty() && read_bytes(dir / "game" / "reframework" / "autorun" / "re7mp.lua") == bytes_of(test_mod_files("9.40").lua));
}

// ---- (10.24; 10.26 alpha numbers) the alpha channel: how an alpha release is told from a normal one, how the newest is found, what the windows say, and the
// file the script reads.
// GitHub's list, newest first. The first one is an alpha that is NOT flagged pre-release and has the highest release number of all: nothing
// but the label keeps it from the players of the normal releases.
static const char* kAlphaJson = R"json([
 {"tag_name":"a4","name":"v0.13 alpha 4","draft":false,"prerelease":false,"html_url":"https://github.com/o/r/releases/tag/a4","body":"Big alpha\r\n- the lift is fixed\r\n- new: the cellar",
  "assets":[{"name":"re7mp.zip","size":90000,"browser_download_url":"https://github.com/o/r/releases/download/a4/re7mp.zip"}]},
 {"tag_name":"v0.12-alpha-10","name":"","draft":false,"prerelease":true,"html_url":"x","body":"Alpha 10 of 0.12: the label and the release number are only in the tag","assets":[]},
 {"tag_name":"a9","name":"v0.12 alpha 9","draft":false,"prerelease":true,"html_url":"x","body":"Alpha 9","assets":[]},
 {"tag_name":"a11","name":"v0.11 alpha 11","draft":true,"prerelease":false,"html_url":"x","body":"a draft: never offered","assets":[]},
 {"tag_name":"old","name":"Alpha 2 (v0.10)","draft":false,"prerelease":true,"html_url":"x","body":"older; the release number is in brackets","assets":[]},
 {"tag_name":"nonumber","name":"Alpha 7","draft":false,"prerelease":true,"html_url":"x","body":"no release number written","assets":[]},
 {"tag_name":"dotted","name":"v0.12 alpha 10.24","draft":false,"prerelease":true,"html_url":"x","body":"the old dotted form (until 10.25): no alpha number","assets":[]},
 {"tag_name":"beta5","name":"v0.5","draft":false,"prerelease":false,"html_url":"y","body":"a normal release","assets":[]},
 {"tag_name":"v0.12","name":"v0.12","draft":false,"prerelease":false,"html_url":"y2","body":"normal 0.12","assets":[]}
])json";

// (12.177) THE STABLE v0.12 AND THE v0.13 ALPHA, with the titles, tags and file names the releases really have: who is offered what, and what the download brings.
static void test_stable_and_next_alpha() {
    const std::string dl = "https://github.com/kingkiller1195/re7mp/releases/download/";
    auto rel = [&](const std::string& tag, const std::string& title, bool pre, bool old_name) {
        auto asset = [&](const std::string& n) { return "{\"name\":\"" + n + "\",\"size\":1,\"browser_download_url\":\"" + dl + tag + "/" + n + "\"}"; };
        return "{\"tag_name\":\"" + tag + "\",\"name\":\"" + title + "\",\"draft\":false,\"prerelease\":" + (pre ? "true" : "false") + ",\"assets\":[" + asset("defaults.json") + "," +
               asset("Molded.Together.Launcher.exe") + "," + (old_name ? asset("re7mp.exe") + "," : std::string()) + asset("re7mp.lua") + "," + asset("re7mp_probe.lua") + "]}";
    };
    const std::string v11 = rel("beta11", "v0.11", false, true), a127 = rel("alpha12-127", "v0.12 alpha 127", true, false), v12 = rel("beta12", "v0.12", false, true),
                      n1 = rel("alpha13-1", "v0.13 alpha 1", true, false);
    const auto up = UpdateCheck::State::UpToDate;
    const auto avail = UpdateCheck::State::Available;
    FakeHttp http;
    http.pages[alpha_api_url(kAlphaRepo)] = bytes_of("[" + v12 + "," + a127 + "," + v11 + "]");  // v0.12 is out, no v0.13 alpha yet
    http.pages[kReleasesApiLatest] = bytes_of(v12);
    auto c = check_alpha(http, kAlphaRepo, "0.12", 127);  // a tester on alpha 127, on the alpha channel
    CHECK(c.state == avail && c.release.tag == "beta12" && !c.release.alpha && c.release.version == "0.12");
    CHECK(check_for_update(http, "0.12", false, 127).state == avail);  // ...and one who is not on the channel
    CHECK(check_for_update(http, "0.12", false, 127).message.find("you have v0.12 alpha 127") != std::string::npos);
    CHECK(check_for_update(http, "0.11", false).state == avail);
    CHECK(check_for_update(http, "0.12", false).state == up && check_alpha(http, kAlphaRepo, "0.12", 0).state == up);
    CHECK(check_back_to_stable(http, false).release.tag == "beta12");  // "Leave the alpha"
    {   // what the download brings: the program and the script, for both file names
        const std::string lua = "local CFG = {\n  RELEASE = \"0.12\",\n  BUILD = \"12.177\",\n  ALPHA = \"0\",\n}\n";
        const auto exe = test_fake_exe(90000, 12);
        http.pages[dl + "beta12/Molded.Together.Launcher.exe"] = exe;
        http.pages[dl + "beta12/re7mp.exe"] = exe;
        http.pages[dl + "beta12/re7mp.lua"] = bytes_of(lua);
        http.pages[dl + "beta12/defaults.json"] = bytes_of("{}");
        UpdatePackage pkg;
        std::string err;
        CHECK(fetch_update_package(http, c.release, pkg, err, nullptr) && script_release(pkg.lua) == "0.12" && script_alpha(pkg.lua) == 0);
    }
    http.pages[alpha_api_url(kAlphaRepo)] = bytes_of("[" + n1 + "," + v12 + "," + a127 + "," + v11 + "]");  // v0.13 alpha 1 comes out
    c = check_alpha(http, kAlphaRepo, "0.12", 0);  // v0.12 stable, opted in
    CHECK(c.state == avail && c.release.alpha && c.release.alpha_no == 1 && c.release.version == "0.13");
    CHECK(check_alpha(http, kAlphaRepo, "0.12", 127).release.tag == "alpha13-1");  // straight from alpha 127 too
    CHECK(check_for_update(http, "0.12", false).state == up);                       // v0.12 stable, not opted in: left alone
    CHECK(check_for_update(http, "0.12", true).release.tag == "beta12");
}

static void test_alpha_channel(const fs::path& tmp) {
    const fs::path data = fs::path(RE7MP_TEST_DATA);

    // The label (10.26): the word alpha and a WHOLE number after it, in the title or the tag.
    CHECK(alpha_number_in("v0.11 alpha 3") == 3 && alpha_number_in("v0.11-alpha-3") == 3 && alpha_number_in("Alpha: build 3") == 3 && alpha_number_in("alpha3") == 3 &&
          alpha_number_in("ALPHA v3") == 3 && alpha_number_in("v0.11 alpha b3") == 3 && alpha_number_in("alpha #3") == 3 && alpha_number_in("v0.12 alpha 10") == 10 &&
          alpha_number_in("alpha_12") == 12 && alpha_number_in("a alpha, then alpha 7") == 7 && alpha_number_in("v0.12 Alpha 9 (build 10.26)") == 9);
    CHECK(alpha_number_in("v0.3 alpha") == 0 && alpha_number_in("alphabet 3") == 0 && alpha_number_in("alpha 10.24") == 0 && alpha_number_in("alpha 0") == 0 &&
          alpha_number_in("alpha 100000") == 0 && alpha_number_in("") == 0 && alpha_number_in("v0.11") == 0 && alpha_number_in("kalpha 3") == 0 &&
          alpha_number_in("alpha") == 0 && alpha_number_in("beta5") == 0 && alpha_number_in("alpha beta 3") == 0);
    CHECK(has_alpha_word("v0.3 alpha") && has_alpha_word("alpha 10.24") && has_alpha_word("Alpha") && has_alpha_word("alpha1") && has_alpha_word("v0.11-alpha-3") &&
          !has_alpha_word("alphabet") && !has_alpha_word("kalpha 3") && !has_alpha_word("v0.11") && !has_alpha_word("") && !has_alpha_word("beta5"));
    CHECK(without_alpha_label("v0.11 alpha 3") == "v0.11 " && without_alpha_label("v0.11") == "v0.11" && without_alpha_label("Alpha 2 (v0.10)") == " (v0.10)" &&
          without_alpha_label("Alpha 10.24 (v0.11)") == " (v0.11)" && without_alpha_label("v0.12-alpha-10") == "v0.12-");

    // THE ORDER: alphas are in-between versions. The normal v0.13 is newer than "v0.12 alpha 10"; alpha 10 is newer than alpha 9; numbers, not text.
    CHECK(compare_release("0.13", 0, "0.12", 10) > 0 && compare_release("0.12", 10, "0.13", 0) < 0);   // the owner's own example
    CHECK(compare_release("0.13", 1, "0.12", 99) > 0 && compare_release("0.12", 99, "0.13", 1) < 0);   // an alpha of the next release is newer too
    CHECK(compare_release("0.12", 10, "0.12", 9) > 0 && compare_release("0.12", 9, "0.12", 10) < 0 && compare_release("0.12", 3, "0.12", 3) == 0);
    CHECK(compare_release("0.12", 0, "0.12", 0) == 0 && compare_release("0.9", 5, "0.10", 0) < 0 && compare_release("0.12.1", 0, "0.12", 7) > 0);
    CHECK(compare_release("0.12", 1, "0.12", 0) == (kAlphaFollowsItsRelease ? 1 : -1) && compare_release("0.12", 0, "0.12", 1) == (kAlphaFollowsItsRelease ? -1 : 1));
    CHECK(release_name("0.11", 0) == "v0.11" && release_name("0.11", 3) == "v0.11 alpha 3" && release_name("", 3) == "alpha 3" && release_name("", 0).empty());

    // The source's name: GitHub's own rules, nothing that could change an address.
    CHECK(valid_repo_name("kingkiller1195/re7mp") && valid_repo_name("a/b") && valid_repo_name("my-org/re7mp.alpha_test") &&
          valid_repo_name(std::string(39, 'a') + "/x") && valid_repo_name("o/" + std::string(100, 'b')));
    CHECK(!valid_repo_name("") && !valid_repo_name("noslash") && !valid_repo_name("a/b/c") && !valid_repo_name("/b") && !valid_repo_name("a/") &&
          !valid_repo_name("a b/c") && !valid_repo_name("a/b c") && !valid_repo_name("a/b?x=1") && !valid_repo_name("a/b?x") && !valid_repo_name("o?/b") && !valid_repo_name("a/b%2f") && !valid_repo_name("a/b#x") && !valid_repo_name("-a/b") &&
          !valid_repo_name("a_b/c") && !valid_repo_name("a/..") && !valid_repo_name("a/.") && !valid_repo_name("o/..x") && !valid_repo_name("o/a..b") &&
          !valid_repo_name("evil.com@x/y") && !valid_repo_name("a/b\n") && !valid_repo_name(std::string(40, 'a') + "/x") && !valid_repo_name("o/" + std::string(101, 'b')));
    CHECK(alpha_api_url("o/r") == "https://api.github.com/repos/o/r/releases?per_page=20" && url_is_github(alpha_api_url("o/r")) &&
          alpha_releases_page("o/r") == "https://github.com/o/r/releases");
    // (10.25) THE LINK: the alpha is linked, to the SAME repository the normal releases are in (an alpha is a pre-release there), and the program carries the
    // link as one text that tools/pack_alpha.py looks for in the exe ("re7mp-alpha-link=owner/name").
    CHECK(valid_repo_name(kAlphaRepo));
    CHECK(alpha_releases_page(kAlphaRepo) == kReleasesPage);
    CHECK(std::string(kReleasesApiLatest) == "https://api.github.com/repos/" + std::string(kAlphaRepo) + "/releases/latest");
    CHECK(std::string(kReleasesApiList) == "https://api.github.com/repos/" + std::string(kAlphaRepo) + "/releases?per_page=20");
    CHECK(std::string(kAlphaLinkMark) == std::string("re7mp-alpha-link=") + kAlphaRepo && alpha_default_repo() == kAlphaRepo);
    CHECK(kAlphaLinkPrefixLen == 17 && std::string(kAlphaLinkMark).compare(0, kAlphaLinkPrefixLen, "re7mp-alpha-link=") == 0);

    // Reading GitHub's list: drafts gone, the label read from the title or else the tag, the release number from what is left of them.
    std::vector<ReleaseInfo> all;
    std::string err;
    CHECK(parse_release_list(kAlphaJson, all, err) && all.size() == 8);
    CHECK(all[0].alpha && all[0].alpha_no == 4 && all[0].version == "0.13" && !all[0].prerelease && all[0].assets.size() == 1 && release_label(all[0]) == "v0.13 alpha 4");
    CHECK(all[1].alpha && all[1].alpha_no == 10 && all[1].version == "0.12" && all[1].prerelease && release_label(all[1]) == "v0.12 alpha 10");  // label and number only in the tag
    CHECK(all[2].alpha && all[2].alpha_no == 9 && all[2].version == "0.12");
    CHECK(all[3].alpha && all[3].alpha_no == 2 && all[3].version == "0.10");                                  // "Alpha 2 (v0.10)" is release 0.10, not release 2
    CHECK(all[4].alpha && all[4].alpha_no == 7 && all[4].version.empty() && release_label(all[4]) == "alpha 7");
    CHECK(all[5].alpha && all[5].alpha_no == 0 && all[5].version == "0.12" && release_label(all[5]) == "v0.12 alpha (no number)");  // the old dotted form: an alpha, but no number
    CHECK(!all[6].alpha && all[6].version == "0.5" && release_label(all[6]) == "v0.5" && !all[7].alpha && all[7].version == "0.12" && all[7].alpha_no == 0);
    std::vector<ReleaseInfo> junk;  // (a failed read empties the list it is given: `all` is used below)
    CHECK(!parse_release_list(R"({"message":"Not Found"})", junk, err) && err.find("Not Found") != std::string::npos && junk.empty());
    CHECK(!parse_release_list("this is not json", junk, err));

    // The normal updater never offers an alpha: not with the highest number, not unflagged, not with a label it cannot read, not for a tester who sees pre-releases.
    ReleaseInfo r;
    CHECK(pick_release(kAlphaJson, false, r, err) && r.version == "0.12" && !r.alpha);
    CHECK(pick_release(kAlphaJson, true, r, err) && r.version == "0.12" && !r.alpha);
    CHECK(!pick_release(R"([{"tag_name":"a","name":"v0.13 alpha 4","prerelease":false,"assets":[]},{"tag_name":"b","name":"v0.14 alpha","prerelease":false,"assets":[]}])", true, r, err) &&
          err.find("no release with a version number") != std::string::npos);
    {   // "latest" can BE an alpha (published without the pre-release flag): the list has the normal releases
        FakeHttp http;
        http.pages[kReleasesApiLatest] = bytes_of(R"({"tag_name":"a4","name":"v0.13 alpha 4","draft":false,"prerelease":false,"assets":[]})");
        http.pages[kReleasesApiList] = bytes_of(kAlphaJson);
        auto c = check_for_update(http, "0.11", false);
        CHECK(c.state == UpdateCheck::State::Available && c.release.version == "0.12" && !c.release.alpha && http.asked.size() == 2);
        http.pages.erase(kReleasesApiList);  // no list to fall back on: the complaint of the first answer is the message
        c = check_for_update(http, "0.11", false);
        CHECK(c.state == UpdateCheck::State::Failed && c.message.find("no release with a version number") != std::string::npos);
        // an ordinary "latest" is used as before, without asking for the list
        FakeHttp plain;
        plain.pages[kReleasesApiLatest] = bytes_of(R"({"tag_name":"beta5","name":"v0.5","assets":[]})");
        CHECK(check_for_update(plain, "0.4", false).state == UpdateCheck::State::Available && plain.asked.size() == 1);
    }

    // The newest build for the alpha channel: the newest of all by compare_release, against what this exe is (its release number and its alpha number).
    {
        FakeHttp http;
        http.pages[alpha_api_url("o/r")] = bytes_of(kAlphaJson);
        auto a = check_alpha(http, "o/r", "0.11", 0);
        CHECK(a.state == UpdateCheck::State::Available && a.release.alpha && a.release.version == "0.13" && a.release.alpha_no == 4 &&
              a.message == "v0.13 alpha 4 is available (you have v0.11)." + std::string(" (2 alpha releases were skipped: its name has no release number and alpha number, like \"v0.11 alpha 3\")") &&
              http.asked.size() == 1 && http.asked[0] == "https://api.github.com/repos/o/r/releases?per_page=20");
        CHECK(check_alpha(http, "o/r", "0.13", 4).state == UpdateCheck::State::UpToDate);
        CHECK(check_alpha(http, "o/r", "0.13", 5).state == UpdateCheck::State::UpToDate);    // newer than the newest alpha (a local build): nothing to offer
        CHECK(check_alpha(http, "o/r", "0.14", 0).state == UpdateCheck::State::UpToDate);
        CHECK(check_alpha(http, "o/r", "0.13", 3).state == UpdateCheck::State::Available);
        CHECK(check_alpha(http, "o/r", "0.12", 10).state == UpdateCheck::State::Available);  // alpha 10 of 0.12 is older than alpha 4 of 0.13
        CHECK(check_alpha(http, "o/r", "", 0).state == UpdateCheck::State::Available);        // the exe's release could not be read: anything is newer
        // a bad name is refused before anything is asked for
        http.asked.clear();
        a = check_alpha(http, "o/r/../../x", "0.11", 0);
        CHECK(a.state == UpdateCheck::State::Failed && a.message.find("owner/name") != std::string::npos && http.asked.empty());
        CHECK(check_alpha(http, "", "0.11", 0).state == UpdateCheck::State::Failed && http.asked.empty());
        // nothing there, no alpha, an alpha that cannot be read, junk, GitHub's complaint
        FakeHttp none;
        a = check_alpha(none, "o/r", "0.11", 0);
        CHECK(a.state == UpdateCheck::State::Failed && a.message.find("Could not look for alpha builds") != std::string::npos);
        none.pages[alpha_api_url("o/r")] = bytes_of(R"([{"tag_name":"v0.12","name":"v0.12","assets":[]}])");
        a = check_alpha(none, "o/r", "0.11", 0);
        CHECK(a.state == UpdateCheck::State::Failed && a.message.find("No alpha build") != std::string::npos && a.message.find("v0.11 alpha 3") != std::string::npos);  // a normal release alone is no alpha
        none.pages[alpha_api_url("o/r")] = bytes_of(R"([{"tag_name":"x","name":"Alpha 7","assets":[]},{"tag_name":"y","name":"v0.12 alpha 10.24","assets":[]}])");
        a = check_alpha(none, "o/r", "0.11", 0);
        CHECK(a.state == UpdateCheck::State::Failed && a.message.find("No alpha build") != std::string::npos && a.message.find("2 alpha releases were skipped") != std::string::npos);
        none.pages[alpha_api_url("o/r")] = bytes_of("<html>captive portal</html>");
        CHECK(check_alpha(none, "o/r", "0.11", 0).state == UpdateCheck::State::Failed);
        none.pages[alpha_api_url("o/r")] = bytes_of(R"({"message":"Not Found"})");
        a = check_alpha(none, "o/r", "0.11", 0);
        CHECK(a.state == UpdateCheck::State::Failed && a.message.find("Not Found") != std::string::npos);
    }
    // THE OWNER'S EXAMPLE: the normal v0.13 is newer than "v0.12 alpha 10", so an alpha tester on alpha 10 is offered v0.13 (a normal release), and a player
    // who is on v0.13 is not offered the older alpha 10.
    {
        FakeHttp http;
        http.pages[alpha_api_url("o/r")] = bytes_of(R"([
          {"tag_name":"v0.13","name":"v0.13","draft":false,"prerelease":false,"html_url":"p13","body":"normal 0.13","assets":[]},
          {"tag_name":"v0.12-alpha-10","name":"v0.12 alpha 10","draft":false,"prerelease":true,"html_url":"p","body":"alpha 10","assets":[]},
          {"tag_name":"v0.12-alpha-9","name":"v0.12 alpha 9","draft":false,"prerelease":true,"html_url":"p","body":"alpha 9","assets":[]},
          {"tag_name":"v0.14-beta","name":"v0.14 beta","draft":false,"prerelease":true,"html_url":"p","body":"a pre-release that is not an alpha: not for this channel","assets":[]},
          {"tag_name":"v0.12","name":"v0.12","draft":false,"prerelease":false,"html_url":"p12","body":"normal 0.12","assets":[]}])");
        auto a = check_alpha(http, "o/r", "0.12", 10);
        CHECK(a.state == UpdateCheck::State::Available && !a.release.alpha && a.release.version == "0.13" && a.message == "v0.13 is available (you have v0.12 alpha 10).");
        CHECK(check_alpha(http, "o/r", "0.12", 9).state == UpdateCheck::State::Available && check_alpha(http, "o/r", "0.12", 9).release.version == "0.13");
        a = check_alpha(http, "o/r", "0.13", 0);
        CHECK(a.state == UpdateCheck::State::UpToDate && a.message == "You have the newest build (v0.13).");
        // the same release number: the alphas of 0.12 against the normal 0.12 (the one place the two orders differ)
        FakeHttp same;
        same.pages[alpha_api_url("o/r")] = bytes_of(R"([
          {"tag_name":"a10","name":"v0.12 alpha 10","draft":false,"prerelease":true,"html_url":"p","body":"alpha 10","assets":[]},
          {"tag_name":"v0.12","name":"v0.12","draft":false,"prerelease":false,"html_url":"p12","body":"normal 0.12","assets":[]}])");
        a = check_alpha(same, "o/r", "0.12", 0);
        if (kAlphaFollowsItsRelease) {  // in between: alpha 10 is newer than the normal 0.12
            CHECK(a.state == UpdateCheck::State::Available && a.release.alpha_no == 10 && a.message == "v0.12 alpha 10 is available (you have v0.12).");
            CHECK(check_alpha(same, "o/r", "0.12", 10).state == UpdateCheck::State::UpToDate && check_alpha(same, "o/r", "0.12", 9).state == UpdateCheck::State::Available);
        } else {                        // the alphas lead up to their release: the normal 0.12 is the newest
            CHECK(a.state == UpdateCheck::State::UpToDate && check_alpha(same, "o/r", "0.12", 10).state == UpdateCheck::State::Available);
        }
    }

    // Leaving the alpha: the newest normal release is offered although it may be OLDER than the alpha running (an alpha is in between).
    {
        FakeHttp http;
        http.pages[kReleasesApiLatest] = bytes_of(R"({"tag_name":"beta5","name":"v0.5","assets":[]})");
        auto s = check_back_to_stable(http, false);
        CHECK(s.state == UpdateCheck::State::Available && s.release.version == "0.5" && s.message.find("0.5") != std::string::npos);
        CHECK(check_for_update(http, "0.5", false).state == UpdateCheck::State::UpToDate);  // the ordinary check would say "nothing to do"
        FakeHttp down;
        CHECK(check_back_to_stable(down, false).state == UpdateCheck::State::Failed);
    }

    // The script's labels: RELEASE and BUILD as before, and (10.26) ALPHA = "<n>", 0 when it is absent, not a number or too long.
    CHECK(script_alpha("local CFG = {\n  RELEASE = \"0.12\",\n  BUILD = \"10.26\",\n  ALPHA = \"3\",\n}\n") == 3 && script_alpha("ALPHA = \"12\"") == 12 &&
          script_alpha("ALPHA = \"0\"") == 0 && script_alpha("") == 0 && script_alpha("BUILD = \"10.26\"") == 0 && script_alpha("ALPHA = \"x\"") == 0 &&
          script_alpha("ALPHA = \"3.1\"") == 0 && script_alpha("ALPHA = \"12345\"") == 0 && script_alpha("BODY_ALPHA = \"7\"\n") == 0 && script_alpha("  BODY_ALPHA = 215,\nALPHA = \"4\"") == 4);
    // An alpha release's script is checked by its RELEASE (the alpha's release number) and its ALPHA (the alpha's number); a normal release only by RELEASE.
    {
        const std::string base = "https://github.com/o/r/releases/download/a3/";
        const std::string lua_ok = "local CFG = {\n  RELEASE = \"0.12\",\n  BUILD = \"10.26\",\n  ALPHA = \"3\",\n}\n";
        FakeHttp http;
        http.pages[base + "re7mp.exe"] = test_fake_exe(90000, 31);
        http.pages[base + "re7mp.lua"] = bytes_of(lua_ok);
        http.pages[base + "defaults.json"] = bytes_of("{\"build\":\"10.26\"}");
        ReleaseInfo ra;
        ra.alpha = true;
        ra.alpha_no = 3;
        ra.version = "0.12";
        ra.assets = {{"re7mp.exe", base + "re7mp.exe", 1}, {"re7mp.lua", base + "re7mp.lua", 1}, {"defaults.json", base + "defaults.json", 1}};
        UpdatePackage pkg;
        CHECK(fetch_update_package(http, ra, pkg, err, nullptr) && pkg.exe == test_fake_exe(90000, 31) && pkg.lua == lua_ok && pkg.note.empty());
        ra.alpha_no = 4;  // the title says alpha 4, the script inside says alpha 3: the script is not used (the program is still fetched)
        CHECK(fetch_update_package(http, ra, pkg, err, nullptr) && pkg.exe.size() == 90000 && pkg.lua.empty() && pkg.defaults.empty() &&
              pkg.note.find("alpha 3") != std::string::npos && pkg.note.find("v0.12 alpha 4") != std::string::npos);
        ra.alpha_no = 3;
        ra.version = "0.11";  // the title says another release than the script inside
        CHECK(fetch_update_package(http, ra, pkg, err, nullptr) && pkg.lua.empty() && pkg.note.find("release \"0.12\"") != std::string::npos && pkg.note.find("v0.11 alpha 3") != std::string::npos);
        ra.version = "0.12";
        http.pages[base + "re7mp.lua"] = bytes_of("RELEASE = \"0.12\"\nBUILD = \"10.26\"\n");  // a script with no ALPHA label is "alpha 0", not alpha 3
        CHECK(fetch_update_package(http, ra, pkg, err, nullptr) && pkg.lua.empty() && pkg.note.find("alpha 0") != std::string::npos);
        ReleaseInfo normal;  // an ordinary release is still held to its release number
        normal.version = "0.12";
        normal.assets = ra.assets;
        CHECK(fetch_update_package(http, normal, pkg, err, nullptr) && pkg.lua == "RELEASE = \"0.12\"\nBUILD = \"10.26\"\n");
        normal.version = "0.13";
        CHECK(fetch_update_package(http, normal, pkg, err, nullptr) && pkg.lua.empty() && pkg.note.find("release \"0.12\"") != std::string::npos);
    }

    // What the windows say.
    CHECK(shorten_notes("a\r\nb\r\n", 100) == "a\nb" && shorten_notes("  \n  ", 10).empty());
    {
        const std::string cut = shorten_notes(std::string(2000, 'x'), 100);
        CHECK(cut.size() < 160 && cut.find("releases page") != std::string::npos && cut.compare(0, 100, std::string(100, 'x')) == 0);
        const std::string lines = shorten_notes("aaaaaaaaaa\nbbbbbbbbbb\ncccccccccc\ndddddddddd", 35);  // cut where a line ends when one is near
        CHECK(lines.compare(0, 32, "aaaaaaaaaa\nbbbbbbbbbb\ncccccccccc") == 0 && lines.find('d') == std::string::npos);
        std::string utf;
        for (int i = 0; i < 100; ++i) utf += "\xC3\xA9";  // 100 x "e acute", two bytes each: never cut between the two
        const std::string u = shorten_notes(utf, 11);
        CHECK(u.find("\n...") == 10);
    }
    {
        const std::string t = alpha_join_text("o/r", all[0], "0.11", 0);
        CHECK(t.find("JOIN THE ALPHA?") == 0 && t.find("WHAT'S CHANGED  (v0.13 alpha 4)") != std::string::npos && t.find("the lift is fixed") != std::string::npos &&
              t.find("new: the cellar") != std::string::npos && t.find('\r') == std::string::npos);
        CHECK(t.find("MORE BROKEN") != std::string::npos && t.find("FIXED") != std::string::npos && t.find("SAME alpha") != std::string::npos &&
              t.find("Open data folder") != std::string::npos && t.find("Back up your RE7 save files") != std::string::npos && t.find("Leave the alpha") != std::string::npos);
        CHECK(t.find("github.com/o/r") != std::string::npos && t.find("download v0.13 alpha 4 now") != std::string::npos && t.find("you have v0.11)") != std::string::npos &&
              t.find("No alpha is newer") == std::string::npos);
        const std::string same = alpha_join_text("o/r", all[0], "0.13", 4);  // already the newest: joining downloads nothing, and the window says so
        CHECK(same.find("already have the newest build, v0.13 alpha 4") != std::string::npos && same.find("download") == std::string::npos);
        const std::string older = alpha_join_text("o/r", all[7], "0.12", 10);  // the newest is a NORMAL release (all[7] is v0.12): says so
        CHECK(older.find("No alpha is newer than the normal release v0.12") != std::string::npos);
        if (kAlphaFollowsItsRelease) {  // alpha 10 is newer than the normal 0.12: nothing to download
            CHECK(older.find("already have the newest build, v0.12 alpha 10") != std::string::npos);
        } else {                        // alpha 10 leads up to 0.12: the normal 0.12 is offered, and a player already on it has nothing to download
            CHECK(older.find("download v0.12 now") != std::string::npos && older.find("you have v0.12 alpha 10)") != std::string::npos);
            const std::string on_it = alpha_join_text("o/r", all[7], "0.12", 0);
            CHECK(on_it.find("already have the newest build, v0.12)") != std::string::npos && on_it.find("download") == std::string::npos);
        }
        ReleaseInfo bare = all[0];
        bare.notes.clear();
        CHECK(alpha_join_text("o/r", bare, "0.11", 0).find("(this alpha release has no notes)") != std::string::npos);
        const std::string pre = alpha_preview_text();  // no alpha linked: the same warning, and a promise that nothing happens
        CHECK(pre.find("NOT OPEN YET") != std::string::npos && pre.find("MORE BROKEN") != std::string::npos && pre.find("Nothing is installed") != std::string::npos &&
              pre.find("v0.12 alpha 3") != std::string::npos);
        const std::string leave = alpha_leave_text();
        CHECK(leave.find("Yes:") != std::string::npos && leave.find("No:") != std::string::npos && leave.find("Cancel:") != std::string::npos);
    }

    // The file the script reads: written like the other boxes, only when something changed, and the number only goes up.
    {
        const fs::path dir = tmp / "channel";
        fs::remove_all(dir);
        Channel ch = Channel::Alpha;
        std::string b;
        uint64_t seq = 99;
        CHECK(!read_channel(dir, ch, b, seq));
        CHECK(write_channel(dir, Channel::Alpha, "10.24", 1234567));
        CHECK(fs::exists(dir / "re7mp_channel.json") && !fs::exists(dir / "re7mp_channel.tmp"));
        CHECK(read_text(dir / "re7mp_channel.json") == "{\"channel\":\"alpha\",\"exe_build\":\"10.24\",\"seq\":1234567}\n");  // the exact form the script reads
        CHECK(read_channel(dir, ch, b, seq) && ch == Channel::Alpha && b == "10.24" && seq == 1234567);
        bool wrote = true;
        CHECK(sync_channel(dir, Channel::Alpha, "10.24", &wrote) && !wrote);  // already says it: not written
        CHECK(read_channel(dir, ch, b, seq) && seq == 1234567);
        CHECK(sync_channel(dir, Channel::Stable, "10.24", &wrote) && wrote);
        CHECK(read_channel(dir, ch, b, seq) && ch == Channel::Stable && seq > 1234567);
        const uint64_t before = seq;
        CHECK(sync_channel(dir, Channel::Stable, "10.25", &wrote) && wrote);  // the exe was updated: same channel, a newer build
        CHECK(read_channel(dir, ch, b, seq) && b == "10.25" && seq > before);
        CHECK(clean_build_label("10.24\"},x\n") == "10.24x" && clean_build_label(std::string(40, '1')).size() == 24 && clean_build_label("").empty());
        CHECK(write_channel(dir, Channel::Alpha, "1\"}", 5) && read_text(dir / "re7mp_channel.json") == "{\"channel\":\"alpha\",\"exe_build\":\"1\",\"seq\":5}\n");
        write_text(dir / "re7mp_channel.json", "{\"channel\":\"beta\",\"exe_build\":\"1\",\"seq\":1}");  // not one of the two words
        CHECK(!read_channel(dir, ch, b, seq));
        write_text(dir / "re7mp_channel.json", "not json");
        CHECK(!read_channel(dir, ch, b, seq) && sync_channel(dir, Channel::Stable, "10.24", &wrote) && wrote && read_channel(dir, ch, b, seq) && ch == Channel::Stable);
    }
}


// 9.31: "Play as" (re7mp_char.json: the character chosen in the window, read by the Lua script)
static void test_character(const fs::path& tmp) {
    for (const auto& c : character_choices()) {  // (13.113) the case file: everybody has a group and says what changes; nobody who is new is left out unnoticed
        const std::string k = c.key;
        const CharCard a = char_card(k, false), f = char_card(k, true);
        CHECK(!a.others.empty() && !a.you.empty() && f.you == "Nothing changes." && std::string(char_group_name(char_group(k))).size() > 3);
        CHECK((a.you == "Nothing changes.") == (k == "auto" || k == "ethan"));
        CHECK((char_group(k) == CharGroup::Unknown) == (k == "worker"));
        CHECK(photo_cut(k, false) == 0.2 && photo_cut(k, true) == (k == "zoe_infected" ? 1.0 : 0.2));  // (13.139)
        // (13.116) the locked ones: known, shown, never written as a choice; everybody else is free
        CHECK(character_locked(k) == (c.locked != nullptr) && (char_group(k) != CharGroup::Molded || c.locked));
        CHECK(write_character_choice(tmp / "earned", k, 7, false, "hoffman " + k) && !write_character_choice(tmp / "earned2", "hoffman", 7, false, "hoffman_x molded"));  // (13.187) who earned it
        CHECK(write_character_choice(tmp / "locked", k, 5) == (c.locked == nullptr));
        CHECK(write_character_choice(tmp / "opened", k, 6, true) && (read_text(tmp / "opened" / "re7mp_char.json").find("\"open\":true") != std::string::npos) == (c.locked != nullptr));  // (13.148) a creator
    }
    const fs::path dir = tmp / "char";
    fs::remove_all(dir);
    // the list: the keys the script knows (lua/re7mp.lua CFG.who.LIST + "auto"), in the order of the window's drop-down
    const auto& list = character_choices();
    CHECK(list.size() == 40 && std::string(list[39].key) == "lucas_mutated" && std::string(list[22].key) == "molded" && std::string(list[13].key) == "lucas" && std::string(list[21].key) == "soldier");  // 13.999992
    CHECK(std::string(list[9].key) == "jack" && std::string(list[10].key) == "marguerite" && std::string(list[11].key) == "zoe_infected" && std::string(list[12].key) == "eveline");  // 13.997
    CHECK(std::string(list[0].key) == "auto" && std::string(list[1].key) == "ethan" && std::string(list[2].key) == "mia" &&
          std::string(list[3].key) == "clancy" && std::string(list[4].key) == "pete" && std::string(list[5].key) == "andre");  // 9.37: Pete, Andre
    CHECK(std::string(list[6].key) == "chris" && std::string(list[7].key) == "zoe" && std::string(list[8].key) == "joe");  // 10.5: the pack's Chris, Zoe and Joe
    for (const auto& c : list) CHECK(std::string(c.key) == "auto" || bot_character_ok(c.key));  // the friend can look like every one the window offers
    CHECK(character_index("clancy") == 3 && character_index("andre") == 5 && character_valid("pete") && character_index("auto") == 0 && character_index("batman") == -1 && character_index("") == -1);
    {   // (13.187) what was earned since is written too, with the same choice; an unlocked one is no creator's
        std::string k2, mine; uint64_t q = 0; bool wrote = false;
        CHECK(sync_character_choice(tmp / "mine", "hoffman", &wrote, false, "hoffman") && wrote && read_character_choice(tmp / "mine", k2, q, &mine) && k2 == "hoffman" && mine == "hoffman");
        CHECK(read_text(tmp / "mine" / "re7mp_char.json").find("open") == std::string::npos);
        CHECK(sync_character_choice(tmp / "mine", "hoffman", &wrote, false, "hoffman") && !wrote && sync_character_choice(tmp / "mine", "hoffman", &wrote, false, "molded hoffman") && wrote);
    }
    CHECK(character_valid("mia") && !character_valid("Mia") && !character_valid("mia ") && !character_valid("../mia"));
    // nothing there yet
    std::string key;
    uint64_t seq = 99;
    CHECK(!read_character_choice(dir, key, seq));
    // a write creates the folder and the file, and reads back
    CHECK(write_character_choice(dir, "mia", 1234567));
    CHECK(fs::exists(dir / "re7mp_char.json") && !fs::exists(dir / "re7mp_char.tmp"));
    CHECK(read_character_choice(dir, key, seq) && key == "mia" && seq == 1234567);
    CHECK(read_text(dir / "re7mp_char.json") == "{\"character\":\"mia\",\"seq\":1234567}\n");  // exactly what the script's json.load_file reads
    // a bad key is refused and the file is left as it was
    CHECK(!write_character_choice(dir, "batman", 5));
    CHECK(read_character_choice(dir, key, seq) && key == "mia" && seq == 1234567);
    // sync: nothing is written when it already says so (the script would be told again for nothing), a different key is
    bool wrote = true;
    CHECK(sync_character_choice(dir, "mia", &wrote) && !wrote);
    CHECK(read_character_choice(dir, key, seq) && seq == 1234567);
    CHECK(sync_character_choice(dir, "clancy", &wrote) && wrote);
    uint64_t seq2 = 0;
    CHECK(read_character_choice(dir, key, seq2) && key == "clancy" && seq2 != 1234567 && seq2 > 1700000000000ULL);
    CHECK(!sync_character_choice(dir, "batman", &wrote) && !wrote);
    // two writes in a row get different counters (the script applies a choice when the counter changes)
    CHECK(write_character_choice(dir, "ethan", character_seq_now()));
    uint64_t a = 0, b = 0;
    CHECK(read_character_choice(dir, key, a));
    std::this_thread::sleep_for(milliseconds(5));
    CHECK(write_character_choice(dir, "ethan", character_seq_now()));
    CHECK(read_character_choice(dir, key, b) && b > a);
    // damaged files are refused, not guessed at
    write_text(dir / "re7mp_char.json", "{\"character\":\"batman\",\"seq\":1}");
    CHECK(!read_character_choice(dir, key, seq));
    write_text(dir / "re7mp_char.json", "not json");
    CHECK(!read_character_choice(dir, key, seq));
    write_text(dir / "re7mp_char.json", "{\"character\":\"mia\"}");
    CHECK(read_character_choice(dir, key, seq) && key == "mia" && seq == 0);  // no counter: read as 0
    write_text(dir / "re7mp_char.json", "{\"character\":\"mia\",\"seq\":-5}");
    seq = 77;
    CHECK(read_character_choice(dir, key, seq) && key == "mia" && seq == 0);  // a negative counter is read as 0, not as a huge number
    // the rename fails (here the target is a folder, standing in for "the script has the file open"): the write says so and sync does not claim it
    {
        const fs::path blocked = tmp / "char_blocked";
        fs::remove_all(blocked);
        fs::create_directories(blocked / "re7mp_char.json" / "inside");
        CHECK(!write_character_choice(blocked, "mia", 1));
        bool w = true;
        CHECK(!sync_character_choice(blocked, "mia", &w) && !w);
        fs::remove_all(blocked);
    }
    // the engine's clean-up at start leaves the choice alone (it is the player's own standing choice)
    CHECK(write_character_choice(dir, "mia", 7));
    FileBridge(dir).clear_stale();
    CHECK(read_character_choice(dir, key, seq) && key == "mia" && seq == 7);
}

// 9.33: "Sync story events" (was "Sync story cutscenes"; re7mp_story.json: the box in the window, read by the Lua script)
static void test_story_sync(const fs::path& tmp) {
    const fs::path dir = tmp / "story";
    fs::remove_all(dir);
    bool on = true;
    uint64_t seq = 99;
    CHECK(!read_story_sync(dir, on, seq));  // nothing there yet
    // a write creates the folder and the file, in the exact form the script's json.load_file reads
    CHECK(write_story_sync(dir, true, 1234567));
    CHECK(fs::exists(dir / "re7mp_story.json") && !fs::exists(dir / "re7mp_story.tmp"));
    CHECK(read_story_sync(dir, on, seq) && on && seq == 1234567);
    {
        std::ifstream in(dir / "re7mp_story.json");
        std::stringstream ss;
        ss << in.rdbuf();
        CHECK(ss.str() == "{\"story_sync\":true,\"seq\":1234567}\n");
    }
    CHECK(write_story_sync(dir, false, 1234568));
    CHECK(read_story_sync(dir, on, seq) && !on && seq == 1234568);
    {
        std::ifstream in(dir / "re7mp_story.json");
        std::stringstream ss;
        ss << in.rdbuf();
        CHECK(ss.str() == "{\"story_sync\":false,\"seq\":1234568}\n");
    }
    // sync: nothing is written when the file already says so (the script would be told again for nothing); a change gets a new number
    bool wrote = true;
    CHECK(sync_story_sync(dir, false, &wrote) && !wrote);
    CHECK(read_story_sync(dir, on, seq) && !on && seq == 1234568);
    CHECK(sync_story_sync(dir, true, &wrote) && wrote);
    uint64_t seq2 = 0;
    CHECK(read_story_sync(dir, on, seq2) && on && seq2 != 1234568 && seq2 > 1700000000000ULL);
    // a number that is not ahead of the old one (a clock that went back) is moved past it, so the script always sees something new
    CHECK(write_story_sync(dir, true, 99999999999999ULL));
    CHECK(sync_story_sync(dir, false, &wrote) && wrote);
    CHECK(read_story_sync(dir, on, seq) && !on && seq == 100000000000000ULL);
    // damaged files are refused, not guessed at
    write_text(dir / "re7mp_story.json", "{\"story_sync\":\"yes\",\"seq\":1}");
    CHECK(!read_story_sync(dir, on, seq));
    write_text(dir / "re7mp_story.json", "{\"story_sync\":1,\"seq\":1}");
    CHECK(!read_story_sync(dir, on, seq));
    write_text(dir / "re7mp_story.json", "not json");
    CHECK(!read_story_sync(dir, on, seq));
    write_text(dir / "re7mp_story.json", "{\"story_sync\":true}");
    CHECK(read_story_sync(dir, on, seq) && on && seq == 0);  // no counter: read as 0
    write_text(dir / "re7mp_story.json", "{\"story_sync\":true,\"seq\":-5}");
    seq = 77;
    CHECK(read_story_sync(dir, on, seq) && on && seq == 0);  // a negative counter is read as 0, not as a huge number
    // a file that can't be read does not stop sync from writing a good one
    write_text(dir / "re7mp_story.json", "not json");
    CHECK(sync_story_sync(dir, true, &wrote) && wrote);
    CHECK(read_story_sync(dir, on, seq) && on && seq > 1700000000000ULL);
    // the rename fails (the target is a folder, standing in for "the script has the file open"): the write says so and sync does not claim it
    {
        const fs::path blocked = tmp / "story_blocked";
        fs::remove_all(blocked);
        fs::create_directories(blocked / "re7mp_story.json" / "inside");
        CHECK(!write_story_sync(blocked, true, 1));
        bool w = true;
        CHECK(!sync_story_sync(blocked, true, &w) && !w);
        fs::remove_all(blocked);
    }
    // the engine's clean-up at start leaves the choice alone (it is the player's own standing choice)
    CHECK(write_story_sync(dir, true, 7));
    FileBridge(dir).clear_stale();
    CHECK(read_story_sync(dir, on, seq) && on && seq == 7);
}


// ---- (10.10) Steam: ids, the login file, the relay transport over a mock that behaves like Steam, and two engines over it -----------------------------

// A pretend Steam network: messages go to the recipient only after the recipient has ACCEPTED the sender's session (before that they are dropped, as
// the sender cannot know), and the relay can be told to fail.
struct MockSteamHub {
    std::mutex mu;
    std::map<uint64_t, std::deque<SteamMessage>> boxes;
    std::map<uint64_t, std::set<uint64_t>> accepted;  // recipient -> the users it agreed to talk to
    std::map<uint64_t, std::string> names;
    int relay = 100;
    int send_result = 1;
    bool init_ok = true;
    std::string init_error = "Steam is not running";
    int dropped = 0;
    // (10.13) the session state Steam reports: automatic (none / connecting / connected from who sent and who accepted), or forced by a test
    std::set<std::pair<uint64_t, uint64_t>> started;  // (from, to): somebody sent
    int forced_state = -1, forced_reason = 0;
    std::string forced_debug;
    std::vector<std::pair<uint64_t, uint64_t>> closed;  // (who closed, the session's other side)
    // (12.35) rich presence (what the friends list shows) and the join requests Steam hands to a player
    std::map<uint64_t, std::map<std::string, std::string>> presence;
    std::map<uint64_t, std::deque<std::pair<uint64_t, std::string>>> joins;
    bool presence_ok = true;  // false: this steam_api64.dll has no rich presence
};

class MockSteamApi : public ISteamApi {
public:
    MockSteamApi(std::shared_ptr<MockSteamHub> hub, uint64_t id, std::string name) : hub_(std::move(hub)), id_(id), name_(std::move(name)) {
        std::lock_guard<std::mutex> g(hub_->mu);
        hub_->names[id_] = name_;
    }
    bool init(std::string& err) override {
        if (!hub_->init_ok) {
            err = hub_->init_error;
            return false;
        }
        return true;
    }
    void run_callbacks() override { ++callbacks; }
    uint64_t self_id() override { return id_; }
    std::string self_name() override { return name_; }
    int relay_status() override { return hub_->relay; }
    std::vector<SteamFriendInfo> friends() override {
        std::lock_guard<std::mutex> g(hub_->mu);
        std::vector<SteamFriendInfo> out;
        for (auto& [id, n] : hub_->names)
            if (id != id_) out.push_back({id, n, true, true});
        return out;
    }
    bool accept_session(uint64_t peer) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        hub_->accepted[id_].insert(peer);
        ++accepts;
        return true;
    }
    SteamSessionInfo session_info(uint64_t peer) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        SteamSessionInfo si;
        si.known = true;
        if (hub_->forced_state >= 0) {
            si.state = hub_->forced_state;
            si.end_reason = hub_->forced_reason;
            si.end_debug = hub_->forced_debug;
        } else if (hub_->accepted[peer].count(id_) && hub_->accepted[id_].count(peer) && hub_->started.count({id_, peer})) {
            si.state = 3;
        } else if (hub_->started.count({id_, peer})) {
            si.state = 1;
        }
        if (si.state == 3) {
            si.pop_remote = 0x00667261;  // "fra"
            si.pop_relay = 0x00616d73;   // "ams"
        }
        return si;
    }
    void close_session(uint64_t peer) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        hub_->closed.push_back({id_, peer});
    }
    std::string app_text() override { return "app id 480 (Spacewar)"; }
    bool set_rich_presence(const std::string& key, const std::string& value) override {  // (12.35)
        std::lock_guard<std::mutex> g(hub_->mu);
        if (!hub_->presence_ok) return false;
        if (value.empty()) hub_->presence[id_].erase(key);
        else hub_->presence[id_][key] = value;
        return true;
    }
    void clear_rich_presence() override {
        std::lock_guard<std::mutex> g(hub_->mu);
        hub_->presence[id_].clear();
    }
    bool take_join_request(uint64_t& friend_id, std::string& connect) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        auto& q = hub_->joins[id_];
        if (q.empty()) return false;
        friend_id = q.front().first;
        connect = q.front().second;
        q.pop_front();
        return true;
    }
    int send(uint64_t peer, const void* data, size_t len, bool reliable) override {
        (void)reliable;
        std::lock_guard<std::mutex> g(hub_->mu);
        if (hub_->send_result != 1) return hub_->send_result;
        hub_->started.insert({id_, peer});
        if (hub_->accepted[peer].count(id_) == 0) {  // the receiver has not accepted this sender yet
            ++hub_->dropped;
            return 1;
        }
        SteamMessage m;
        m.from = id_;
        m.data.assign(static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + len);
        hub_->boxes[peer].push_back(std::move(m));
        return 1;
    }
    void receive(std::vector<SteamMessage>& out, int max) override {
        std::lock_guard<std::mutex> g(hub_->mu);
        auto& box = hub_->boxes[id_];
        while (!box.empty() && max-- > 0) {
            out.push_back(std::move(box.front()));
            box.pop_front();
        }
    }
    int callbacks = 0, accepts = 0;

private:
    std::shared_ptr<MockSteamHub> hub_;
    uint64_t id_;
    std::string name_;
};

// 9.33: "Sync enemies and the Molded" (10.19, re7mp_enemysync.json: the box in the window, read by the Lua script)
static void test_enemy_sync(const fs::path& tmp) {
    const fs::path dir = tmp / "enemysync";
    fs::remove_all(dir);
    bool on = true;
    uint64_t seq = 99;
    CHECK(!read_enemy_sync(dir, on, seq));  // nothing there yet
    // a write creates the folder and the file, in the exact form the script's json.load_file reads
    CHECK(write_enemy_sync(dir, true, 1234567));
    CHECK(fs::exists(dir / "re7mp_enemysync.json") && !fs::exists(dir / "re7mp_enemysync.tmp"));
    CHECK(read_enemy_sync(dir, on, seq) && on && seq == 1234567);
    {
        std::ifstream in(dir / "re7mp_enemysync.json");
        std::stringstream ss;
        ss << in.rdbuf();
        CHECK(ss.str() == "{\"enemy_sync\":true,\"seq\":1234567}\n");
    }
    CHECK(write_enemy_sync(dir, false, 1234568));
    CHECK(read_enemy_sync(dir, on, seq) && !on && seq == 1234568);
    {
        std::ifstream in(dir / "re7mp_enemysync.json");
        std::stringstream ss;
        ss << in.rdbuf();
        CHECK(ss.str() == "{\"enemy_sync\":false,\"seq\":1234568}\n");
    }
    // sync: nothing is written when the file already says so (the script would be told again for nothing); a change gets a new number
    bool wrote = true;
    CHECK(sync_enemy_sync(dir, false, &wrote) && !wrote);
    CHECK(read_enemy_sync(dir, on, seq) && !on && seq == 1234568);
    CHECK(sync_enemy_sync(dir, true, &wrote) && wrote);
    uint64_t seq2 = 0;
    CHECK(read_enemy_sync(dir, on, seq2) && on && seq2 != 1234568 && seq2 > 1700000000000ULL);
    // a number that is not ahead of the old one (a clock that went back) is moved past it, so the script always sees something new
    CHECK(write_enemy_sync(dir, true, 99999999999999ULL));
    CHECK(sync_enemy_sync(dir, false, &wrote) && wrote);
    CHECK(read_enemy_sync(dir, on, seq) && !on && seq == 100000000000000ULL);
    // damaged files are refused, not guessed at
    write_text(dir / "re7mp_enemysync.json", "{\"enemy_sync\":\"yes\",\"seq\":1}");
    CHECK(!read_enemy_sync(dir, on, seq));
    write_text(dir / "re7mp_enemysync.json", "{\"enemy_sync\":1,\"seq\":1}");
    CHECK(!read_enemy_sync(dir, on, seq));
    write_text(dir / "re7mp_enemysync.json", "not json");
    CHECK(!read_enemy_sync(dir, on, seq));
    write_text(dir / "re7mp_enemysync.json", "{\"enemy_sync\":true}");
    CHECK(read_enemy_sync(dir, on, seq) && on && seq == 0);  // no counter: read as 0
    write_text(dir / "re7mp_enemysync.json", "{\"enemy_sync\":true,\"seq\":-5}");
    seq = 77;
    CHECK(read_enemy_sync(dir, on, seq) && on && seq == 0);  // a negative counter is read as 0, not as a huge number
    // a file that can't be read does not stop sync from writing a good one
    write_text(dir / "re7mp_enemysync.json", "not json");
    CHECK(sync_enemy_sync(dir, true, &wrote) && wrote);
    CHECK(read_enemy_sync(dir, on, seq) && on && seq > 1700000000000ULL);
    // the rename fails (the target is a folder, standing in for "the script has the file open"): the write says so and sync does not claim it
    {
        const fs::path blocked = tmp / "enemysync_blocked";
        fs::remove_all(blocked);
        fs::create_directories(blocked / "re7mp_enemysync.json" / "inside");
        CHECK(!write_enemy_sync(blocked, true, 1));
        bool w = true;
        CHECK(!sync_enemy_sync(blocked, true, &w) && !w);
        fs::remove_all(blocked);
    }
    // the engine's clean-up at start leaves the choice alone (it is the player's own standing choice)
    CHECK(write_enemy_sync(dir, true, 7));
    FileBridge(dir).clear_stale();
    CHECK(read_enemy_sync(dir, on, seq) && on && seq == 7);
}

// 12.4: the "Health bars above enemies" box file (re7mp_healthbars.json): same behaviour as the enemy sync file, under its own name and key
static void test_health_bars(const fs::path& tmp) {
    const fs::path dir = tmp / "hb";
    fs::create_directories(dir);
    bool on = false, wrote = false;
    uint64_t seq = 0;
    CHECK(!read_health_bars(dir, on, seq));  // nothing there yet
    CHECK(write_health_bars(dir, true, 1234567));
    CHECK(read_health_bars(dir, on, seq) && on && seq == 1234567);
    {
        std::ifstream f(dir / "re7mp_healthbars.json", std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        CHECK(ss.str() == "{\"health_bars\":true,\"seq\":1234567}\n");
    }
    CHECK(!fs::exists(dir / "re7mp_healthbars.tmp"));  // the temporary file is gone after the rename
    CHECK(!fs::exists(dir / "re7mp_enemysync.json"));  // and it never touches the enemy sync file
    CHECK(sync_health_bars(dir, true, &wrote) && !wrote);  // already says so: nothing written
    CHECK(sync_health_bars(dir, false, &wrote) && wrote);
    CHECK(read_health_bars(dir, on, seq) && !on && seq > 1700000000000ULL);
    CHECK(write_health_bars(dir, true, 99999999999999ULL));
    CHECK(sync_health_bars(dir, false, &wrote) && wrote);
    CHECK(read_health_bars(dir, on, seq) && !on && seq == 100000000000000ULL);  // a clock that went back still gives a new number
    write_text(dir / "re7mp_healthbars.json", "{\"health_bars\":\"yes\",\"seq\":1}");
    CHECK(!read_health_bars(dir, on, seq));  // a damaged or wrongly typed file is not read
    write_text(dir / "re7mp_healthbars.json", "{\"enemy_sync\":true,\"seq\":1}");
    CHECK(!read_health_bars(dir, on, seq));  // the other box's key is not this one
    write_text(dir / "re7mp_healthbars.json", "{\"health_bars\":true}");
    CHECK(read_health_bars(dir, on, seq) && on && seq == 0);
    write_text(dir / "re7mp_healthbars.json", "not json at all");
    CHECK(!read_health_bars(dir, on, seq));
    CHECK(sync_health_bars(dir, true, &wrote) && wrote);  // a damaged file is replaced
    CHECK(read_health_bars(dir, on, seq) && on);
    // 12.176: the boss bar has a file of its own; neither box touches the other's
    CHECK(!read_health_bars(dir, on, seq, kBossBar));
    CHECK(sync_health_bars(dir, false, &wrote, kBossBar) && wrote);
    CHECK(read_health_bars(dir, on, seq, kBossBar) && !on);
    CHECK(read_health_bars(dir, on, seq) && on);
    CHECK(sync_health_bars(dir, true, &wrote, kSpeedrun) && wrote && read_health_bars(dir, on, seq, kSpeedrun) && on && fs::exists(dir / "re7mp_speedrun.json"));  // 13.9994
    CHECK(write_health_bars(dir, true, 5, kBossBar));
    {
        std::ifstream f(dir / "re7mp_bossbar.json", std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        CHECK(ss.str() == "{\"boss_bar\":true,\"seq\":5}\n");
    }
}

// 12.31: the "When a player dies" choices (re7mp_death.json): same behaviour as the health-bars file, with three fields
static BalanceValues old_neutral() { return balance_from_old(true, 0, 0).v; }
static void test_balance_options(const fs::path& tmp) {  // (13.23, 13.55)
    {   // (13.115) how hard a choice is, and the question before a run is made easier
        balance_kept() = {};
        BalanceOptions o;
        o.on = true;
        for (int p = 0; p < 4; ++p) CHECK(balance_rank(balance_with_preset(o, p)) == p);  // (relaxed, 0, earns nothing)
        for (int p = 1; p < 4; ++p)
            for (int i = 0; i < kBalanceCount; ++i) {
                BalanceOptions h = balance_with_preset(o, p), e = h;
                h.v[i] = balance_clamp(i, h.v[i] + 5 * balance_harder(i));
                e.v[i] = balance_clamp(i, e.v[i] - 5 * balance_harder(i));
                CHECK(balance_rank(h) >= p);                       // one number harder: it keeps its place
                if (e.v[i] != balance_with_preset(o, p).v[i]) CHECK(balance_rank(e) < p);  // one easier: not this preset any more
            }
        BalanceOptions night = balance_with_preset(o, 3), two = balance_with_preset(o, 1), off = night, both = night;
        off.on = false, both.both = true;
        CHECK(balance_rank(off) == 0 && balance_rank(both) == 0);
        BalanceOptions old = two;  // the two-player preset as an earlier version had it
        old.v[kBalHits] = 80;
        CHECK(balance_rank(old) == 0);
        balance_kept() = {1, old.v};
        CHECK(balance_rank(old) == 1);
        old.v[kBalTakes] = 60;
        CHECK(balance_rank(old) == 0);  // changed by hand since: judged anew
        balance_kept() = {};
        const fs::path d = tmp / "run_now";
        const int64_t t = 1800000000;
        CHECK(!read_run_now(d, t).active);
        write_text(d / "re7mp_run.json", "{\"active\":true,\"rank\":3,\"at\":1800000000}");
        const RunNow run = read_run_now(d, t + 100);
        CHECK(run.active && run.rank == 3 && !read_run_now(d, t + 400).active);  // an old one is not about now
        CHECK(balance_lower_question(run, night).empty() && balance_lower_question(run, two).find("\"Two players\" from then on") != std::string::npos);
        CHECK(balance_lower_question(run, off).find("without a preset") != std::string::npos && balance_lower_question(RunNow{}, off).empty() && balance_lower_question(RunNow{true, 1}, night).empty());
        CHECK(sync_balance(d, night) && read_text(d / "re7mp_balance.json").find("\"rank\":3,") != std::string::npos);
        CHECK(sync_balance(d, two) && read_text(d / "re7mp_balance.json").find("\"rank\":1,") != std::string::npos);
    }
    const fs::path dir = tmp / "bal";
    BalanceOptions o;
    uint64_t seq = 0, seq2 = 0;
    bool wrote = false;
    CHECK(!o.on && o.preset == kBalanceRecommended && !balance_is_custom(o) && !read_balance(dir, o, seq));  // off unless asked for; the recommended preset waits
    o.on = true;
    CHECK(sync_balance(dir, o, &wrote) && wrote);
    BalanceOptions r;
    CHECK(read_balance(dir, r, seq) && r == o && seq > 0);
    CHECK(sync_balance(dir, o, &wrote) && !wrote);
    {
        std::ifstream f(balance_file(dir), std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        const std::string t = ss.str();
        auto in = [&](const char* w) { return t.find(w) != std::string::npos; };
        CHECK(in("\"name\":\"Two players (recommended)\"") && in("\"hits\":75") && in("\"ammo\":160") && in("\"team\":true") && in("\"enemies\":1,\"bosses\":1"));  // the last two: a script from before the presets
    }
    // the presets: inside the limits, each harder than the one before, and none of them "Custom"
    for (size_t k = 0; k < kBalancePresets.size(); ++k) {
        const BalanceOptions q = balance_with_preset(o, static_cast<int>(k));
        CHECK(q.on && !balance_is_custom(q) && balance_name(q) == kBalancePresets[k].name && balance_clean(q) == q && balance_preset_from(kBalancePresets[k].key) == static_cast<int>(k));
        if (k > 0) CHECK(q.v[kBalHits] < kBalancePresets[k - 1].v[kBalHits] && q.v[kBalTakes] > kBalancePresets[k - 1].v[kBalTakes] && q.v[kBalBossHits] < kBalancePresets[k - 1].v[kBalBossHits]);
        BalanceValues v{};
        CHECK(balance_values_from(balance_values_text(q.v), v) && v == q.v);
        CHECK(std::string(kBalancePresets[k].note).size() < 260);  // it has to fit its place on the page
    }
    // a number changed by hand
    o.v[kBalHits] = 80;
    CHECK(balance_is_custom(o) && balance_name(o) == "Custom" && sync_balance(dir, o, &wrote) && wrote && read_balance(dir, r, seq2) && r == o && seq2 > seq);
    CHECK(!balance_is_custom(balance_with_preset(o, o.preset)));
    // limits
    o.v[kBalHits] = 1; o.v[kBalMore] = 99; o.v[kBalPause] = -5; o.preset = 77;
    const BalanceOptions q = balance_clean(o);
    CHECK(q.v[kBalHits] == 40 && q.v[kBalMore] == 4 && q.v[kBalPause] == 0 && q.preset == kBalanceRecommended);
    int n = -1;
    CHECK(balance_parse(kBalHits, " 90 % ", n) && n == 90 && balance_parse(kBalHits, "9999999999", n) && n == 150 && balance_parse(kBalHits, "-3", n) && n == 40);
    n = 7;
    CHECK(!balance_parse(kBalHits, "", n) && !balance_parse(kBalHits, "a lot", n) && !balance_parse(kBalHits, "%", n) && !balance_parse(kBalHits, "1.5", n) && n == 7);
    BalanceValues v{};
    CHECK(!balance_values_from("", v) && !balance_values_from("75,125", v) && !balance_values_from("1,2,3,4,5,6,7,8,9,10,11,12", v) && !balance_values_from("75,x,75,100,1,50,70,125,85,100,125", v));
    // (13.63) the numbers of each boss: an older launcher's 11 keep the preset's for the bosses, so the preset stays the preset
    v = kBalancePresets[1].v;
    CHECK(balance_values_from("75,125,75,100,1,50,80,115,90,100,125", v) && balance_refresh(1, v) == kBalancePresets[1].v && balance_refresh(0, v) == v && balance_refresh(-1, v) == v && kBalanceFields[kBalanceBossCount - 1].hi == 200);
    // (13.998) the 23 numbers of 13.63 to 13.997: "ammo" was all three supplies; a preset stays that preset, and one of your own keeps its numbers
    v = kBalancePresets[1].v;
    CHECK(balance_values_from("75,125,75,108,1,50,80,115,90,105,160,100,100,100,100,150,100,100,100,160,120,100,100", v) && balance_refresh(1, v, true) == kBalancePresets[1].v && balance_refresh(1, v) == v);  // (13.9996: Mia was 100/100; changed once only)
    v[kBalHits] = 74;
    CHECK(balance_refresh(1, v, true) == v && kBalancePresets[1].v[kBalEachBoss] == 125 && kBalancePresets[1].v[kBalEachBoss + 1] == 125);
    v = kBalancePresets[1].v;
    CHECK(balance_values_from("71,125,75,108,1,50,80,115,90,105,90,100,100,100,100,150,100,100,100,160,120,100,100", v) && v[kBalHits] == 71 && v[kBalAmmo] == 90 && v[kBalHeal] == 90 && v[kBalCraft] == 90 && v[kBalShotgun] == 100 && v[kBalGrab] == 100 && v[kBalFriendly] == 0 && v[kBalBleed] == 40);
    {
        BalanceSaved s;
        CHECK(balance_saved_from("Friday nights|two|71,125,75,108,1,50,80,115,90,105,90,100,100,100,100,150,100,100,100,160,120,100,100", s) && s.name == "Friday nights" && s.v == v);
        for (const auto& pr : kBalancePresets) CHECK(pr.v[kBalHeal] == pr.v[kBalAmmo] && pr.v[kBalCraft] == pr.v[kBalAmmo] && balance_more_text(pr.v).empty());
        std::ofstream f(balance_file(dir), std::ios::binary | std::ios::trunc);
        f << "{\"on\":true,\"preset\":\"two\",\"hits\":70,\"ammo\":180,\"seq\":3}\n";
    }
    CHECK(read_balance(dir, r, seq) && r.v[kBalHeal] == 180 && r.v[kBalCraft] == 180 && r.v[kBalReviveHealth] == 30 && !r.both);
    r.both = true, r.v[kBalFriendly] = 40, r.v[kBalShotgun] = 150;
    CHECK(sync_balance(dir, r, &wrote) && wrote && read_balance(dir, o, seq) && o == r && o.both && balance_more_text(o.v) == " Also: shotgun rounds 150% of that, friendly fire 40%.");
    v = kBalancePresets[2].v;  // (13.86) saved before the speeds and Marguerite changed: still the preset
    v[kBalSpeed] = 110; v[kBalBossSpeed] = 105; v[kBalEachBoss + 4] = 100;
    CHECK(balance_refresh(2, v) == kBalancePresets[2].v && balance_refresh(1, v) == v);
    v = kBalancePresets[1].v;
    v[kBalHits] = 74;
    CHECK(balance_refresh(1, v) == v);  // a number of your own: all of them stay
    CHECK(balance_bosses_text(v) == "On top of that: Mia 125% as tough, hits 125%; Marguerite (old house) 150% as tough, hits 100%; Jack with the chainsaw 160% as tough, hits 120%.\n" && balance_bosses_text(old_neutral()).empty());
    {  // (13.107) the DLCs: at the end of the list, all at 100 in every preset; a line of an older launcher keeps them
        for (const auto& p : kBalancePresets) for (int k = kBalEachDlc; k < kBalanceCount; ++k) CHECK(p.v[k] == 100);
        CHECK(kBalEachDlc == kBalancePlayersCount && kBalEachDlc + 2 * kBalanceDlcs == kBalanceCount && std::string(kBalanceFields[kBalEachDlc].key) == "tough_nah" && std::string(kBalanceFields[kBalanceCount - 1].key) == "hard_njacks");
        BalanceValues d = kBalancePresets[1].v;
        d[kBalEachDlc + 2] = 180;
        std::string old_line = balance_values_text(kBalancePresets[2].v);
        for (int k = 0; k < 2 * kBalanceDlcs; ++k) old_line.erase(old_line.rfind(','));
        CHECK(balance_values_from(old_line, d) && d[kBalEachDlc + 2] == 180 && d[kBalReviveHealth] == 30 && d[kBalHeal] == kBalancePresets[2].v[kBalHeal]);
        CHECK(balance_bosses_text(d).find("Not a Hero: Lucas 180% as tough") != std::string::npos);
    }
    // (13.65) presets of your own
    BalanceOptions w = balance_with_preset(o, 1);
    w.on = true;
    balance_saved().clear();
    CHECK(!balance_save_as("Mine", w).empty());  // nothing changed yet
    w.v[kBalHits] = 71;
    CHECK(!balance_save_as("  ", w).empty() && !balance_save_as("custom", w).empty() && !balance_save_as("Hard", w).empty() && balance_saved().empty());
    CHECK(sync_balance(dir, w, &wrote) && wrote && balance_name(w) == "Custom");
    CHECK(balance_save_as("  Friday  |night\"s ", w).empty() && balance_name(w) == "Friday nights" && balance_saved().size() == 1);
    CHECK(sync_balance(dir, w, &wrote) && wrote && sync_balance(dir, w, &wrote) && !wrote);  // the new name is written, once
    BalanceSaved back;
    CHECK(balance_saved_from(balance_saved_text(balance_saved()[0]), back) && back.name == "Friday nights" && back.base == 1 && back.v == w.v);
    CHECK(!balance_saved_from("", back) && !balance_saved_from("x|two", back) && !balance_saved_from("x|two|1,2", back) && !balance_saved_from("|two|" + balance_values_text(w.v), back));
    w.v[kBalHits] = 66;
    CHECK(balance_save_as("friday nights", w).empty() && balance_saved().size() == 1 && balance_saved()[0].v[kBalHits] == 66);  // the same name: written over
    for (int i = 0; i < 30; ++i) { w.v[kBalPause] = i; balance_save_as("n" + std::to_string(i), w); }
    CHECK(balance_saved().size() == kBalanceSavedMax);
    balance_saved().clear();
    // what was chosen before the presets existed
    const BalanceOptions old = balance_from_old(true, 1, 2);
    CHECK(old.on && balance_is_custom(old) && !old.team && old.v[kBalHits] == 75 && old.v[kBalTakes] == 125 && old.v[kBalBossHits] == 55 && old.v[kBalBossTakes] == 150 && old.v[kBalStun] == 100 && old.v[kBalMore] == 0 && old.v[kBalAmmo] == 100);
    CHECK(balance_from_old(false, 1, 1) == BalanceOptions{});  // never switched on: the recommended preset
    CHECK(balance_from_old(true, 9, -1).v[kBalHits] == 100);
    {
        std::ofstream f(balance_file(dir), std::ios::binary | std::ios::trunc);
        f << "{\"on\":true,\"enemies\":2,\"bosses\":0,\"seq\":12}\n";
    }
    CHECK(read_balance(dir, r, seq) && seq == 12 && r.on && r.v[kBalHits] == 55 && r.v[kBalTakes] == 150 && r.v[kBalBossHits] == 100);
    CHECK(balance_old_step(100) == 0 && balance_old_step(75) == 1 && balance_old_step(50) == 2);
}
static void test_death_options(const fs::path& tmp) {
    const fs::path dir = tmp / "dw";
    fs::create_directories(dir);
    DeathOptions o, want;
    bool wrote = false;
    uint64_t seq = 0;
    CHECK(!read_death_options(dir, o, seq));  // nothing there yet
    want.death_mode = 3, want.hold = 2, want.auto_revives = true;
    CHECK(write_death_options(dir, want, 1234567));
    CHECK(read_death_options(dir, o, seq) && o == want && seq == 1234567);
    {
        std::ifstream f(dir / "re7mp_death.json", std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        CHECK(ss.str() == "{\"death_mode\":3,\"hold\":2,\"auto_revives\":true,\"seq\":1234567}\n");  // what the Lua script reads
    }
    CHECK(!fs::exists(dir / "re7mp_death.tmp"));        // the temporary file is gone after the rename
    CHECK(!fs::exists(dir / "re7mp_healthbars.json"));  // and it never touches the other boxes' files
    CHECK(sync_death_options(dir, want, &wrote) && !wrote);  // already says so: nothing written
    DeathOptions other = want;
    other.death_mode = 2;  // (12.53: was hold = 1; the hold is always 2 now, so the mode is the change here)
    CHECK(sync_death_options(dir, other, &wrote) && wrote);
    CHECK(read_death_options(dir, o, seq) && o == other && seq > 1700000000000ULL);
    other.auto_revives = false;
    CHECK(sync_death_options(dir, other, &wrote) && wrote);  // each field alone is a change
    CHECK(read_death_options(dir, o, seq) && !o.auto_revives);
    CHECK(write_death_options(dir, want, 99999999999999ULL));
    CHECK(sync_death_options(dir, other, &wrote) && wrote);
    CHECK(read_death_options(dir, o, seq) && o == other && seq == 100000000000000ULL);  // a clock that went back still gives a new number
    // out-of-range values (a hand-edited re7mp.ini) never reach the script
    DeathOptions bad;
    bad.death_mode = 9, bad.hold = 0, bad.auto_revives = true;
    CHECK(death_options_clean(bad) == (DeathOptions{4, 2, true}));
    CHECK(death_options_clean(DeathOptions{1, 2, true}) == (DeathOptions{4, 2, true}));  // (13.17) Independent is gone: a saved 1 is the default now
    CHECK(write_death_options(dir, bad, 5) && read_death_options(dir, o, seq) && o.death_mode == 4 && o.hold == 2 && o.auto_revives);
    // (12.53, 4 Dec: "get rid of the 1hp option") the old "at 1 health" choice from an older re7mp.ini comes out as full health
    CHECK(death_options_clean(DeathOptions{3, 1, false}).hold == 2 && DeathOptions{}.hold == 2);
    write_text(dir / "re7mp_death.json", "{\"death_mode\":\"three\",\"seq\":1}");
    CHECK(!read_death_options(dir, o, seq));  // a wrongly typed file is not read
    write_text(dir / "re7mp_death.json", "{\"health_bars\":true,\"seq\":1}");
    CHECK(!read_death_options(dir, o, seq));  // the other box's key is not this one
    write_text(dir / "re7mp_death.json", "{\"death_mode\":2}");
    CHECK(read_death_options(dir, o, seq) && o.death_mode == 2 && o.hold == 2 && !o.auto_revives && seq == 0);  // missing fields keep the defaults
    write_text(dir / "re7mp_death.json", "{\"death_mode\":7,\"hold\":5,\"seq\":3}");
    CHECK(read_death_options(dir, o, seq) && o.death_mode == 4 && o.hold == 2 && seq == 3);  // out of range on the way in: the defaults
    write_text(dir / "re7mp_death.json", "not json at all");
    CHECK(!read_death_options(dir, o, seq));
    CHECK(sync_death_options(dir, want, &wrote) && wrote);  // a damaged file is replaced
    CHECK(read_death_options(dir, o, seq) && o == want);
}

static void test_steam_helpers() {
    uint64_t id = 0;
    std::string why;
    CHECK(steam64_from_account(759758082) == 76561198720023810ULL && account_from_steam64(76561198720023810ULL) == 759758082u);
    CHECK(steam64_from_account(0) == 0 && account_from_steam64(5) == 0 && account_from_steam64(1) == 0);
    CHECK(parse_steam_id_text("76561198720023810", id) && id == 76561198720023810ULL);
    CHECK(parse_steam_id_text("  76561198720023810\r\n", id) && id == 76561198720023810ULL);  // spaces and a line end are ignored
    CHECK(parse_steam_id_text("759758082", id) && id == 76561198720023810ULL);                     // the short account number Steam logs show
    CHECK(parse_steam_id_text("https://steamcommunity.com/profiles/76561198720023810/", id) && id == 76561198720023810ULL);
    CHECK(parse_steam_id_text("re7mp1;s=76561198720023810;a=1.2.3.4:27015;p=6;n=Jonny", id) && id == 76561198720023810ULL);  // an invite line
    CHECK(!parse_steam_id_text("re7mp1;a=1.2.3.4:27015", id, &why) && why.find("no Steam ID") != std::string::npos);
    CHECK(!parse_steam_id_text("", id, &why) && why == "empty");
    CHECK(!parse_steam_id_text("hello", id, &why) && !why.empty());
    CHECK(!parse_steam_id_text("76561100000000000", id, &why) && why.find("7656119") != std::string::npos);  // 17 digits, but not a player's ID
    CHECK(!parse_steam_id_text("12345678901234567890123", id));
    CHECK(!parse_steam_id_text("0", id));
    // who hosts: the lower Steam ID, and the two players agree without talking
    CHECK(steam_i_host(76561198000000001ULL, 76561198720023810ULL) && !steam_i_host(76561198720023810ULL, 76561198000000001ULL));
    CHECK(!steam_i_host(5, 5));
    // the name in Steam's login file
    const std::string vdf =
        "\"users\"\n{\n\t\"76561198111111111\"\n\t{\n\t\t\"AccountName\"\t\t\"oldlogin\"\n\t\t\"PersonaName\"\t\t\"Other One\"\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n"
        "\t\"76561198720023810\"\n\t{\n\t\t\"AccountName\"\t\t\"jonnylogin\"\n\t\t\"PersonaName\"\t\t\"Jonny\"\n\t\t\"MostRecent\"\t\t\"1\"\n\t}\n}\n";
    CHECK(parse_loginusers_persona(vdf, 76561198720023810ULL) == "Jonny");
    CHECK(parse_loginusers_persona(vdf, 76561198111111111ULL) == "Other One");
    CHECK(parse_loginusers_persona(vdf, 76561198999999999ULL).empty() && parse_loginusers_persona("", 76561198720023810ULL).empty());
    const std::string vdf2 = "\"users\"\n{\n\t\"76561198720023810\"\n\t{\n\t\t\"AccountName\"\t\t\"onlylogin\"\n\t}\n}\n";  // no persona: the login name
    CHECK(parse_loginusers_persona(vdf2, 76561198720023810ULL) == "onlylogin");
}

// (12.35) The name in the "Your name" box (the Steam name until the player types their own), the login-file helpers behind it, and Steam's own invites:
// the friends list status and "Join Game" line a hosting link publishes, and what happens to them as the friend comes and goes.
static void test_steam_names_and_invites() {
    // --- the name box
    CHECK(clean_player_name("  Jonny\t ") == "Jonny" && clean_player_name("").empty());
    CHECK(clean_player_name(std::string(40, 'a')).size() == kPlayerNameMaxBytes);
    std::string accents;  // 11 plain letters, then 2-byte characters: a cut at 24 would land inside one, so it backs off to 23
    accents.assign(11, 'a');
    for (int i = 0; i < 10; ++i) accents += "\xC3\xA9";
    CHECK(clean_player_name(accents).size() == 23);
    CHECK(name_still_auto("", "Jonny", "") && name_still_auto("Player", "Jonny", "") && name_still_auto("Jonny", "Jonny", ""));
    CHECK(name_still_auto("Old Steam Name", "New Steam Name", "Old Steam Name"));  // a Steam name that changed since is followed
    CHECK(!name_still_auto("Bob", "Jonny", "") && !name_still_auto("Bob", "", ""));
    CHECK(name_auto_from_ini("1", "Bob", "Jonny", "") && !name_auto_from_ini("0", "Jonny", "Jonny", ""));  // the player's own word wins
    CHECK(!name_auto_from_ini("", "Bob", "Jonny", ""));      // an ini from before 12.35 with a typed name: kept
    CHECK(name_auto_from_ini("", "Player", "Jonny", "") && name_auto_from_ini("", "", "Jonny", ""));  // ...and with the old default: automatic
    CHECK(name_for_box(true, "Bob", "Jonny") == "Jonny" && name_for_box(false, "Bob", "Jonny") == "Bob");
    CHECK(name_for_box(true, "Bob", "") == "Bob" && name_for_box(true, "", "") == "Player" && name_for_box(false, "", "Jonny") == "Jonny");
    // --- Steam's login file
    const std::string vdf =
        "\"users\"\n{\n\t\"76561198111111111\"\n\t{\n\t\t\"AccountName\"\t\t\"oldlogin\"\n\t\t\"PersonaName\"\t\t\"Other One\"\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n"
        "\t\"76561198720023810\"\n\t{\n\t\t\"AccountName\"\t\t\"jonnylogin\"\n\t\t\"PersonaName\"\t\t\"Jonny\"\n\t\t\"MostRecent\"\t\t\"1\"\n\t}\n}\n";
    CHECK(parse_loginusers_most_recent(vdf) == 76561198720023810ULL);
    CHECK(parse_loginusers_most_recent("") == 0 && parse_loginusers_most_recent("\"users\"\n{\n}\n") == 0);
    const std::string none = "\"users\"\n{\n\t\"76561198111111111\"\n\t{\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n}\n";
    CHECK(parse_loginusers_most_recent(none) == 76561198111111111ULL);  // (12.72) nobody is marked: the first account is taken
    const std::string login_only = "\"users\"\n{\n\t\"76561198720023810\"\n\t{\n\t\t\"AccountName\"\t\t\"onlylogin\"\n\t}\n}\n";
    CHECK(parse_loginusers_persona(login_only, 76561198720023810ULL) == "onlylogin");           // (as before, for a log line)
    CHECK(parse_loginusers_persona(login_only, 76561198720023810ULL, false).empty());           // but never the login name for a name box
    CHECK(parse_loginusers_persona(vdf, 76561198720023810ULL, false) == "Jonny");

    // --- Steam's own invites
    const uint64_t A = 76561198000000001ULL, B = 76561198720023810ULL;
    auto hub = std::make_shared<MockSteamHub>();
    std::string err, st;
    Invite mine;
    mine.steam_id = A;
    mine.protocol = static_cast<int>(kProtocolVersion);
    mine.name = "Alice";
    auto ta = SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), B, err);
    CHECK(ta != nullptr);
    using Clock = SteamTransport::Clock;
    const Clock::time_point t0 = Clock::now();
    std::chrono::milliseconds off(0);
    ta->set_clock_for_tests([&] { return t0 + off; });
    uint8_t buf[64];
    CHECK(hub->presence[A].empty());                    // nothing is published until the engine asks (a plain 2-player link is as before)
    ta->recv(buf, sizeof(buf), 0);
    CHECK(hub->presence[A].empty());
    ta->set_presence(make_invite(mine));
    ta->recv(buf, sizeof(buf), 0);
    CHECK(hub->presence[A]["status"].find("waiting for a friend") != std::string::npos);
    Invite seen;
    CHECK(parse_invite(hub->presence[A]["connect"], seen) && seen.steam_id == A && seen.name == "Alice" && seen.protocol == 6);
    bool said = false;
    while (ta->take_status(st)) said = said || st.find("Join Game") != std::string::npos;
    CHECK(said);
    // the friend connects: the line is taken away (a full game is not offered), the status says so
    auto tb = SteamTransport::create(std::make_unique<MockSteamApi>(hub, B, "Bob"), A, err);
    CHECK(tb != nullptr);
    CHECK(tb->send("hi", 2));
    CHECK(ta->recv(buf, sizeof(buf), 20) == 2 && ta->connected());
    CHECK(hub->presence[A]["status"].find("playing together") != std::string::npos && hub->presence[A].count("connect") == 0);
    // the friend goes quiet: waiting again, the line is back
    off += std::chrono::milliseconds(SteamTransport::kLostAfterMs + 2000);
    ta->recv(buf, sizeof(buf), 0);
    CHECK(!ta->connected() && hub->presence[A]["status"].find("waiting for a friend") != std::string::npos && hub->presence[A].count("connect") == 1);
    CHECK(tb->send("back", 4));
    CHECK(ta->recv(buf, sizeof(buf), 20) == 4 && ta->connected() && hub->presence[A].count("connect") == 0);
    // a "Join Game" that reaches an exe that is already linked is logged and dropped
    {
        std::lock_guard<std::mutex> g(hub->mu);
        hub->joins[A].push_back({B, make_invite(mine)});
    }
    ta->recv(buf, sizeof(buf), 0);
    bool told = false;
    while (ta->take_status(st)) told = told || (st.find("already running") != std::string::npos && st.find(std::to_string(B)) != std::string::npos);
    CHECK(told && ta->joins_ignored() == 1);
    // the link ends: the friends list stops offering it
    ta.reset();
    CHECK(hub->presence[A].empty());

    // a steam_api64.dll without rich presence: the link works, the log says why "Join Game" is missing, once
    hub->presence_ok = false;
    auto tc = SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), B, err);
    CHECK(tc != nullptr);
    tc->set_presence(make_invite(mine));
    tc->recv(buf, sizeof(buf), 0);
    tc->recv(buf, sizeof(buf), 0);
    int complaints = 0;
    while (tc->take_status(st)) complaints += st.find("could not set your Steam status") != std::string::npos ? 1 : 0;
    CHECK(complaints == 1 && hub->presence[A].empty());
    CHECK(tb->send("still works", 11) && tc->recv(buf, sizeof(buf), 20) == 11);
}

static void test_steam_transport() {
    const uint64_t A = 76561198000000001ULL, B = 76561198720023810ULL, C = 76561198333333333ULL;
    auto hub = std::make_shared<MockSteamHub>();
    std::string err;
    std::string st;
    // refusals
    CHECK(!SteamTransport::create(nullptr, B, err) && !err.empty());
    CHECK(!SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), 0, err) && err.find("Steam ID") != std::string::npos);
    CHECK(!SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), 12345, err));
    CHECK(!SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), A, err) && err.find("OTHER") != std::string::npos);
    hub->init_ok = false;
    CHECK(!SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), B, err) && err == "Steam is not running");
    hub->init_ok = true;
    CHECK(!SteamTransport::create(std::make_unique<MockSteamApi>(hub, 0, "nobody"), B, err) && err.find("nobody is signed in") != std::string::npos);

    // two players; Alice (lower ID) starts first and sends before Bob has accepted her: those messages are lost, then it works
    auto ta = SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), B, err);
    CHECK(ta != nullptr);
    CHECK(ta->take_status(st) && st.find("signed in as Alice") != std::string::npos && st.find("you host") != std::string::npos &&
          st.find("app id 480 (Spacewar)") != std::string::npos);
    uint8_t buf[64];
    CHECK(ta->hellos_sent() == 1 && hub->dropped == 1);  // (10.13) the hello that starts the session went out at once; Bob has not accepted it yet
    CHECK(ta->send("early", 5));  // (true: Steam does not tell the sender)
    CHECK(hub->dropped == 2);
    auto tb = SteamTransport::create(std::make_unique<MockSteamApi>(hub, B, "Bob"), A, err);
    CHECK(tb != nullptr && tb->take_status(st) && st.find("they host") != std::string::npos);
    CHECK(tb->recv(buf, sizeof(buf), 0) == 0);  // nothing yet: "early" was dropped
    CHECK(!ta->connected() && !tb->connected());
    CHECK(ta->send("hello bob", 9));
    CHECK(tb->recv(buf, sizeof(buf), 20) == 9 && std::memcmp(buf, "hello bob", 9) == 0);
    CHECK(tb->connected() && !ta->connected());
    CHECK(tb->take_status(st) && st.find("connected to the other player") != std::string::npos);
    CHECK(tb->send("hello alice", 11));
    CHECK(ta->recv(buf, sizeof(buf), 20) == 11 && std::memcmp(buf, "hello alice", 11) == 0 && ta->connected());
    // datagrams stay whole and in order
    for (int i = 0; i < 5; ++i) CHECK(ta->send(&i, sizeof(i)));
    for (int i = 0; i < 5; ++i) {
        int v = -1;
        CHECK(tb->recv(&v, sizeof(v), 20) == sizeof(v) && v == i);
    }
    CHECK(tb->recv(buf, sizeof(buf), 5) == 0);  // nothing left; the wait of 5 ms returns 0
    // a message too big for the caller's buffer is dropped, the next one is fine
    std::vector<uint8_t> big(100, 7);
    CHECK(ta->send(big.data(), big.size()));
    CHECK(ta->send("ok", 2));
    CHECK(tb->recv(buf, 8, 20) == 2);
    // a stranger is ignored, counted and told once; the friend's messages still arrive
    auto stranger = std::make_unique<MockSteamApi>(hub, C, "Carl");
    stranger->accept_session(A);
    {
        std::lock_guard<std::mutex> g(hub->mu);
        hub->accepted[A].insert(C);
    }
    CHECK(stranger->send(A, "x", 1, true) == 1 && stranger->send(A, "y", 1, true) == 1);
    CHECK(ta->recv(buf, sizeof(buf), 5) == 0 && ta->strays() == 2);
    int told = 0;
    while (ta->take_status(st)) if (st.find("was ignored") != std::string::npos) ++told;
    CHECK(told == 1);
    // lost and back, with a clock the test moves
    auto t0 = SteamTransport::Clock::now();
    auto fake_now = std::make_shared<SteamTransport::Clock::time_point>(t0);
    ta->set_clock_for_tests([fake_now] { return *fake_now; });
    tb->send("ping", 4);
    CHECK(ta->recv(buf, sizeof(buf), 5) == 4 && ta->connected());
    *fake_now = t0 + std::chrono::seconds(11);
    CHECK(ta->recv(buf, sizeof(buf), 0) == 0 && !ta->connected());
    bool lost = false;
    while (ta->take_status(st)) if (st.find("nothing from the other player for 10 s") != std::string::npos) lost = true;
    CHECK(lost);
    tb->send("back", 4);
    CHECK(ta->recv(buf, sizeof(buf), 5) == 4 && ta->connected());
    bool back = false;
    while (ta->take_status(st)) if (st.find("is back") != std::string::npos) back = true;
    CHECK(back);
    // the relay going down and up is told
    *fake_now = t0 + std::chrono::seconds(12);
    hub->relay = 3;
    ta->recv(buf, sizeof(buf), 0);
    *fake_now = t0 + std::chrono::seconds(13);
    hub->relay = 100;
    ta->recv(buf, sizeof(buf), 0);
    std::string all;
    while (ta->take_status(st)) all += st + "|";
    CHECK(all.find("relay network is connecting (3)") != std::string::npos && all.find("relay network is ready (100)") != std::string::npos);
    CHECK(ta->relay_status() == 100);
    // a failing send is reported once and counted
    hub->send_result = 2;
    CHECK(!ta->send("a", 1) && !ta->send("b", 1) && ta->send_failures() == 2);
    int fails = 0;
    while (ta->take_status(st)) if (st.find("sending failed") != std::string::npos) ++fails;
    CHECK(fails == 1);
    hub->send_result = 1;
    CHECK(ta->send("c", 1));
    CHECK(!ta->send("", 0));
}

// (10.13) The link starts itself: hellos, the session's state in the log, the hint when nothing comes, and the session closed on stop.
static void test_steam_hello() {
    const uint64_t A = 76561198000000001ULL, B = 76561198720023810ULL;
    using Clock = SteamTransport::Clock;
    std::string err, st;
    uint8_t buf[64];
    const Clock::time_point t0 = Clock::now();

    // Two ends that never send anything of their own (the game is not running yet) still find each other.
    {
        auto hub = std::make_shared<MockSteamHub>();
        auto ta = SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), B, err);
        auto tb = SteamTransport::create(std::make_unique<MockSteamApi>(hub, B, "Bob"), A, err);
        CHECK(ta && tb);
        auto now = std::make_shared<Clock::time_point>(t0);
        ta->set_clock_for_tests([now] { return *now; });
        tb->set_clock_for_tests([now] { return *now; });
        CHECK(ta->recv(buf, sizeof(buf), 0) == 0 && ta->connected());  // Bob's hello (sent when he started) reached Alice, who had accepted him
        CHECK(tb->recv(buf, sizeof(buf), 0) == 0 && tb->connected());  // her answer reached Bob
        CHECK(ta->hellos_seen() == 1 && tb->hellos_seen() >= 1);
        bool told = false;
        while (ta->take_status(st)) if (st.find("connected to the other player") != std::string::npos) told = true;
        CHECK(told);
        // a hello never reaches the engine: nothing to read, and a real packet of the same size does
        CHECK(ta->recv(buf, sizeof(buf), 0) == 0);
        CHECK(tb->send("12345678", 8) && ta->recv(buf, sizeof(buf), 5) == 8 && std::memcmp(buf, "12345678", 8) == 0);
        // quiet keepalive: one hello after 4 s of silence, none while packets flow
        const uint64_t before = ta->hellos_sent();
        *now = t0 + std::chrono::milliseconds(3000);
        ta->recv(buf, sizeof(buf), 0);
        CHECK(ta->hellos_sent() == before);
        *now = t0 + std::chrono::milliseconds(4500);
        tb->send("x", 1);  // (keeps Bob heard, so Alice does not call the link lost)
        ta->recv(buf, sizeof(buf), 0);
        CHECK(ta->hellos_sent() == before + 1);
        // closing the link closes the session, so the next start is a clean one
        ta.reset();
        CHECK(hub->closed.size() == 1 && hub->closed[0].first == A && hub->closed[0].second == B);
    }

    // Nobody answers: a hello every second, the session's state when it changes, and one hint after 20 s (then once a minute, five times at most).
    {
        auto hub = std::make_shared<MockSteamHub>();
        auto ta = SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), B, err);
        CHECK(ta != nullptr);
        auto now = std::make_shared<Clock::time_point>(t0);
        ta->set_clock_for_tests([now] { return *now; });
        // (created with the real clock; the test clock starts a little later, so the first poll is already "due")
        std::string all;
        for (int sec = 1; sec <= 5; ++sec) {
            *now = t0 + std::chrono::milliseconds(1000 * sec + 20);
            ta->recv(buf, sizeof(buf), 0);
        }
        CHECK(ta->hellos_sent() >= 5 && ta->hellos_sent() <= 7);
        while (ta->take_status(st)) all += st + "|";
        CHECK(all.find("session with the other player is connecting") != std::string::npos);
        CHECK(all.find("nothing has come from") == std::string::npos);  // not yet
        int told = 0;
        for (const char* needle : {"session with the other player is connecting"}) {
            size_t pos = 0;
            while ((pos = all.find(needle, pos)) != std::string::npos) { ++told; pos += 5; }
        }
        CHECK(told == 1);  // the same state is told once, not every poll
        // Steam gives up on the route: the reason is in the log
        hub->forced_state = 5;
        hub->forced_reason = 1002;
        hub->forced_debug = "timed out";
        *now = t0 + std::chrono::seconds(6);
        ta->recv(buf, sizeof(buf), 0);
        all.clear();
        while (ta->take_status(st)) all += st + "|";
        CHECK(all.find("failed here") != std::string::npos && all.find("[reason 1002: timed out]") != std::string::npos);
        hub->forced_state = -1;
        *now = t0 + std::chrono::seconds(21);
        ta->recv(buf, sizeof(buf), 0);
        all.clear();
        while (ta->take_status(st)) all += st + "|";
        CHECK(all.find("nothing has come from " + std::to_string(B) + " after 2") != std::string::npos);  // (20 or 21 s: the link was made a moment after t0)
        CHECK(all.find("YOUR Steam ID (" + std::to_string(A) + ")") != std::string::npos && all.find("still trying to reach them") != std::string::npos);
        *now = t0 + std::chrono::seconds(30);
        ta->recv(buf, sizeof(buf), 0);
        all.clear();
        while (ta->take_status(st)) all += st + "|";
        CHECK(all.find("nothing has come from") == std::string::npos);  // once a minute, not every poll
        *now = t0 + std::chrono::seconds(82);
        ta->recv(buf, sizeof(buf), 0);
        all.clear();
        while (ta->take_status(st)) all += st + "|";
        CHECK(all.find("nothing has come from") != std::string::npos);
    }

    // A connected session is told with its relay and the other side's data centre.
    {
        auto hub = std::make_shared<MockSteamHub>();
        auto ta = SteamTransport::create(std::make_unique<MockSteamApi>(hub, A, "Alice"), B, err);
        auto tb = SteamTransport::create(std::make_unique<MockSteamApi>(hub, B, "Bob"), A, err);
        auto now = std::make_shared<Clock::time_point>(t0);
        ta->set_clock_for_tests([now] { return *now; });
        tb->set_clock_for_tests([now] { return *now; });
        ta->recv(buf, sizeof(buf), 0);
        tb->recv(buf, sizeof(buf), 0);
        *now = t0 + std::chrono::milliseconds(700);
        ta->recv(buf, sizeof(buf), 0);
        std::string all;
        while (ta->take_status(st)) all += st + "|";
        CHECK(all.find("session with the other player is connected, through the ams relay (their side: fra)") != std::string::npos);
    }
    CHECK(pop_text(0x00667261) == "fra" && pop_text(0) == "" && std::string(session_state_words(3)) == "connected");
}

static void test_steam_engines(const fs::path& tmp) {
    const uint64_t A = 76561198000000001ULL, B = 76561198720023810ULL;
    auto hub = std::make_shared<MockSteamHub>();
    Engine a, b;
    Config ca, cb;
    ca.data_dir = tmp / "sa";
    cb.data_dir = tmp / "sb";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::SteamJoin;  // both are WRONG on purpose: Alice has the lower Steam ID so she hosts, whatever the window guessed
    cb.transport = Transport::SteamHost;
    ca.peer_steam_id = B;
    cb.peer_steam_id = A;
    ca.steam_api = [hub, A] { return std::make_unique<MockSteamApi>(hub, A, "Alice"); };
    cb.steam_api = [hub, B] { return std::make_unique<MockSteamApi>(hub, B, "Bob"); };
    ca.name = "Alice";
    cb.name = "Bob";
    std::string err;
    CHECK(a.start(ca, err));
    CHECK(b.start(cb, err));
    FakeGames games;
    games.add(ca.data_dir, 10.0, 10.0);
    games.add(cb.data_dir, -50.0, 70.0);
    CHECK(wait_for([&] { return a.status().peer_active && b.status().peer_active && a.status().remote_name == "Bob" && b.status().remote_name == "Alice"; }));
    CHECK(wait_for([&] { std::string t; return json_str(read_text(ca.data_dir / "re7mp_in.json"), "role", t) && t == "host" && json_str(read_text(cb.data_dir / "re7mp_in.json"), "role", t) && t == "join"; }));
    auto sa = a.status(), sb = b.status();
    std::printf("  steam: A(%s) sees B(%s) at x=%.2f z=%.2f; B sees A at x=%.2f z=%.2f\n", sa.remote_name.c_str(), sb.remote_name.c_str(), sa.rx, sa.rz, sb.rx, sb.rz);
    CHECK(sa.peer_active && sb.peer_active);
    CHECK(sa.remote_name == "Bob" && sb.remote_name == "Alice");
    CHECK(std::fabs(sa.rx - (-50.0)) < 2 && std::fabs(sa.rz - 70.0) < 0.1);
    CHECK(std::fabs(sb.rx - 10.0) < 2 && std::fabs(sb.rz - 10.0) < 0.1);
    std::string role_a, role_b;
    CHECK(json_str(read_text(ca.data_dir / "re7mp_in.json"), "role", role_a) && role_a == "host");
    CHECK(json_str(read_text(cb.data_dir / "re7mp_in.json"), "role", role_b) && role_b == "join");
    std::string tr;
    CHECK(json_str(read_text(ca.data_dir / "re7mp_in.json"), "transport", tr) && tr == "tcp");  // (the script treats the Steam link as the reliable, ordered one it was written for)
    auto loga = a.drain_log();
    CHECK(count_lines(loga, "over Steam's relay to Steam ID") == 1 && count_lines(loga, "connected to the other player through Steam's relay") == 1);
    games.stop();
    a.stop();
    b.stop();

    // reports, never crashes: no Steam interface in this build, a Steam that does not start, no friend named
    Engine c;
    Config bad;
    bad.data_dir = tmp / "sbad";
    bad.mode = Mode::Network;
    bad.transport = Transport::SteamJoin;
    bad.peer_steam_id = A;
    CHECK(!c.start(bad, err) && err.find("not available") != std::string::npos);
    hub->init_ok = false;
    bad.steam_api = [hub, B] { return std::make_unique<MockSteamApi>(hub, B, "Bob"); };
    CHECK(!c.start(bad, err) && err == "Steam is not running");
    hub->init_ok = true;
    bad.peer_steam_id = 0;
    CHECK(!c.start(bad, err) && err.find("Steam ID") != std::string::npos);
}

// (13.95) LOCAL CO-OP FOR 3 AND 4: four engines over the link in memory (local_link.hpp), no Steam and no socket. Everybody hears of everybody, in the order they came.
static void test_local_link(const fs::path& tmp) {
    auto hub = std::make_shared<LocalLinkHub>();
    Engine e[kLocalMax + 1];
    std::string err;
    FakeGames games;
    for (int p = 1; p <= kLocalMax; ++p) {
        Config c;
        c.data_dir = tmp / ("ll" + std::to_string(p));
        c.mode = Mode::Network;
        c.transport = p == 1 ? Transport::SteamHost : Transport::SteamJoin;
        c.lobby4 = p == 1;
        c.peer_steam_id = p == 1 ? 0 : local_link_id(1);
        c.name = p == 1 ? "Ana" : "Player " + std::to_string(p);
        c.steam_api = [hub, p, n = c.name] { return std::make_unique<LocalLink>(hub, p, n); };
        CHECK(e[p].start(c, err));
        CHECK(p == 1 || wait_for([&] { return e[1].status().lobby_rows.size() == static_cast<size_t>(p); }));
        games.add(c.data_dir, 100.0 * p, 10.0);
    }
    const auto lists_all = [&](int p) {  // everybody's file names the others who are not in its re7mp_in.json
        const std::string t = read_text(tmp / ("ll" + std::to_string(p)) / "re7mp_peers_in.json");
        for (int q = 2; q <= kLocalMax; ++q) if ((t.find("\"slot\":" + std::to_string(q) + ",") != std::string::npos) != (q != p && !(p == 1 && q == 2))) return false;
        return e[p].status().peer_active && e[p].status().lobby_rows.size() == static_cast<size_t>(kLocalMax) && e[p].status().remote_name == (p == 1 ? "Player 2" : "Ana");
    };
    CHECK(wait_for([&] { for (int p = 1; p <= kLocalMax; ++p) if (!lists_all(p)) return false; return true; }));
    for (int p = 1; p <= kLocalMax; ++p) {
        const Status st = e[p].status();
        const std::string others = read_text(tmp / ("ll" + std::to_string(p)) / "re7mp_peers_in.json");
        CHECK(st.peer_active && st.i_am_host == (p == 1) && st.lobby_rows.size() == static_cast<size_t>(kLocalMax));
        CHECK(st.remote_name == (p == 1 ? "Player 2" : "Ana"));
        for (int q = 2; q <= kLocalMax; ++q)
            CHECK((others.find("\"slot\":" + std::to_string(q) + ",\"name\":\"Player " + std::to_string(q) + "\"") != std::string::npos) == (q != p && !(p == 1 && q == 2)));
    }
    e[4].stop();  // one leaves, the rest go on
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(e[1].status().peer_active && e[3].status().peer_active);
    games.stop();
    for (int p = 3; p >= 1; --p) e[p].stop();
    CHECK(hub->boxes.empty());
    CHECK(is_local_link_id(local_link_id(4)) && !is_local_link_id(76561198000000101ULL));
}

// ---- (13.26) 4-player lobby step 2: three engines over the mock Steam. The host (switch on, no friend named) opens a lobby, two friends
// join; every exe writes the players beyond its re7mp_in.json one into re7mp_peers_in.json, with the right slot, name and place.
// (13.9996) THE LOBBY OVER AN IP ADDRESS: real sockets on 127.0.0.1, the host names nobody. Four players, a fifth turned away, a joiner who restarts, a kick.
// (13.110) The link breaks while messages are on their way: afterwards they arrive once each and IN ORDER, the old ones before the new ones.
static void test_order_after_reconnect(const fs::path& tmp) {
    constexpr uint16_t kPort = 28996;
    Config ch, cj;
    ch.data_dir = tmp / "order_host", cj.data_dir = tmp / "order_join";
    ch.mode = cj.mode = Mode::Network;
    ch.ip_lobby = cj.ip_lobby = true;
    ch.transport = Transport::TcpHost, cj.transport = Transport::TcpJoin;
    cj.peer_host = "127.0.0.1";
    ch.listen_port = ch.peer_port = cj.listen_port = cj.peer_port = kPort;
    ch.name = "Hosty", cj.name = "Joiny";
    std::string err;
    auto host = std::make_unique<Engine>();
    Engine join;
    CHECK(host->start(ch, err) && join.start(cj, err));
    FakeGames games;
    games.add(ch.data_dir, 10.0, 10.0);
    games.add(cj.data_dir, 20.0, 10.0);
    CHECK(wait_for([&] { return host->status().peer_active && join.status().peer_active; }));
    MsgList list;
    uint32_t id = 0;
    auto say = [&](int n, int every_ms) {
        for (int i = 0; i < n; ++i) {
            ++id;
            list.push_back({id, 2, std::to_string(id)});
            write_msgs(cj.data_dir, list);
            std::this_thread::sleep_for(milliseconds(every_ms));
        }
    };
    host.reset();  // gone, with whatever was on its way
    say(10, 120);
    host = std::make_unique<Engine>();
    CHECK(host->start(ch, err));
    say(30, 80);  // ... and it goes on while the link comes back
    std::vector<std::string> got;
    for (int ms = 0; ms < 20000 && got.size() < 40; ms += 100) {
        std::this_thread::sleep_for(milliseconds(100));
        got = inbox_payloads(ch.data_dir, 2);
    }
    bool ordered = got.size() == 40;
    for (size_t i = 0; i < got.size(); ++i) ordered = ordered && got[i] == std::to_string(i + 1);
    if (!ordered) { std::printf("  order after a reconnect (%d):", static_cast<int>(got.size())); for (const auto& s : got) std::printf(" %s", s.c_str()); std::printf("\n"); }
    CHECK(ordered);
    games.stop();
}

static void test_ip_lobby(const fs::path& tmp) {
    constexpr uint16_t kPort = 28991;
    Engine e[6];
    std::string err;
    auto conf = [&](int p) {
        Config c;
        c.data_dir = tmp / ("ip" + std::to_string(p));
        c.mode = Mode::Network;
        c.ip_lobby = true;
        c.transport = p == 1 ? Transport::TcpHost : Transport::TcpJoin;
        c.peer_host = "127.0.0.1";
        c.listen_port = c.peer_port = kPort;
        c.name = "Player " + std::to_string(p);
        return c;
    };
    auto wait = [](const std::function<bool()>& ok, int ms) {
        for (; ms > 0 && !ok(); ms -= 50) std::this_thread::sleep_for(milliseconds(50));
        return ok();
    };
    auto rows = [&](int p, size_t n) { return wait([&] { return e[p].status().lobby_rows.size() == n; }, 8000); };
    CHECK(e[2].start(conf(2), err));  // the joiner may come first
    CHECK(e[1].start(conf(1), err));
    CHECK(rows(1, 2));
    for (int p = 3; p <= 4; ++p) {
        CHECK(e[p].start(conf(p), err));
        CHECK(rows(1, static_cast<size_t>(p)));
    }
    FakeGames games;
    for (int p = 1; p <= 4; ++p) games.add(conf(p).data_dir, 100.0 * p, 10.0);
    CHECK(wait_for([&] {
        for (int p = 1; p <= 4; ++p) {
            const Status st = e[p].status();
            if (!st.peer_active || st.lobby_rows.size() != 4 || st.remote_name != (p == 1 ? "Player 2" : "Player 1")) return false;
            const std::string others = read_text(tmp / ("ip" + std::to_string(p)) / "re7mp_peers_in.json");
            for (int q = 3; q <= 4; ++q) if ((others.find("\"name\":\"Player " + std::to_string(q) + "\"") != std::string::npos) != (q != p)) return false;
        }
        return true;
    }));
    for (int p = 1; p <= 4; ++p) {
        const Status st = e[p].status();
        const std::string others = read_text(tmp / ("ip" + std::to_string(p)) / "re7mp_peers_in.json");
        CHECK(st.peer_active && st.i_am_host == (p == 1) && st.lobby_rows.size() == 4 && st.host_steam_id == 0);
        CHECK(st.remote_name == (p == 1 ? "Player 2" : "Player 1"));
        for (int q = 3; q <= 4; ++q) CHECK((others.find("\"name\":\"Player " + std::to_string(q) + "\"") != std::string::npos) == (q != p));
    }
    games.stop();
    CHECK(e[5].start(conf(5), err));  // full
    bool told = false;
    CHECK(wait([&] { for (const auto& l : e[5].drain_log()) told = told || l.find("full (4 players)") != std::string::npos; return told; }, 5000));
    CHECK(e[1].status().lobby_rows.size() == 4);
    e[5].stop();
    e[2].stop();  // the first joiner restarts the launcher: the same player again, not a new one
    CHECK(e[2].start(conf(2), err));
    CHECK(rows(2, 4));  // (not peer_active: no game runs any more, so there is not a packet every 3 s)
    CHECK(e[1].status().lobby_rows.size() == 4 && e[1].status().remote_name == "Player 2");
    // Kick player 3
    const uint64_t third = e[1].status().lobby_ids.size() > 2 ? e[1].status().lobby_ids[2] : 0;
    CHECK(third != 0);
    e[1].kick(third);
    CHECK(rows(1, 3));
    CHECK(wait([&] { return e[3].status().kicked; }, 3000));
    // Give host to player 2: player 4 has no link to them, player 1's PC passes everything on
    CHECK(wait([&] { return e[1].status().can_give_host; }, 8000));
    e[1].give_host();
    CHECK(wait([&] { return e[2].status().i_am_host && !e[1].status().i_am_host && e[4].status().remote_name == "Player 2"; }, 15000));
    for (int p : {1, 2, 4}) { const Status st = e[p].status(); std::printf("  ip lobby after Give host: %d host=%d active=%d partner=%s rows=%zu\n", p, st.i_am_host, st.peer_active, st.remote_name.c_str(), st.lobby_rows.size()); if (g_failed) for (const auto& l : e[p].drain_log()) std::printf("    %d| %s\n", p, l.c_str()); }
    CHECK(rows(2, 3) && rows(4, 3));
    for (int p = 4; p >= 1; --p) e[p].stop();
    // the id: kept, and the lowest is the host's
    CHECK(ip_link_player_id(tmp / "ip2") == ip_link_player_id(tmp / "ip2") && ip_link_player_id(tmp / "ip2") != ip_link_player_id(tmp / "ip3") && is_ip_joiner_id(ip_link_player_id(tmp / "ip2")));
    // an old launcher at a new host: told apart, nobody added
    CHECK(e[1].start(conf(1), err));
    {
        auto old = TcpTransport::create(TcpTransport::Role::Join, 0, "127.0.0.1", kPort, err);
        CHECK(old != nullptr);
        uint8_t b[64];
        bool said = false;
        for (int i = 0; i < 100 && !said; ++i) {
            old->recv(b, sizeof(b), 20);
            old->send("hello", 5);
            for (const auto& l : e[1].drain_log()) said = said || l.find("everybody needs this one") != std::string::npos;
        }
        CHECK(said && e[1].status().lobby_rows.size() == 1);
    }
    e[1].stop();
    for (const bool named : {false, true}) {  // "Allow only": an address that is not in the list is turned away, one of several in it gets in
        Config c = conf(1);
        c.ip_allow = {"192.0.2.7"};
        if (named) c.ip_allow.push_back("127.0.0.1");
        CHECK(e[1].start(c, err) && e[2].start(conf(2), err));
        CHECK(wait([&] { return e[2].status().peer_active || e[1].status().lobby_rows.size() == 2; }, 2500) == named);
        e[2].stop();
        e[1].stop();
    }
}

// (13.9998) reading a recording (recorder.hpp)
static std::vector<std::string> rec_lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream ss(text);
    for (std::string l; std::getline(ss, l);) out.push_back(l);
    return out;
}
static int rec_count(const std::string& text, const std::string& needle) {
    int n = 0;
    for (const auto& l : rec_lines(text)) n += l.find(needle) != std::string::npos;
    return n;
}
static bool rec_all_json(const std::string& text) {
    for (const auto& l : rec_lines(text)) {
        mini::Value v;
        if (!mini::parse(l, v) || !valid_utf8(l)) return false;
    }
    return true;
}
static double rec_time(const std::string& line) {  // -1: not a record
    return line.size() > 1 && line[0] == '[' ? std::atof(line.c_str() + 1) : -1;
}

static void test_lobby4_engines(const fs::path& tmp) {
    const uint64_t H = 76561198000000101ULL, J1 = 76561198000000102ULL, J2 = 76561198000000103ULL;
    auto hub = std::make_shared<MockSteamHub>();
    Engine h, j1, j2;
    Config ch, c1, c2;
    ch.data_dir = tmp / "l4h";
    c1.data_dir = tmp / "l4j1";
    c2.data_dir = tmp / "l4j2";
    ch.mode = c1.mode = c2.mode = Mode::Network;
    ch.transport = Transport::SteamHost;
    ch.peer_steam_id = 0;
    ch.lobby4 = true;
    c1.transport = c2.transport = Transport::SteamJoin;
    c1.peer_steam_id = c2.peer_steam_id = H;
    ch.steam_api = [hub, H] { return std::make_unique<MockSteamApi>(hub, H, "Hosty"); };
    c1.steam_api = [hub, J1] { return std::make_unique<MockSteamApi>(hub, J1, "Joy"); };
    c2.steam_api = [hub, J2] { return std::make_unique<MockSteamApi>(hub, J2, "Kai"); };
    ch.name = "Hosty";
    c1.name = "Joy";
    c2.name = "Kai";
    {  // all three are online on Steam before the host opens the lobby (the hub lets in online friends)
        std::lock_guard<std::mutex> g(hub->mu);
        hub->names[J1] = "Joy";
        hub->names[J2] = "Kai";
    }
    std::string err;
    CHECK(h.start(ch, err));
    CHECK(j1.start(c1, err));
    CHECK(wait_for([&] { return h.status().lobby_rows.size() == 2; }));  // Joy first: she is the primary (slot 2), Kai slot 3
    CHECK(j2.start(c2, err));
    FakeGames games;
    games.add(ch.data_dir, 10.0, 10.0);
    games.add(c1.data_dir, -50.0, 70.0);
    games.add(c2.data_dir, 200.0, -30.0);
    CHECK(wait_for([&] {
        const auto has = [](const fs::path& d, const char* f, const char* n) { return read_text(d / f).find(std::string("\"name\":\"") + n + "\"") != std::string::npos; };
        return has(ch.data_dir, "re7mp_peers_in.json", "Kai") && has(c1.data_dir, "re7mp_peers_in.json", "Kai") && has(c2.data_dir, "re7mp_peers_in.json", "Joy") && has(c2.data_dir, "re7mp_in.json", "Hosty") && has(c1.data_dir, "re7mp_in.json", "Hosty");
    }));
    std::this_thread::sleep_for(milliseconds(1000));  // (a second of poses for the recordings)
    const std::string ph = read_text(ch.data_dir / "re7mp_peers_in.json"), p1 = read_text(c1.data_dir / "re7mp_peers_in.json"),
                      p2 = read_text(c2.data_dir / "re7mp_peers_in.json");
    std::printf("  lobby4: host peers %s  joy peers %s  kai peers %s", ph.c_str(), p1.c_str(), p2.c_str());
    if (std::getenv("RE7MP_LOBBY_LOG")) {
        for (auto* e : {&h, &j1, &j2}) { for (const auto& l : e->drain_log()) std::printf("    | %s\n", l.c_str()); std::printf("    ----\n"); }
    }
    const auto lists = [](const std::string& t, const char* slot, const char* name, const char* x) {
        return t.find(std::string("\"slot\":") + slot + ",\"name\":\"" + name + "\"") != std::string::npos &&
               t.find(std::string("\"x\":") + x) != std::string::npos;
    };
    CHECK(lists(ph, "3", "Kai", "200.") && ph.find("Joy") == std::string::npos);   // the host: Kai (Joy is in its re7mp_in.json)
    CHECK(lists(p1, "3", "Kai", "200.") && p1.find("Hosty") == std::string::npos); // Joy: Kai
    CHECK((lists(p2, "2", "Joy", "-49.") || lists(p2, "2", "Joy", "-50.")) && p2.find("Kai") == std::string::npos);  // Kai: Joy (her x creeps up from -50)
    std::string n2;
    double x2 = 0;
    const std::string in2 = read_text(c2.data_dir / "re7mp_in.json");
    CHECK(json_str(in2, "name", n2) && n2 == "Hosty" && json_num(in2, "x", x2) && std::fabs(x2 - 10.0) < 2);  // Kai sees the host as his other player
    std::string r2;
    CHECK(json_str(in2, "role", r2) && r2 == "join");
    {   // (13.55) kind 65, a VR player's hands: route "all" and "once". The host's reach both joiners, a joiner's only the host (nobody else has that joiner's real body)
        const auto say65 = [&](const fs::path& dir, const char* what) {
            write_text(dir / "re7mp_msg_out.json", std::string("{\"msgs\":[{\"id\":900001,\"k\":65,\"p\":\"") + what + "\"}],\"routes\":{\"all\":[65,91],\"fwd\":[],\"up\":[],\"live\":[40,91],\"once\":[65]}}");
        };
        // (13.138) Kai says something before the host's script has said which kinds travel: it waits for that and is not lost
        write_text(c2.data_dir / "re7mp_msg_out.json", "{\"msgs\":[{\"id\":900000,\"k\":40,\"p\":\"early\"}]}");
        CHECK(wait_for([&] { return j2.status().messages_sent == 1; }));
        std::this_thread::sleep_for(milliseconds(500));
        CHECK(inbox_payloads(ch.data_dir, 40).empty());
        say65(ch.data_dir, "host");
        say65(c1.data_dir, "joy");
        say65(c2.data_dir, "kai");
        CHECK(wait_for([&] { return !inbox_payloads(ch.data_dir, 65).empty() && !inbox_payloads(c1.data_dir, 65).empty() && !inbox_payloads(c2.data_dir, 65).empty(); }));
        CHECK(wait_for([&] { return inbox_payloads(ch.data_dir, 40).size() == 1 && inbox_payloads(c1.data_dir, 40).size() == 1; }));  // (13.138)
        std::this_thread::sleep_for(milliseconds(200));  // (one that should not come would be here by now)
        const auto ih = inbox_payloads(ch.data_dir, 65), i1 = inbox_payloads(c1.data_dir, 65), i2 = inbox_payloads(c2.data_dir, 65);
        CHECK(ih.size() == 1 && ih[0] == "joy");
        CHECK(i1.size() == 1 && i1[0] == "host");
        CHECK(i2.size() == 1 && i2[0] == "host");
        // (13.9998) the recorder: all three players in every recording, and a mark carries the number of the one who pressed (the host passes Kai's on)
        write_text(c2.data_dir / "re7mp_msg_out.json", "{\"msgs\":[{\"id\":900002,\"k\":91,\"p\":\"\"}],\"routes\":{\"all\":[91],\"fwd\":[],\"up\":[],\"live\":[91],\"once\":[]}}");
        const bool marked = wait_for([&] { for (const auto* e : {&h, &j1, &j2}) if (rec_count(e->recording_text(), "\"mark\"") == 0) return false; return true; });
        if (!marked) for (const auto* e : {&h, &j1, &j2}) std::printf("  the mark: %d\n", rec_count(e->recording_text(), "\"mark\""));
        CHECK(marked);
        for (const auto* e : {&h, &j1, &j2}) {
            const std::string t = e->recording_text();
            CHECK(rec_count(t, "\"pose\",1,") > 3 && rec_count(t, "\"pose\",2,") > 3 && rec_count(t, "\"pose\",3,") > 3 && rec_count(t, "\"pose\",4,") == 0);
            CHECK(rec_count(t, "\"mark\",3]") == 1 && rec_count(t, "\"mark\"") == 1);
            CHECK(rec_count(t, "\"players\":3") == 1 && rec_all_json(t));
        }
    }
    games.stop();
    CHECK(wait_for([&] { return read_text(ch.data_dir / "re7mp_peers_in.json").find("\"peers\":[]") != std::string::npos; }));  // nobody sends: the lists empty out after 3 s
    h.stop();
    j1.stop();
    j2.stop();
    // two players (switch off): no peers file at all
    CHECK(!fs::exists(tmp / "sa" / "re7mp_peers_in.json") && !fs::exists(tmp / "sb" / "re7mp_peers_in.json"));
}

// ---- (13.55) BioRand seeds (src/biorand_seed.hpp) --------------------------------------------------
// A tiny made-up seed: the names BioRand uses, with contents that are ours. Everything happens in a temporary folder.
static std::string fake_pak(const std::vector<uint64_t>& keys, char fill, uint8_t major = 4, uint8_t flags = 0) {
    std::string p = "KPKA";
    p += static_cast<char>(major);
    p += '\0';
    p += static_cast<char>(flags);
    p += '\0';
    const auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; ++i) p += static_cast<char>((v >> (8 * i)) & 255); };
    u32(static_cast<uint32_t>(keys.size()));
    u32(0);
    for (uint64_t k : keys) {
        u32(static_cast<uint32_t>(k));
        u32(static_cast<uint32_t>(k >> 32));
        p += std::string(40, '\0');
    }
    return p + std::string(100, fill);
}
static std::vector<std::pair<std::string, std::string>> fake_seed(const std::string& seed, const std::string& user, const std::string& more = "") {
    const std::string settings = "\"random-items\":true,\"random-key-item-locations\":true,\"random-enemies\":false,\"extra-enemy-amount\":0,\"start-chapter\":\"Normal\"," + more +
                                 "\"username\":\"" + user + "\"";
    return {{"config.json", "{" + settings + "}"},
            {"process.log", "----\nBioRand\nSeed = " + seed + "\n----\n"},
            {"re_chunk_000.pak.patch_002.pak", fake_pak({7, 8}, 'b')},
            {"re_chunk_000.pak.patch_001.pak", fake_pak({1, 2, 3}, 'a')},
            {"reframework/autorun/BioRand7.lua", "-- a made-up script\n"},
            {"reframework/autorun/BioRand7/config.lua", "return {}\n"},
            {"reframework/data/BioRand7/config.json", "{" + settings + ",\"biorand-seed\":" + seed + "}"},
            {"reframework/data/BioRand7/spawn_groups.json", "{\"version\":2,\"seed\":" + seed + ",\"groups\":[]}"}};
}
static std::set<std::string> files_under(const fs::path& dir) {
    std::set<std::string> out;
    for (const auto& e : fs::recursive_directory_iterator(dir)) out.insert(fs::relative(e.path(), dir).generic_u8string() + (e.is_directory() ? "/" : ""));
    return out;
}
static void test_biorand_seed(const fs::path& tmp) {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    const auto u8 = [](const std::string& s) { return reinterpret_cast<const uint8_t*>(s.data()); };
    // SHA-256: the published examples, and a length that ends on a block
    const std::string abc = "abc", two = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", a64(64, 'a');
    CHECK(sha256_hex(nullptr, 0) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(sha256_hex(u8(abc), 3) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha256_hex(u8(two), two.size()) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    CHECK(sha256_hex(u8(a64), 64) == "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");

    // ---- the check of a ZIP
    const auto good = fake_seed("123456", "someone");
    SeedPack p = read_seed_zip(make_stored_zip(good));
    CHECK(p.ok && p.seed == "123456" && p.has_scripts && p.paks_apart && p.files.size() == 6 && p.left_out.size() == 2 && p.fingerprint.size() == 16);
    CHECK(p.files[0].path == "re_chunk_000.pak.patch_001.pak" && p.files[1].path == "re_chunk_000.pak.patch_002.pak");
    CHECK(p.about.shuffles == std::vector<std::string>({"items", "key items"}) && p.about.unsupported.empty());
    // the same seed made by somebody else is the same seed; other settings, another number or other contents are not
    CHECK(read_seed_zip(make_stored_zip(fake_seed("123456", "another \\\" name"))).fingerprint == p.fingerprint);
    CHECK(read_seed_zip(make_stored_zip(fake_seed("123456", "someone", "\"random-events\":true,"))).fingerprint != p.fingerprint);
    CHECK(read_seed_zip(make_stored_zip(fake_seed("123457", "someone"))).fingerprint != p.fingerprint);
    {
        auto z = good;
        z[2].second.back() = 'x';
        CHECK(read_seed_zip(make_stored_zip(z)).fingerprint != p.fingerprint);
        z = good;  // packed again inside one folder: the same
        for (auto& f : z) f.first = "biorand-re7-123456/" + f.first;
        const SeedPack q = read_seed_zip(make_stored_zip(z));
        CHECK(q.ok && q.fingerprint == p.fingerprint && q.files[0].path == "re_chunk_000.pak.patch_001.pak");
    }
    {   // what co-op cannot do yet is named, on the settings BioRand starts with too
        const SeedPack q = read_seed_zip(make_stored_zip(fake_seed("5", "x", "\"enemy-multiplier\":2,\"random-events\":true,\"pause-inventory\":true,")));
        CHECK(q.ok && q.about.unsupported.size() == 3 && has(q.about.unsupported[0], "enemies") && has(seed_confirm_text(q, InstalledSeed{}), "NOT SUPPORTED IN CO-OP YET"));
        CHECK(!has(seed_confirm_text(p, InstalledSeed{}), "NOT SUPPORTED") && has(seed_confirm_text(p, InstalledSeed{}), "123456") && !has(seed_confirm_text(p, InstalledSeed{}), "someone"));
    }
    const auto refused = [&](std::vector<std::pair<std::string, std::string>> z, const std::string& why) {
        const SeedPack q = read_seed_zip(make_stored_zip(z));
        const bool ok = !q.ok && q.files.empty() && has(q.err, why);
        if (!ok) std::printf("  refused? '%s' (wanted '%s')\n", q.err.c_str(), why.c_str());
        return ok;
    };
    const auto with = [&](const std::string& name, const std::string& data) { auto z = good; z.push_back({name, data}); return z; };
    CHECK(!read_seed_zip(bytes_of("not a zip at all, but long enough to be looked at")).ok);
    CHECK(refused(with("../re7.exe", "x"), "not safe") && refused(with("C:/x.txt", "x"), "not safe") && refused(with("reframework/data/BioRand7/../../autorun/re7mp.lua", "x"), "not safe"));
    CHECK(refused(with("reframework/autorun/re7mp.lua", "x"), "does not know") && refused(with("reframework/plugins/x.dll", "x"), "does not know"));
    CHECK(refused(with("reframework/autorun/BioRand7/deep/x.lua", "x"), "does not know") && refused(with("reframework/autorun/BioRand7/x.dll", "x"), "does not know"));
    CHECK(refused(with("reframework/autorun/BioRand7/nul.lua", "x"), "does not know") && refused(with("reframework/data/BioRand7/Com1.json", "x"), "does not know"));  // (13.60)
    {   // (13.60) a PAK whose list points outside the file
        std::string far_away = fake_pak({1}, 'a');
        far_away[16 + 8 + 4] = 1;  // the place of its file: 4 GB
        CHECK(refused({{"re_chunk_000.pak.patch_001.pak", far_away}, good[0]}, "list of files") && refused({{"re_chunk_000.pak.patch_001.pak", fake_pak({1, 2, 3, 4}, 'a').substr(0, 60)}, good[0]}, "list of files"));
    }
    CHECK(refused(with("REFRAMEWORK/autorun/other.lua", "x"), "does not know") && refused(with("reframework/autorun/BioRand7.lua", "x"), "same file twice"));
    CHECK(refused({{"modinfo.ini", "name=x"}, {"natives/stm/a.scn.20", "x"}, {"config.json", "{}"}}, "Fluffy") && refused({{"readme.txt", "hello"}}, "not a BioRand 7 seed"));
    CHECK(refused({{"re_chunk_000.pak.patch_001.pak", fake_pak({1}, 'a')}, {"config.json", "{\"other\":1}"}}, "settings"));
    CHECK(refused({{"re_chunk_000.pak.patch_001.pak", "not a pak, only text"}, good[0]}, "RT version") && refused({{"re_chunk_000.pak.patch_001.pak", fake_pak({1}, 'a', 2)}, good[0]}, "RT version"));
    {   // things that are only left out: never written anywhere
        const SeedPack q = read_seed_zip(make_stored_zip(with("dinput8.dll", "x")));
        CHECK(q.ok && q.files.size() == 6 && std::find(q.left_out.begin(), q.left_out.end(), "dinput8.dll") != q.left_out.end());
        CHECK(!read_seed_zip(make_stored_zip(with("re_chunk_000.pak.patch_003.pak", fake_pak({3}, 'c')))).paks_apart);  // key 3 is in 001 as well
    }

    // ---- putting it in: a folder like the game's, with Steam's empty 002 to 008 and our own script
    int number = 0;
    const auto folder = [&] {
        const fs::path g = tmp / ("seed" + std::to_string(number++));
        fs::create_directories(g / "reframework" / "autorun");
        fs::create_directories(g / "reframework" / "data");
        const auto put = [&](const char* name, const std::string& t) { std::ofstream(g / name, std::ios::binary) << t; };
        put("re7.exe", "MZ");
        put("re_chunk_000.pak", "the game");
        put("reframework/autorun/re7mp.lua", "ours");
        for (int n = 2; n <= 8; ++n) put(pak_patch_name(n).c_str(), "");
        return g;
    };
    const auto fresh = [&] { return read_seed_zip(make_stored_zip(good)); };
    SeedHooks quiet;
    quiet.game_running = [] { return false; };
    {
        const fs::path g = folder();
        const auto before = files_under(g);
        CHECK(installed_seed(g, true).state == SeedState::None && !fs::exists(seed_record_path(g)));
        SeedHooks playing;
        playing.game_running = [] { return true; };
        SeedPack q = fresh();
        CHECK(!install_seed(g, q, playing).ok && files_under(g) == before);
        const SeedResult r = install_seed(g, q, quiet);
        CHECK(r.ok && has(r.message, "NEW GAME"));
        CHECK(text_of_file(g / pak_patch_name(1)) == good[3].second && text_of_file(g / pak_patch_name(0)) == good[2].second);  // 001 = the seed, 000 = the shared files
        CHECK(fs::exists(g / pak_patch_name(2)) && fs::file_size(g / pak_patch_name(2)) == 0);                              // the game's own empty 002 is untouched
        CHECK(text_of_file(g / "reframework" / "autorun" / "BioRand7" / "config.lua") == "return {}\n" && !fs::exists(g / "process.log") && !fs::exists(g / "config.json"));
        const InstalledSeed now = installed_seed(g, false);
        CHECK(now.state == SeedState::Ours && now.seed == "123456" && now.fingerprint == p.fingerprint && now.files.size() == 6 && note_of(now).state == "in");
        const std::string record = text_of_file(seed_record_path(g));
        CHECK(has(record, "\"state\":\"in\"") && has(record, p.fingerprint) && !has(record, "someone"));  // (nobody's name in it)
        SeedPack again = fresh();
        CHECK(!install_seed(g, again, quiet).ok && !remove_seed(g, playing).ok && installed_seed(g, false).state == SeedState::Ours);
        CHECK(remove_seed(g, quiet).ok && files_under(g) == before);
        CHECK(!remove_seed(g, quiet).ok);  // nothing of ours there any more
    }
    {   // a file that something else changed stays, everything else goes
        const fs::path g = folder();
        SeedPack q = fresh();
        CHECK(install_seed(g, q, quiet).ok);
        std::string t = good[5].second;
        t[0] = 'R';  // the same length
        std::ofstream(g / "reframework" / "autorun" / "BioRand7" / "config.lua", std::ios::binary) << t;
        const SeedResult r = remove_seed(g, quiet);
        const fs::path mods = g / "reframework" / "autorun" / "BioRand7";
        CHECK(r.ok && has(r.message, "except for 1 file") && text_of_file(mods / "config.lua.re7mp-old") == t && !fs::exists(mods / "config.lua") && !fs::exists(g / pak_patch_name(1)));
        q = fresh();  // (13.60) ... and it is in nobody's way
        CHECK(installed_seed(g, true).state == SeedState::None && install_seed(g, q, quiet).ok && installed_seed(g, true).state == SeedState::Ours);
    }
    {   // (13.60) the same size, other contents: only the full look sees it, and the game script is told; right again: no longer
        const fs::path g = folder();
        SeedPack q = fresh();
        CHECK(install_seed(g, q, quiet).ok && has(text_of_file(seed_record_path(g)), "\"bad\":false"));
        std::string t = good[3].second;
        t.back() = 'x';
        std::ofstream(g / pak_patch_name(1), std::ios::binary) << t;
        CHECK(installed_seed(g, false).state == SeedState::Ours && installed_seed(g, true).state == SeedState::Broken);
        CHECK(installed_seed(g, false).state == SeedState::Broken && has(text_of_file(seed_record_path(g)), "\"bad\":true"));
        std::ofstream(g / pak_patch_name(1), std::ios::binary) << good[3].second;
        CHECK(installed_seed(g, true).state == SeedState::Ours && installed_seed(g, false).state == SeedState::Ours && note_of(installed_seed(g, false)).state == "in");
        // an update of the game: another exe, and a patch file with something in it
        std::ofstream(g / "re7.exe", std::ios::binary) << "MZ, a newer one";
        CHECK(has(installed_seed(g, false).text, "was updated"));
        std::ofstream(g / pak_patch_name(2), std::ios::binary) << "an update";
        const InstalledSeed now = installed_seed(g, true);
        CHECK(now.state == SeedState::Ours && now.foreign_pak == pak_patch_name(2) && note_of(now).state == "unread");
        CHECK(remove_seed(g, quiet).ok && text_of_file(g / pak_patch_name(2)) == "an update");
    }
#ifdef _WIN32
    {   // (13.60) a second launcher while the first one is writing: it undoes nothing
        const fs::path g = folder();
        SeedPack q = fresh();
        SeedHooks h = quiet;
        int asked = 0;
        bool other_did = false;
        SeedResult r2;
        h.game_running = [&] {  // (asked before every file)
            if (++asked == 4) other_did = recover_seed(g, quiet, r2) || remove_seed(g, quiet).ok;
            return false;
        };
        CHECK(install_seed(g, q, h).ok && asked >= 4 && !other_did && installed_seed(g, true).state == SeedState::Ours && !fs::exists(g / "re7mp_biorand.lock"));
    }
#endif
    {   // a missing file is noticed
        const fs::path g = folder();
        SeedPack q = fresh();
        CHECK(install_seed(g, q, quiet).ok);
        fs::remove(g / pak_patch_name(1));
        const InstalledSeed now = installed_seed(g, false);
        CHECK(now.state == SeedState::Broken && has(now.text, "patch_001") && note_of(now).state == "unread" && remove_seed(g, quiet).ok);
    }
    for (int stop = 0; stop < 6; ++stop) {  // an install that fails after any file is undone; one that is cut off is undone at the next start
        const fs::path g = folder();
        const auto before = files_under(g);
        SeedHooks h = quiet;
        h.fail_after = stop;
        SeedPack q = fresh();
        CHECK(!install_seed(g, q, h).ok && files_under(g) == before);
        h.die_after_fail = true;
        q = fresh();
        CHECK(!install_seed(g, q, h).ok && installed_seed(g, false).state == SeedState::Broken);
        std::ofstream(g / (pak_patch_name(0) + ".re7mp-part"), std::ios::binary) << "half";
        SeedResult r;
        CHECK(recover_seed(g, quiet, r) && r.ok && files_under(g) == before && !recover_seed(g, quiet, r));
    }
    {   // places: another mod's patch, a free row, an empty 001, PAKs that share a file
        fs::path g = folder();
        std::ofstream(g / pak_patch_name(1), std::ios::binary) << "another mod";
        const auto before = files_under(g);
        SeedPack q = fresh();
        const SeedResult r = install_seed(g, q, quiet);
        CHECK(!r.ok && has(r.message, "patch_001") && has(r.message, "another mod") && files_under(g) == before && text_of_file(g / pak_patch_name(1)) == "another mod");
        CHECK(installed_seed(g, true).state == SeedState::None && !installed_seed(g, true).foreign_pak.empty());
        g = folder();
        CHECK(choose_pak_slots(g, 2, true).numbers == std::vector<int>({1, 0}) && choose_pak_slots(g, 1, true).numbers == std::vector<int>({1}));
        CHECK(!choose_pak_slots(g, 2, false).ok && !choose_pak_slots(g, 3, true).ok);
        std::ofstream(g / pak_patch_name(1), std::ios::binary) << "";
        CHECK(choose_pak_slots(g, 1, true).numbers == std::vector<int>({0}) && !choose_pak_slots(g, 2, true).ok);
        fs::remove(g / pak_patch_name(1));
        fs::remove(g / pak_patch_name(2));
        CHECK(choose_pak_slots(g, 2, false).numbers == std::vector<int>({1, 2}));  // as BioRand numbers them
    }
    {   // put in by hand, the way BioRand's guide says: found, the same code as the ZIP, never taken out
        const fs::path g = folder();
        for (const auto& f : good) {
            fs::create_directories((g / f.first).parent_path());
            std::ofstream(g / f.first, std::ios::binary) << f.second;
        }
        const InstalledSeed now = installed_seed(g, true);
        CHECK(now.state == SeedState::ByHand && now.seed == "123456" && now.fingerprint == p.fingerprint && has(text_of_file(seed_record_path(g)), "\"state\":\"hand\""));
        SeedPack q = fresh();
        CHECK(!install_seed(g, q, quiet).ok && !remove_seed(g, quiet).ok && fs::exists(g / pak_patch_name(1)));
        fs::remove_all(g / "reframework" / "autorun" / "BioRand7");
        fs::remove(g / "reframework" / "autorun" / "BioRand7.lua");
        fs::remove_all(g / "reframework" / "data" / "BioRand7");
        fs::remove(g / pak_patch_name(1));
        CHECK(installed_seed(g, true).state == SeedState::None && !fs::exists(seed_record_path(g)));  // gone again: the note as well
    }
    {   // a record somebody edited cannot make this delete anything else
        const fs::path g = folder();
        std::ofstream(seed_record_path(g), std::ios::binary) << "{\"state\":\"in\",\"dirs\":[\"..\",\"natives\"],\"files\":[{\"p\":\"reframework/autorun/re7mp.lua\",\"s\":4,\"h\":\"" << sha256_hex(u8("ours"), 4)
                                                             << "\"},{\"p\":\"../x\",\"s\":1,\"h\":\"" << std::string(64, 'a') << "\"}]}";
        CHECK(remove_seed(g, quiet).ok && fs::exists(g / "reframework" / "autorun" / "re7mp.lua"));
    }

    // ---- two players
    const SeedNote none{"none", "", ""}, a{"in", "1", "00112233aabbccdd"}, b{"in", "2", "ffffffffffffffff"}, c{"in", "1", "ffffffffffffffff"}, u{"unread", "1", ""}, old{};
    CHECK(compare_seeds(none, none) == SeedMatch::NoSeeds && compare_seeds(none, old) == SeedMatch::NoSeeds && compare_seeds(a, a) == SeedMatch::Same);
    CHECK(compare_seeds(a, none) == SeedMatch::OnlyMe && compare_seeds(none, a) == SeedMatch::OnlyThem && compare_seeds(a, b) == SeedMatch::OtherSeed);
    CHECK(compare_seeds(a, c) == SeedMatch::OtherFiles && compare_seeds(a, u) == SeedMatch::NotChecked && compare_seeds(u, b) == SeedMatch::OtherSeed && compare_seeds(a, old) == SeedMatch::Unknown);
    CHECK(seeds_clash(SeedMatch::OnlyMe) && seeds_clash(SeedMatch::OnlyThem) && seeds_clash(SeedMatch::OtherSeed) && seeds_clash(SeedMatch::OtherFiles));
    CHECK(!seeds_clash(SeedMatch::NoSeeds) && !seeds_clash(SeedMatch::Same) && !seeds_clash(SeedMatch::NotChecked) && !seeds_clash(SeedMatch::Unknown));  // never held for something unknown
    CHECK(seed_match_text(SeedMatch::NoSeeds, "Sam", none, none).empty() && has(seed_match_text(SeedMatch::OtherSeed, "Sam", a, b), "Sam has ANOTHER BioRand seed (seed 2, yours is seed 1)"));
    uint64_t id = 0;
    SeedNote n;
    CHECK(parse_seed_msg(seed_msg_text(76561198000000101ULL, a), id, n) && id == 76561198000000101ULL && n.state == "in" && n.seed == "1" && n.fingerprint == a.fingerprint);
    CHECK(parse_seed_msg(seed_msg_text(2, none), id, n) && n.state == "none" && parse_seed_msg(seed_msg_text(2, u), id, n) && n.state == "unread" && n.fingerprint.empty());
    for (const char* bad : {"seed|1|0|none||", "seed|1|2|maybe||", "seed|1|2|in|1|", "seed|1|2|in|x|00112233aabbccdd", "seed|1|2|in|1|0011", "seed|1|2|none", "seed|2|2|none||", "seed|1|2|in|1|zz112233aabbccdd"})
        CHECK(!parse_seed_msg(bad, id, n));
}
// Three launchers in one lobby: everybody hears about everybody's seed, the joiners through the host (they never talk to each other).
static void test_seed_lobby(const fs::path& tmp) {
    const uint64_t H = 76561198000000201ULL, J1 = 76561198000000202ULL, J2 = 76561198000000203ULL;
    auto hub = std::make_shared<MockSteamHub>();
    Engine h, j1, j2;
    Config ch, c1, c2;
    ch.data_dir = tmp / "seedh";
    c1.data_dir = tmp / "seedj1";
    c2.data_dir = tmp / "seedj2";
    ch.transport = Transport::SteamHost;
    ch.lobby4 = true;
    c1.transport = c2.transport = Transport::SteamJoin;
    c1.peer_steam_id = c2.peer_steam_id = H;
    ch.mode = c1.mode = c2.mode = Mode::Network;
    ch.steam_api = [hub, H] { return std::make_unique<MockSteamApi>(hub, H, "Hosty"); };
    c1.steam_api = [hub, J1] { return std::make_unique<MockSteamApi>(hub, J1, "Joy"); };
    c2.steam_api = [hub, J2] { return std::make_unique<MockSteamApi>(hub, J2, "Kai"); };
    ch.name = "Hosty";
    c1.name = "Joy";
    c2.name = "Kai";
    {
        std::lock_guard<std::mutex> g(hub->mu);
        hub->names[J1] = "Joy";
        hub->names[J2] = "Kai";
    }
    const SeedNote seed{"in", "77", "00112233aabbccdd"};
    h.set_seed(seed);
    j1.set_seed(seed);
    j2.set_seed({"none", "", ""});
    std::string err;
    CHECK(h.start(ch, err) && j1.start(c1, err));
    std::this_thread::sleep_for(milliseconds(300));
    CHECK(j2.start(c2, err));
    const auto line = [](const Engine& e, const std::string& part) { return e.status().seed_text.find(part) != std::string::npos; };
    const auto until = [](const std::function<bool()>& ok) {
        for (int i = 0; i < 250 && !ok(); ++i) std::this_thread::sleep_for(milliseconds(100));
        return ok();
    };
    CHECK(until([&] { return line(h, "Joy has the same BioRand seed") && line(h, "Kai has NO BioRand seed"); }) && h.status().seed_clash);
    CHECK(until([&] { return line(j1, "Hosty has the same") && line(j1, "Kai has NO BioRand seed"); }));
    CHECK(until([&] { return line(j2, "Hosty has a BioRand seed (seed 77) and you have NONE") && line(j2, "Joy has a BioRand seed"); }) && j2.status().seed_clash);
    j2.set_seed(seed);  // Kai puts it in (his launcher keeps running)
    CHECK(until([&] { return line(h, "Kai has the same") && line(j1, "Kai has the same") && line(j2, "Joy has the same"); }) && !h.status().seed_clash);
    std::printf("  seeds: %s\n", h.status().seed_text.c_str());
    h.stop();
    j1.stop();
    j2.stop();
}
#include "seed_share_tests.hpp"  // (13.66)
#include "rank_card_tests.hpp"  // (13.129)
#include "voice_tests.hpp"  // (13.207)

// ---- (10.25) the top of the window: the VR box and the size of the bigger window (src/future_ui.hpp). They do nothing yet:
// the checks are on what they SAY (the warning must be there, and must not promise anything), how the ini is read, and the arithmetic of the window.
static void test_future_ui() {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    CHECK(std::string(future_ini_key(FutureFeature::Vr)) == "vr" && std::string(future_label(FutureFeature::Vr)) == "VR support");  // (13.55) BioRand's box is gone

    // The ini: the boxes START OFF. Only an explicit yes turns one on.
    CHECK(future_flag_on("1") && future_flag_on(" 1 ") && future_flag_on("true") && future_flag_on("YES") && future_flag_on("On") && future_flag_on("\ttrue\r"));
    CHECK(!future_flag_on("") && !future_flag_on("0") && !future_flag_on("no") && !future_flag_on("off") && !future_flag_on("false") && !future_flag_on("2") &&
          !future_flag_on("11") && !future_flag_on("biorand") && !future_flag_on("truee") && !future_flag_on("   "));

    {   // (13.36) the VR box installs the VR add-on: the window says where it went, what it adds, how to take it out, and that no headset has tried it
        const std::string t = future_tick_text(FutureFeature::Vr), title = future_tick_title(FutureFeature::Vr);
        const std::string on = future_log_line(FutureFeature::Vr, true), off = future_log_line(FutureFeature::Vr, false);
        CHECK(has(t, "vr.lua") && has(t, "NOT been tried with a headset") && has(t, "hold hands") && has(t, "3 seconds") && has(t, "Untick") && has(t, "restart it"));
        CHECK(!has(t, "NOT IMPLEMENTED") && !has(title, "not implemented") && has(title, "VR add-on") && has(on, "VR support: ticked") && has(off, "unticked") && !has(on + off, "NOT IMPLEMENTED"));
        bool plain = true;
        for (const char c : t + title + on + off) plain = plain && (c == '\n' || (c >= 32 && c < 127));
        CHECK(plain && t.size() < 2000 && has(t, "BEFORE you start the game") && has(t, "(F2)"));  // (13.60: was 1200; the keys for the hands are taught here, the headset shows little)
    }
    CHECK(has(future_tick_text(FutureFeature::Vr), "VR Reloaded") && has(future_tick_text(FutureFeature::Vr), "Nexus page"));  // 12.41: the link button
    CHECK(has(future_vr_link_button(), "VR Reloaded") && std::string(kVrReloadedPage).find("nexusmods.com/residentevil7/mods/309") != std::string::npos);
    CHECK(has(future_band_note(), "VR add-on") && future_band_note().size() < 40 && !has(future_band_note(), "NOT IMPLEMENTED") && future_band_title() == "Extras:");  // (13.36: the strip holds only the VR box now)  // 12.31: the strip is short and calm; the window that opens on a tick keeps the full warning

    // The line at the start (a box ticked from last time): nothing when both are off, else it names the right box(es).
    CHECK(future_startup_line(false).empty());
    CHECK(has(future_startup_line(true), "VR support is ticked") && has(future_startup_line(true), "VR add-on") && !has(future_startup_line(true), "NOT IMPLEMENTED"));  // (13.36)

    // The window: wider and taller than the old 680 x 750; the log gives way on a small screen, never below its minimum, and the window fits whenever it can.
    using namespace ui_layout;
    CHECK(kClientW == 760 && kOldClientW == 680 && kExtraW == 80 && kTopBand == 130 && kLogTop == 706 && kDefaultClientW == 900);  // 12.31: header + strip, death rows, credit line
    CHECK(kShellW == 944 && kShellH <= 700 && kShellOpenW > kShellW);  // (13.108) it fits a 1366 x 768 screen with its task bar
    bool steady = true;
    int prev = 0;
    for (int spare = -50; spare <= 2000; ++spare) {
        const int h = taller_slots(spare, 96);
        steady = steady && h >= prev && h >= 0 && h <= 110 && (spare < 0 || h <= spare);
        prev = h;
    }
    CHECK(steady && prev == 110 && (kSlotsH + taller_slots(900, 144)) * 144 / 96 <= 255 && taller_slots(900, 144) > 0 && taller_slots(900, 192) == 0 && taller_slots(900, 288) == 0);
}

// 12.31: the colour scheme, the tab and button words, the credit line, the death box's words and the resizable window's arithmetic
// (12.31, 16:55) Smooth edges: a shape drawn 4 times as big and averaged down, and the switch's geometry.
static void test_smooth_shapes() {
    using namespace smooth;
    // a block of one colour stays that colour; a block half black and half white is mid grey (rounded to nearest); channels are separate
    {
        std::vector<uint32_t> src(8 * 4, 0x336699u), dst(2 * 1, 0u);  // k = 4: two destination pixels in one row
        box_shrink(src.data(), 2, 1, 4, dst.data());
        CHECK(dst[0] == 0x336699u && dst[1] == 0x336699u);
    }
    {
        std::vector<uint32_t> src(4 * 4, 0u), dst(1, 0u);  // one 4 x 4 block, the top two rows white
        for (int i = 0; i < 8; ++i) src[static_cast<size_t>(i)] = 0xFFFFFFu;
        box_shrink(src.data(), 1, 1, 4, dst.data());
        CHECK(dst[0] == 0x808080u);  // (8 x 255 + 8) / 16 = 128
    }
    {
        std::vector<uint32_t> src = {0x000000u, 0xFF0000u, 0x000000u, 0x000000u}, dst(1, 0u);  // k = 2: one red pixel in four
        box_shrink(src.data(), 1, 1, 2, dst.data());
        CHECK(dst[0] == 0x400000u);  // (255 + 2) / 4 = 64 red, no green, no blue
    }
    {
        // two blocks side by side stay apart: left all black, right all white (k = 2, 2 x 1 destination pixels)
        std::vector<uint32_t> src = {0u, 0u, 0xFFFFFFu, 0xFFFFFFu, 0u, 0u, 0xFFFFFFu, 0xFFFFFFu}, dst(2, 7u);
        box_shrink(src.data(), 2, 1, 2, dst.data());
        CHECK(dst[0] == 0x000000u && dst[1] == 0xFFFFFFu);
        // a vertical edge half way through a block: the pixel is half and half
        std::vector<uint32_t> edge = {0u, 0xFFFFFFu, 0u, 0xFFFFFFu}, one(1, 0u);
        box_shrink(edge.data(), 1, 1, 2, one.data());
        CHECK(one[0] == 0x808080u);
        // bad input changes nothing
        std::vector<uint32_t> keep(1, 0x123456u);
        box_shrink(nullptr, 1, 1, 2, keep.data());
        box_shrink(edge.data(), 0, 1, 2, keep.data());
        box_shrink(edge.data(), 1, 1, 0, keep.data());
        CHECK(keep[0] == 0x123456u);
    }
    CHECK(kK == 4);
    // the switch: 30 x 16, a 2 px edge: knob 12 across, on the left when off, on the right when on, level with the middle, never outside the pill
    {
        const SwitchShape off = switch_shape(30, 16, 2, false), on = switch_shape(30, 16, 2, true);
        CHECK(off.knob_d == 12 && on.knob_d == 12 && off.knob_x == 2 && on.knob_x == 16 && off.knob_y == 2 && on.knob_y == 2);
        CHECK(off.knob_x + off.knob_d + off.pad <= 30 && on.knob_x + on.knob_d + on.pad == 30);  // ON: pad from the right edge
        CHECK(on.knob_x - off.knob_x == 30 - 2 * 2 - 12);  // it travels the pill's width less its edge and its own width
        CHECK(off.knob_x < 30 / 2 && on.knob_x + on.knob_d > 30 / 2);  // off sits in the left half, on in the right half
        for (const int h : {3, 6, 10, 16, 17, 18, 24}) {
            for (const bool state : {false, true}) {
                const SwitchShape sh = switch_shape(30, h, 2, state);
                CHECK(sh.knob_d >= 1 && sh.knob_x >= 0 && sh.knob_y >= 0 && sh.knob_x + sh.knob_d <= 30 && sh.knob_y + sh.knob_d <= h);
            }
        }
        CHECK(switch_shape(30, 17, 2, true).knob_y == (17 - 13) / 2);  // an odd height still centres the knob
    }
    // the sun / moon pill: the thumb is one half, sun left, moon right, both inside
    {
        const int w = 64, pad = 3;
        const int half = pill_half(w, pad);
        CHECK(half == 29 && pill_thumb_x(w, pad, false) == 3 && pill_thumb_x(w, pad, true) == 32);
        CHECK(pill_thumb_x(w, pad, true) + half + pad <= w && pill_thumb_x(w, pad, false) + half <= pill_thumb_x(w, pad, true));  // inside, and the two do not overlap
    }
}

// (12.31, 16:33) Start runs the game through Steam; the window opens in Multiplayer mode.
static void test_start_options() {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    CHECK(kRe7SteamAppId == 418370 && steam_run_url(kRe7SteamAppId) == "steam://rungameid/418370" && steam_run_url(480) == "steam://rungameid/480");
    // launch_game=...: ON unless it says no
    CHECK(launch_wanted("") && launch_wanted("1") && launch_wanted("yes") && launch_wanted("garbage") && launch_wanted(" On\r"));
    CHECK(!launch_wanted("0") && !launch_wanted("false") && !launch_wanted(" No ") && !launch_wanted("OFF") && !launch_wanted("False\r\n"));
    // what Start does about the game
    CHECK(decide_launch(true, false) == LaunchStep::Launch);
    CHECK(decide_launch(true, true) == LaunchStep::AlreadyRunning);   // never a second copy
    CHECK(decide_launch(false, false) == LaunchStep::TurnedOff && decide_launch(false, true) == LaunchStep::TurnedOff);
    CHECK(has(launch_log_line(LaunchStep::Launch), "Steam") && has(launch_log_line(LaunchStep::AlreadyRunning), "already running") &&
          has(launch_log_line(LaunchStep::TurnedOff), "launch_game=0"));
    CHECK(launch_log_line(LaunchStep::Launch) != launch_log_line(LaunchStep::AlreadyRunning) && launch_log_line(LaunchStep::TurnedOff) != launch_log_line(LaunchStep::Launch));
    CHECK(has(launch_failed_line(), "from Steam yourself") && has(launch_failed_line(), "already running"));
    // play_mode=...: Multiplayer unless it says friend
    CHECK(play_mode_is_network("") && play_mode_is_network("network") && play_mode_is_network(" Network\r") && play_mode_is_network("loop") && play_mode_is_network("garbage"));
    CHECK(!play_mode_is_network("friend") && !play_mode_is_network("FRIEND") && !play_mode_is_network(" loopback ") && !play_mode_is_network("ethan"));
    CHECK(std::string(play_mode_ini_value(true)) == "network" && std::string(play_mode_ini_value(false)) == "friend");
    CHECK(play_mode_is_network(play_mode_ini_value(true)) && !play_mode_is_network(play_mode_ini_value(false)));  // what is written is what is read back
    bool plain = true;
    for (const char c : launch_log_line(LaunchStep::Launch) + launch_log_line(LaunchStep::AlreadyRunning) + launch_log_line(LaunchStep::TurnedOff) + launch_failed_line())
        plain = plain && (c >= 32 && c < 127);
    CHECK(plain);
}

// ---- (12.31, 29 Nov) the Resident Evil 8 tab (src/re8_coop.hpp): which package this system gets, the checked download, unpacking, the Linux install script.
// croissant's RE8-coop releases: v0.2 had one Windows zip; v0.3 has village-coop-v0.3.zip and village-coop-v0.3-linux.tar.gz.

static void test_re8_coop(const fs::path& tmp) {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };

    // which system (re7mp.ini, re8_os=; the program itself asks Wine)
    HostOs os = HostOs::Windows;
    CHECK(parse_host_os("Linux", os) && os == HostOs::Linux);
    CHECK(parse_host_os("  SteamOS ", os) && os == HostOs::Linux);
    CHECK(parse_host_os("steam deck", os) && os == HostOs::Linux);
    CHECK(parse_host_os("WINDOWS", os) && os == HostOs::Windows);
    CHECK(!parse_host_os("", os) && !parse_host_os("auto", os) && !parse_host_os("macos", os) && os == HostOs::Windows);  // not understood: the program looks itself
    CHECK(std::string(host_os_label(HostOs::Windows)) == "Windows" && std::string(host_os_label(HostOs::Linux)) == "Linux / SteamOS");

    // which file: the Windows zip for Windows, the Linux tarball for Linux / SteamOS, never the other one
    ReleaseInfo v03;
    v03.tag = "v0.3";
    v03.assets = {{"village-coop-v0.3-linux.tar.gz", "u-tar", 1400000}, {"village-coop-v0.3.zip", "u-zip", 71000}};
    Re8Pick p = choose_re8_asset(v03, HostOs::Windows);
    CHECK(p.ok && p.asset.url == "u-zip" && p.why.empty());
    p = choose_re8_asset(v03, HostOs::Linux);
    CHECK(p.ok && p.asset.url == "u-tar");
    std::swap(v03.assets[0], v03.assets[1]);  // the order GitHub lists them in does not matter
    CHECK(choose_re8_asset(v03, HostOs::Windows).asset.url == "u-zip" && choose_re8_asset(v03, HostOs::Linux).asset.url == "u-tar");
    ReleaseInfo v02;  // v0.2: one Windows zip, nothing for Linux
    v02.tag = "v0.2";
    v02.assets = {{"village-coop-v0.2.zip", "u2", 60000}};
    CHECK(choose_re8_asset(v02, HostOs::Windows).ok);
    p = choose_re8_asset(v02, HostOs::Linux);
    CHECK(!p.ok && has(p.why, "Release v0.2 has no Linux / SteamOS package") && has(p.why, "village-coop-v0.2.zip") && p.asset.url.empty());
    ReleaseInfo only_linux;
    only_linux.assets = {{"village-coop-v1-linux.tar.gz", "ul", 1}};
    p = choose_re8_asset(only_linux, HostOs::Windows);
    CHECK(!p.ok && has(p.why, "no Windows package") && has(p.why, "village-coop-v1-linux.tar.gz"));  // the Linux file is not offered to Windows
    ReleaseInfo deck;  // a zip made for the Deck is not the Windows one; and only a tarball is unpacked on Linux
    deck.assets = {{"village-coop-steamos.zip", "ud", 1}, {"village-coop-steam-deck.zip", "ud2", 1}};
    CHECK(!choose_re8_asset(deck, HostOs::Windows).ok && !choose_re8_asset(deck, HostOs::Linux).ok);
    ReleaseInfo many;  // other zips and source code are skipped; the mod's own zip wins
    many.assets = {{"notes.zip", "u1", 1}, {"RE8-coop-source.zip", "u2", 1}, {"Village-Coop-v1.ZIP", "u3", 1}, {"coop-src.zip", "u4", 1}};
    CHECK(choose_re8_asset(many, HostOs::Windows).asset.url == "u3");
    many.assets = {{"notes.zip", "u1", 1}};  // only a zip that names nothing: still the Windows package
    CHECK(choose_re8_asset(many, HostOs::Windows).asset.url == "u1");
    ReleaseInfo tgz;
    tgz.assets = {{"Village-Coop-Linux.TGZ", "ut", 1}, {"notes.txt", "un", 1}};
    CHECK(choose_re8_asset(tgz, HostOs::Linux).asset.url == "ut");
    CHECK(has(choose_re8_asset(ReleaseInfo{}, HostOs::Windows).why, "no files"));
    ReleaseInfo big;  // a long list is cut short in the message
    for (int i = 0; i < 9; ++i) big.assets.push_back({"f" + std::to_string(i) + ".txt", "u", 1});
    CHECK(has(choose_re8_asset(big, HostOs::Windows).why, "f5.txt, ...") && !has(choose_re8_asset(big, HostOs::Windows).why, "f6.txt"));

    // the newest release, from a fake GitHub (releases/latest first, the list when there is no "latest")
    const std::string base = "https://github.com/xXCroissantXx/RE8-coop/releases/download/v0.3/";
    const std::string rel_json = R"({"tag_name":"v0.3","name":"v0.3","draft":false,"prerelease":false,"html_url":"https://github.com/xXCroissantXx/RE8-coop/releases/tag/v0.3","body":"Linux / SteamOS","assets":[
      {"name":"village-coop-v0.3.zip","size":)" + std::to_string(30) + R"(,"browser_download_url":")" + base + R"(village-coop-v0.3.zip"},
      {"name":"village-coop-v0.3-linux.tar.gz","size":4,"browser_download_url":")" + base + R"(village-coop-v0.3-linux.tar.gz"}]})";
    {
        FakeHttp http;
        ReleaseInfo rel;
        std::string err;
        CHECK(!fetch_re8_release(http, rel, err) && has(err, "Could not read the newest Resident Evil 8 co-op release") && http.asked.size() == 2);  // both asked, both missing
        http.pages[kRe8ReleaseApi] = bytes_of(rel_json);
        http.asked.clear();
        CHECK(fetch_re8_release(http, rel, err) && rel.tag == "v0.3" && rel.assets.size() == 2 && rel.assets[0].name == "village-coop-v0.3.zip" && http.asked.size() == 1);
        http.pages.clear();
        http.pages[kRe8ReleaseListApi] = bytes_of("[" + rel_json + "]");  // no "latest" (every release a pre-release): the newest of the list
        CHECK(fetch_re8_release(http, rel, err) && rel.tag == "v0.3");
        http.pages.clear();
        http.pages[kRe8ReleaseApi] = bytes_of(R"({"message":"API rate limit exceeded"})");
        CHECK(!fetch_re8_release(http, rel, err) && has(err, "API rate limit exceeded"));  // GitHub's own words reach the player
        http.pages[kRe8ReleaseApi] = bytes_of("<html>captive portal</html>");
        http.pages[kRe8ReleaseListApi] = bytes_of("[]");
        CHECK(!fetch_re8_release(http, rel, err));
    }

    // (13.9991) the release notes as plain text for the page's box
    CHECK(plain_release_notes("# Title\r\n\r\n**Small.** One line that\r\ngoes on.\r\n\r\n**Fixed**\r\n- A `file` that is\r\n  long. See [its\r\n  notes](https://x.y/z).\r\n- Two\r\n\r\n\r\nEnd\r\n") ==
          "Title\r\n\r\nSmall. One line that goes on.\r\n\r\nFixed\r\n\xE2\x80\xA2 A file that is long. See its notes.\r\n\xE2\x80\xA2 Two\r\n\r\nEnd");
    CHECK(plain_release_notes("") == "" && plain_release_notes("\n\n") == "" && plain_release_notes("a [b] c (d) #5 [e](") == "a [b] c (d) #5 [e](");
    CHECK(re8_news_title("") == "What's new:" && re8_news_title("v0.6.5") == "What's new in v0.6.5:");
    CHECK(re8_news_text("v1", "**Hi**", "offline", true) == "Hi");  // an earlier answer stays
    CHECK(has(re8_news_text("", "", "", true), "Reading") && has(re8_news_text("", "", "x", false), "could not be read") && has(re8_news_text("", "", "", false), "Press Check now") &&
          has(re8_news_text("v1", "", "", false), "has no notes"));
    // only RE8-coop's own release files are downloaded
    CHECK(re8_url_ok(base + "village-coop-v0.3.zip") && re8_url_ok("https://github.com/xxcroissantxx/re8-coop/releases/download/v1/a.zip"));
    CHECK(!re8_url_ok("https://github.com/kingkiller1195/re7mp/releases/download/v1/re7mp.exe") && !re8_url_ok("https://evil.example/xXCroissantXx/RE8-coop/releases/download/v0.3/a.zip") &&
          !re8_url_ok("http://github.com/xXCroissantXx/RE8-coop/releases/download/v0.3/a.zip") && !re8_url_ok("https://github.com/xXCroissantXx/RE8-coop/releases/tag/v0.3") &&
          !re8_url_ok("https://github.com/xXCroissantXx/RE8-coop2/releases/download/v0.3/a.zip") && !re8_url_ok(""));

    // the download: size and kind are checked, a web page is not taken for a package, and a foreign link is never asked for
    {
        FakeHttp http;
        const auto zip = make_stored_zip({{"village-coop-v0.3/Install.cmd", "@echo off\r\n"}});
        const std::vector<uint8_t> gz = {0x1f, 0x8b, 8, 0, 1, 2, 3, 4};
        std::vector<uint8_t> got;
        std::string err;
        http.pages[base + "a.zip"] = zip;
        http.pages[base + "a.tar.gz"] = gz;
        CHECK(download_re8_asset(http, {"a.zip", base + "a.zip", zip.size()}, HostOs::Windows, got, err, nullptr) && got == zip);
        CHECK(download_re8_asset(http, {"a.tar.gz", base + "a.tar.gz", gz.size()}, HostOs::Linux, got, err, nullptr) && got == gz);
        CHECK(download_re8_asset(http, {"a.zip", base + "a.zip", 0}, HostOs::Windows, got, err, nullptr));  // no size given: not checked
        CHECK(!download_re8_asset(http, {"a.zip", base + "a.zip", zip.size() + 1}, HostOs::Windows, got, err, nullptr) && has(err, "cut off") && got.empty());
        CHECK(!download_re8_asset(http, {"a.zip", base + "a.zip", zip.size()}, HostOs::Linux, got, err, nullptr) && has(err, ".tar.gz"));  // a zip is not a Linux package
        CHECK(!download_re8_asset(http, {"a.tar.gz", base + "a.tar.gz", gz.size()}, HostOs::Windows, got, err, nullptr) && has(err, ".zip"));
        http.pages[base + "page.zip"] = bytes_of("<html>sign in to the hotel wifi</html>");
        CHECK(!download_re8_asset(http, {"page.zip", base + "page.zip", 0}, HostOs::Windows, got, err, nullptr) && has(err, "web page"));
        const size_t asked = http.asked.size();
        CHECK(!download_re8_asset(http, {"a.zip", "https://evil.example/a.zip", 1}, HostOs::Windows, got, err, nullptr) && has(err, "not one of RE8-coop") && http.asked.size() == asked);
        CHECK(!download_re8_asset(http, {"missing.zip", base + "missing.zip", 1}, HostOs::Windows, got, err, nullptr) && has(err, "404"));
    }

    // unpacking: the package's own folder, and nothing outside the target
    {
        const fs::path dest = tmp / "re8_unpack";
        fs::remove_all(dest);
        const auto zip = make_stored_zip({{"village-coop-v0.3/Install.cmd", "@echo off\r\n"}, {"village-coop-v0.3/reframework/autorun/coop8_menu.lua", "-- menu\n"},
                                          {"village-coop-v0.3/", ""}, {"Install.cmd", "top"}});
        std::vector<std::string> names;
        std::string err;
        CHECK(extract_zip_to(zip, dest, names, err) && names.size() == 3 && read_bytes(dest / "village-coop-v0.3" / "reframework" / "autorun" / "coop8_menu.lua") == bytes_of("-- menu\n"));
        CHECK(find_in_names(names, "install.cmd") == "Install.cmd" && find_in_names(names, "Uninstall.cmd").empty());  // the shortest, any case
        names.erase(std::remove(names.begin(), names.end(), "Install.cmd"), names.end());
        CHECK(find_in_names(names, "Install.cmd") == "village-coop-v0.3/Install.cmd");
        const auto evil = make_stored_zip({{"village-coop-v0.3/Install.cmd", "ok"}, {"../outside.txt", "no"}});
        const fs::path dest2 = tmp / "re8_unpack_evil" / "inner";
        fs::remove_all(tmp / "re8_unpack_evil");
        CHECK(!extract_zip_to(evil, dest2, names, err) && has(err, "not allowed") && names.empty() && !fs::exists(dest2) && !fs::exists(tmp / "re8_unpack_evil" / "outside.txt"));
        CHECK(!extract_zip_to(bytes_of("not a zip at all"), dest2, names, err));
        CHECK(safe_folder_name("v0.3") == "v0.3" && safe_folder_name("a b/c") == "a_b_c" && safe_folder_name("..") == "release" && safe_folder_name("") == "release" &&
              safe_folder_name("../x") == "_x" && safe_folder_name("v0.3-rc_1") == "v0.3-rc_1");
    }

    // SteamID64: what the installers ask for; a good one goes to the installer, anything else leaves the question to it (Windows)
    CHECK(is_steam_id64("76561198000000001") && !is_steam_id64("") && !is_steam_id64("7656119800000000") && !is_steam_id64("765611980000000011") && !is_steam_id64("86561198000000001") &&
          !is_steam_id64("7656119800000000x") && !is_steam_id64(" 76561198000000001") && !is_steam_id64("76561198000000001; rm -rf /"));
    CHECK(windows_installer_args("76561198000000001") == "-FriendId 76561198000000001" && windows_installer_args("x").empty() && windows_installer_args("").empty());

    // the Linux side: quoting, the Wine path, the script and its log
    CHECK(sh_quote("abc") == "'abc'" && sh_quote("it's") == "'it'\\''s'" && sh_quote("a b") == "'a b'" && sh_quote("") == "''");
    CHECK(unix_to_wine_path("/home/deck/MoldedTogether") == "Z:\\home\\deck\\MoldedTogether" && unix_to_wine_path("/") == "Z:\\" && unix_to_wine_path("relative") == "relative" && unix_to_wine_path("").empty());
    const std::string script = linux_install_script("/home/deck/it's here", "village-coop-v0.3-linux.tar.gz", "76561198000000001", "install.log");
    CHECK(script.compare(0, 10, "#!/bin/sh\n") == 0 && has(script, "cd '/home/deck/it'\\''s here' || exit 1") && has(script, "tar xzf 'village-coop-v0.3-linux.tar.gz'") &&
          has(script, "bash install-linux.sh --yes --friend-id 76561198000000001") && has(script, "log=\"$PWD/\"'install.log'") && has(script, "run > \"$log\" 2>&1 < /dev/null") && has(script, kRe8DoneMarker) &&
          script.find('\r') == std::string::npos);
    CHECK(!has(linux_install_script("/d", "a.tar.gz", "1; rm -rf /", "l"), "--friend-id") && !has(linux_install_script("/d", "a.tar.gz", "1; rm -rf /", "l"), "rm -rf"));  // only a real SteamID64 reaches the shell
    int status = -1;
    CHECK(parse_linux_done(std::string("lines\n") + kRe8DoneMarker + "0\n", status) && status == 0);
    CHECK(parse_linux_done(std::string(kRe8DoneMarker) + "3", status) && status == 3);
    CHECK(!parse_linux_done("lines\nbut not done\n", status) && !parse_linux_done(std::string(kRe8DoneMarker) + "x", status));
    size_t shown = 0;
    const std::string log1 = "one\ntwo\npart";  // the last line is not finished: it waits
    CHECK(log_news(log1, shown) == "one\ntwo\n" && shown == 8 && log_news(log1, shown).empty());
    const std::string log2 = log1 + "ial\n" + kRe8DoneMarker + "0\n";
    CHECK(log_news(log2, shown) == "partial\n" && shown == log2.size());  // the marker line is not shown; the program says the result itself
    shown = 999;  // a log that was started over: read it again
    CHECK(log_news("a\n", shown) == "a\n");
    CHECK(describe_asset({"village-coop-v0.3.zip", "u", 71000}) == "village-coop-v0.3.zip (70 KB)" && describe_asset({"a.tar.gz", "u", 1500000}) == "a.tar.gz (1.4 MB)" && describe_asset({"a", "u", 0}) == "a");

#ifndef _WIN32
    // The script for real, with this machine's sh and tar: it unpacks a package in a folder with a space and a quote in its name, runs the package's install-linux.sh
    // with the right arguments, and ends with the done-marker (the exit status of the package's script).
    if (std::system("tar --version > /dev/null 2>&1") == 0) {
        const fs::path root = tmp / "re8_sh" / "it's a dir";
        fs::remove_all(tmp / "re8_sh");
        fs::create_directories(root / "village-coop-v9.9");
        {
            std::ofstream f(root / "village-coop-v9.9" / "install-linux.sh", std::ios::binary);
            f << "echo \"installing with: $*\"\nif [ \"$1\" = \"--yes\" ] && [ \"$2\" = \"--friend-id\" ] && [ \"$3\" = \"76561198000000001\" ]; then exit 0; fi\nexit 7\n";
        }
        const std::string tar_cmd = "cd '" + (tmp / "re8_sh" / "it'\\''s a dir").string() + "' && tar czf village-coop-v9.9-linux.tar.gz village-coop-v9.9 && rm -r village-coop-v9.9";
        CHECK(std::system(tar_cmd.c_str()) == 0 && fs::exists(root / "village-coop-v9.9-linux.tar.gz"));
        for (const bool good_id : {true, false}) {
            fs::remove(root / "install.log");
            const std::string id = good_id ? "76561198000000001" : "76561198000000002";  // a different id makes the package's script exit 7: the status comes through
            {
                std::ofstream f(root / "run-installer.sh", std::ios::binary);
                f << linux_install_script(root.string(), "village-coop-v9.9-linux.tar.gz", id, "install.log");
            }
            const int rc = std::system(("sh '" + (tmp / "re8_sh" / "it'\\''s a dir").string() + "/run-installer.sh'").c_str());
            const std::string text = text_of_file(root / "install.log");
            int st = -1;
            CHECK(parse_linux_done(text, st) && st == (good_id ? 0 : 7) && (rc != 0) == !good_id);
            CHECK(has(text, "installing with: --yes --friend-id " + id) && has(log_news(text, shown = 0), "installing with"));
        }
        {  // a package that is not what it should be (no install-linux.sh) ends with a clear line and a failing status, not a hang
            fs::remove(root / "install.log");
            fs::create_directories(root / "other");
            {
                std::ofstream f(root / "other" / "readme.txt");
                f << "x";
            }
            CHECK(std::system(("cd '" + (tmp / "re8_sh" / "it'\\''s a dir").string() + "' && tar czf wrong.tar.gz other").c_str()) == 0);
            std::ofstream f(root / "run-installer.sh", std::ios::binary);
            f << linux_install_script(root.string(), "wrong.tar.gz", "76561198000000001", "install.log");
            f.close();
            CHECK(std::system(("sh '" + (tmp / "re8_sh" / "it'\\''s a dir").string() + "/run-installer.sh'").c_str()) != 0);
            int st = -1;
            const std::string text = text_of_file(root / "install.log");
            CHECK(has(text, "the package has no install-linux.sh") && parse_linux_done(text, st) && st == 1);
        }
    }
#endif
}

// ---- (12.31, 30 Nov) the Resident Evil 8 tab's folder box, its "Installed:" row and its "Updates:" row (src/re8_coop.hpp, "the game folder, and what the installer left in it").
static void test_re8_folder_and_updates(const fs::path& tmp) {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    const fs::path root = tmp / "re8_folder";
    fs::remove_all(root);

    // ---- finding the game in Steam's libraries: the manifest names the folder, the usual folder name is the fallback, and only a folder with re8.exe counts
    const fs::path steam = root / "Steam", lib2 = root / "Library Two";
    write_text(steam / "steamapps" / "libraryfolders.vdf", "\"libraryfolders\"\n{\n  \"0\" { \"path\" \"" + steam.generic_string() + "\" }\n  \"1\" { \"path\" \"" + lib2.generic_string() + "\" }\n}\n");
    CHECK(!find_re8_in_libraries(steam_library_roots(steam, false)).has_value());  // nothing installed yet
    write_text(steam / "steamapps" / "common" / "Resident Evil Village BIOHAZARD VILLAGE" / "readme.txt", "no exe here");
    CHECK(!find_re8_in_libraries(steam_library_roots(steam, false)).has_value());  // a folder with the right name but no re8.exe is not the game
    write_text(lib2 / "steamapps" / "appmanifest_1196590.acf", "\"AppState\"\n{\n  \"appid\" \"1196590\"\n  \"installdir\" \"Odd Name\"\n}\n");
    write_text(lib2 / "steamapps" / "common" / "Odd Name" / "re8.exe", "MZ");
    const auto found = find_re8_in_libraries(steam_library_roots(steam, false));
    CHECK(found.has_value() && *found == lib2 / "steamapps" / "common" / "Odd Name" && looks_like_re8(*found));
    write_text(steam / "steamapps" / "common" / "Resident Evil Village BIOHAZARD VILLAGE" / "re8.exe", "MZ");  // now the first library has it too, with no manifest
    const auto first = find_re8_in_libraries(steam_library_roots(steam, false));
    CHECK(first.has_value() && *first == steam / "steamapps" / "common" / "Resident Evil Village BIOHAZARD VILLAGE");  // the Steam folder itself is looked at first
    CHECK(steam_library_roots(steam, false).size() == 2 && steam_library_roots(steam, false)[0] == steam && steam_library_roots(steam, false)[1] == lib2);  // (12.32) the Steam folder listed in its own file is not a second library
    CHECK(steam_library_roots(root / "nothing here", false).size() == 1);  // no libraryfolders.vdf: only the folder itself
    // Under Wine the vdf's Unix paths are turned into Z:\ paths
    write_text(root / "Steam2" / "steamapps" / "libraryfolders.vdf", "\"libraryfolders\"\n{\n  \"1\" { \"path\" \"/run/media/deck/sd card\" }\n}\n");
    const auto wl = steam_library_roots(root / "Steam2", true);
    CHECK(wl.size() == 2 && wl[1].u8string() == "Z:\\run\\media\\deck\\sd card");
    CHECK(steam_library_roots(root / "Steam2", false)[1].generic_string() == "/run/media/deck/sd card");
    CHECK(!looks_like_re8(root / "nowhere") && !looks_like_re8(steam));

    // ---- a Wine path back to the Unix path the Linux installer needs
    std::string u;
    CHECK(wine_to_unix_path("Z:\\home\\deck\\.local\\share\\Steam\\steamapps\\common\\RE", u) && u == "/home/deck/.local/share/Steam/steamapps/common/RE");
    CHECK(wine_to_unix_path("z:/home/deck/a b", u) && u == "/home/deck/a b" && wine_to_unix_path("Z:\\home\\deck\\x\\", u) && u == "/home/deck/x");
    CHECK(wine_to_unix_path("Z:\\\\home\\\\deck", u) && u == "/home/deck");
    CHECK(!wine_to_unix_path("C:\\Games\\RE8", u) && u.empty() && !wine_to_unix_path("Z:\\", u) && !wine_to_unix_path("Z:", u) && !wine_to_unix_path("relative\\path", u) && !wine_to_unix_path("", u));
    const std::string round = "/home/deck/it's a dir/Steam";
    CHECK(wine_to_unix_path(unix_to_wine_path(round), u) && u == round);

    // ---- the version the installed mod says it is
    CHECK(re8_version_in_script("-- menu\nlocal VERSION = \"0.3\"\nlocal x = 1\n") == "0.3");
    CHECK(re8_version_in_script("local VERSION='0.4.1'") == "0.4.1" && re8_version_in_script("local   VERSION   =   \"v1.0\"") == "v1.0");
    CHECK(re8_version_in_script("").empty() && re8_version_in_script("local MY_VERSION = \"9.9\"\n").empty() && re8_version_in_script("local VERSION = nil").empty() &&
          re8_version_in_script("local VERSION = \"unknown\"").empty() && re8_version_in_script("VERSION = \"this is a very long text that is not a version number\"").empty());
    CHECK(re8_version_in_script("local MY_VERSION = \"9.9\"\nlocal VERSION = \"0.3\"\n") == "0.3");  // a longer name before it is skipped, the real line is found

    // ---- looking inside a game folder
    const fs::path game = root / "game";
    CHECK(!inspect_re8_install(game).folder_ok && !inspect_re8_install(game).installed() && !inspect_re8_install(game).partly());  // no folder at all
    write_text(game / "re8.exe", "MZ");
    Re8Install in = inspect_re8_install(game);
    CHECK(in.folder_ok && !in.installed() && !in.partly() && in.scripts == 0 && in.version.empty() && in.missing().size() == 3);  // the game alone
    write_text(game / "dinput8.dll", "x");
    in = inspect_re8_install(game);
    CHECK(in.refw && !in.installed() && in.partly() && in.missing().size() == 2 && in.missing()[0] == "coop8_menu.lua" && in.missing()[1] == "CoopNet.cs");  // REFramework alone: a partial install
    for (const char* name : {"ghost", "story", "enemies", "world", "menu"}) write_text(game / "reframework" / "autorun" / (std::string("coop8_") + name + ".lua"), "-- script\n");
    write_text(game / "reframework" / "autorun" / "coop8_menu.lua", "local VERSION = \"0.3\"\n");
    write_text(game / "reframework" / "autorun" / "someone_elses_mod.lua", "-- not ours\n");
    in = inspect_re8_install(game);
    CHECK(in.menu && !in.plugin && in.scripts == 5 && in.version == "0.3" && !in.installed() && in.partly() && in.missing().size() == 1 && in.missing()[0] == "CoopNet.cs");  // another mod's script is not counted
    write_text(game / "reframework" / "plugins" / "source" / "CoopNet.cs", "// plugin\n");
    in = inspect_re8_install(game);
    CHECK(in.installed() && !in.partly() && in.missing().empty() && in.version == "0.3" && in.scripts == 5 && in.dev_files.empty());
    write_text(game / "reframework" / "autorun" / "coop8_saveguard.lua", "-- blocks saving\n");
    write_text(game / "reframework" / "data" / "coop8_run.lua", "-- dev\n");
    in = inspect_re8_install(game);
    CHECK(in.installed() && in.scripts == 5 && in.dev_files.size() == 2 && in.dev_files[0] == "coop8_run.lua" && in.dev_files[1] == "coop8_saveguard.lua");  // development files are named, not counted

    // ---- the rows
    CHECK(has(describe_re8_install("", Re8Install{}, ""), "No folder picked yet"));
    CHECK(has(describe_re8_install("C:\\x", inspect_re8_install(root / "empty folder"), ""), "re8.exe is not in that folder"));
    const std::string ok_line = describe_re8_install(game.string(), in, "v0.3");
    CHECK(has(ok_line, "Installed in this folder: co-op v0.3, 5 scripts, the network plugin and REFramework.") && has(ok_line, "coop8_run.lua") && has(ok_line, "block saving"));
    fs::remove(game / "reframework" / "autorun" / "coop8_saveguard.lua");
    fs::remove(game / "reframework" / "data" / "coop8_run.lua");
    CHECK(!has(describe_re8_install(game.string(), inspect_re8_install(game), ""), "development file"));
    fs::remove(game / "reframework" / "plugins" / "source" / "CoopNet.cs");
    CHECK(has(describe_re8_install(game.string(), inspect_re8_install(game), ""), "Only partly installed: CoopNet.cs is missing. Install / update co-op puts the files back."));
    fs::remove(game / "dinput8.dll");
    CHECK(has(describe_re8_install(game.string(), inspect_re8_install(game), ""), "dinput8.dll, CoopNet.cs are missing"));
    const fs::path bare = root / "bare game";
    write_text(bare / "re8.exe", "MZ");
    CHECK(has(describe_re8_install(bare.string(), inspect_re8_install(bare), ""), "Not installed in this folder yet. Install / update co-op downloads it") &&
          has(describe_re8_install(bare.string(), inspect_re8_install(bare), "v0.2"), "installed v0.2 before") );
    write_text(bare / "reframework" / "autorun" / "coop8_menu.lua", "-- no version line\n");
    write_text(bare / "dinput8.dll", "x");
    write_text(bare / "reframework" / "plugins" / "source" / "CoopNet.cs", "//");
    CHECK(has(describe_re8_install(bare.string(), inspect_re8_install(bare), ""), "co-op (version could not be read)"));

    // ---- the update row: the folder's own version against the newest release's tag
    CHECK(compare_re8_versions("0.3", "v0.3") == Re8Compare::UpToDate && compare_re8_versions("v0.3", "0.3") == Re8Compare::UpToDate);
    CHECK(compare_re8_versions("0.3", "v0.4") == Re8Compare::UpdateAvailable && compare_re8_versions("0.9", "v0.10") == Re8Compare::UpdateAvailable);  // numbers, not text
    CHECK(compare_re8_versions("0.4", "v0.3") == Re8Compare::Ahead && compare_re8_versions("", "v0.3") == Re8Compare::Unknown && compare_re8_versions("0.3", "latest") == Re8Compare::Unknown);
    CHECK(has(describe_re8_update("0.3", "v0.3", "", false), "Up to date: v0.3 is the newest release."));
    CHECK(has(describe_re8_update("0.3", "v0.4", "", false), "A newer release is out: v0.4 (you have v0.3). Install / update co-op gets it."));
    CHECK(has(describe_re8_update("0.5", "v0.4", "", false), "You have v0.5; the newest release on GitHub is v0.4."));
    CHECK(has(describe_re8_update("", "v0.4", "", false), "The newest release is v0.4. Nothing to compare with yet"));
    CHECK(has(describe_re8_update("beta", "v0.4", "", false), "could not be compared"));
    CHECK(describe_re8_update("0.3", "", "", false) == "Not checked yet." && has(describe_re8_update("0.3", "v0.4", "", true), "Checking GitHub"));
    CHECK(has(describe_re8_update("0.3", "v0.4", "GitHub did not answer", false), "Could not check: GitHub did not answer") && !has(describe_re8_update("0.3", "v0.4", "x", false), "newer"));

    // ---- the words on the page
    CHECK(ui_theme::re8_folder_label() == "RE8 folder:" && ui_theme::re8_installed_label() == "Installed:" && ui_theme::re8_updates_label() == "Updates:" &&
          ui_theme::re8_check_button() == "Check now" && ui_theme::re8_auto_label() == "Check for updates when this opens");

    // ---- the folder reaches both installers (only when it is safe to say)
    CHECK(windows_installer_args("76561198000000001", "C:\\Games\\RE Village") == "-FriendId 76561198000000001 -GameDir \"C:\\Games\\RE Village\"");
    CHECK(windows_installer_args("", "C:\\Games\\RE Village\\") == "-GameDir \"C:\\Games\\RE Village\"");  // a closing \ is cut: it would eat the quote
    CHECK(windows_installer_args("", "").empty() && windows_installer_args("x", "").empty() && windows_installer_args("76561198000000001").find("GameDir") == std::string::npos);
    CHECK(cmd_safe_game_dir("C:\\a&b").empty() && cmd_safe_game_dir("C:\\100%").empty() && cmd_safe_game_dir("C:\\a\"b").empty() && cmd_safe_game_dir("C:\\a^b").empty() &&
          cmd_safe_game_dir("C:\\a|b").empty() && cmd_safe_game_dir("C:\\a!b").empty() && cmd_safe_game_dir("C:\\a>b").empty() && cmd_safe_game_dir("  ").empty());
    CHECK(windows_installer_args("76561198000000001", "C:\\a&calc").find("GameDir") == std::string::npos && windows_installer_args("76561198000000001", "C:\\a&calc").find("calc") == std::string::npos);
    CHECK(cmd_safe_game_dir("D:\\Steam Library (x86)\\common\\RE") == "D:\\Steam Library (x86)\\common\\RE");
    const std::string sh = linux_install_script("/d", "a.tar.gz", "76561198000000001", "l", "/home/deck/it's here/RE");
    CHECK(has(sh, "bash install-linux.sh --yes --friend-id 76561198000000001 --game-dir '/home/deck/it'\\''s here/RE'"));
    // (12.32) with no folder handed over the script looks for the game itself (re8_find_game) and passes what it found; a folder that was handed over is passed as it is, with no search
    CHECK(!has(linux_install_script("/d", "a.tar.gz", "76561198000000001", "l"), "--game-dir '") && !has(linux_install_script("/d", "a.tar.gz", "76561198000000001", "l", "relative/path"), "--game-dir '") &&
          !has(linux_install_script("/d", "a.tar.gz", "76561198000000001", "l", ""), "--game-dir '"));
    CHECK(has(linux_install_script("/d", "a.tar.gz", "76561198000000001", "l"), "gd=$(re8_find_game)") && has(linux_install_script("/d", "a.tar.gz", "76561198000000001", "l", "relative/path"), "re8_find_game() {") &&
          has(linux_install_script("/d", "a.tar.gz", "76561198000000001", "l"), "--game-dir \"$gd\""));
    CHECK(!has(sh, "re8_find_game") && has(sh, "--game-dir '/home/deck/it'\\''s here/RE'"));
}

// ---- (12.51, 4 Dec, alpha 11) the Linux home folder from inside Wine / Proton (src/re8_coop.hpp) -------------------------------------------------------------
// The owner's 4 Dec notes: the RE8 installer said "HOME is not set inside this program". Wine never hands HOME to a Windows program, so every route here is one that does not need it.
// ---- (12.53, 4 Dec) Linux Steam's signed-in account (registry.vdf) and the Steam overlay's noise in the installer log ------------------------------------------------
static void test_linux_steam_account_and_noise(const fs::path&) {
    const std::string reg =
        "\"Registry\"\n{\n\t\"HKCU\"\n\t{\n\t\t\"Software\"\n\t\t{\n\t\t\t\"Valve\"\n\t\t\t{\n\t\t\t\t\"Steam\"\n\t\t\t\t{\n"
        "\t\t\t\t\t\"AutoLoginUser\"\t\t\"someone\"\n\t\t\t\t\t\"ActiveProcess\"\n\t\t\t\t\t{\n\t\t\t\t\t\t\"pid\"\t\t\"2840\"\n"
        "\t\t\t\t\t\t\"SteamClientDll\"\t\t\"/home/deck/.local/share/Steam/linux32/steamclient.so\"\n\t\t\t\t\t\t\"ActiveUser\"\t\t\"39751\"\n"
        "\t\t\t\t\t}\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n";
    CHECK(parse_registry_vdf_active_user(reg) == 39751u);
    CHECK(steam64_from_account(parse_registry_vdf_active_user(reg)) == 76561197960265728ULL + 39751ULL);
    std::string off = reg;
    off.replace(off.find("\"39751\""), 7, "\"0\"");
    CHECK(parse_registry_vdf_active_user(off) == 0u);  // Steam running, nobody signed in
    CHECK(parse_registry_vdf_active_user("\"Registry\" { \"HKCU\" { } }") == 0u);  // no ActiveProcess at all
    CHECK(parse_registry_vdf_active_user("\"ActiveProcess\" { \"pid\" \"1\" } \"ActiveUser\" \"55\"") == 0u);  // an ActiveUser outside the block is not it
    CHECK(parse_registry_vdf_active_user("\"activeprocess\"{\"activeuser\" \"77\"}") == 77u);  // key case does not matter
    CHECK(parse_registry_vdf_active_user("\"ActiveProcess\"{\"ActiveUser\" \"99999999999\"}") == 0u);  // not a 32-bit number
    // (12.68, 6 Dec: SteamOS + Proton said "Steam does not seem to be running") the other sources: SteamUser + loginusers.vdf, and the most recent account while Steam runs
    CHECK(parse_registry_vdf_active_pid(reg) == 2840u);
    const std::string lu = "\"users\"\n{\n\t\"76561198000000001\"\n\t{\n\t\t\"AccountName\"\t\t\"OtherOne\"\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n"
                           "\t\"76561198000000002\"\n\t{\n\t\t\"AccountName\"\t\t\"deckplayer\"\n\t\t\"MostRecent\"\t\t\"1\"\n\t}\n}\n";
    CHECK(parse_loginusers_by_login(lu, "OTHERONE") == 76561198000000001ULL && parse_loginusers_by_login(lu, "nobody") == 0 && parse_loginusers_by_login(lu, "") == 0);
    CHECK(pick_signed_in_account(39751u, "otherone", true, lu).account == 39751u);                      // the registry still wins
    CHECK(pick_signed_in_account(0, "otherone", false, lu).account == account_from_steam64(76561198000000001ULL));  // Steam started us as that login
    CHECK(pick_signed_in_account(0, "", true, lu).account == account_from_steam64(76561198000000002ULL));          // running: the most recent one
    CHECK(pick_signed_in_account(0, "", false, lu).account == 0u);                                        // not running, nothing to go on: still "not running"
    CHECK(linux_log_noise("ERROR: ld.so: object '/home/deck/.local/share/Steam/steamrt32/gameoverlayrenderer.so' from LD_PRELOAD cannot be preloaded (wrong ELF class: ELFCLASS32): ignored."));
    CHECK(linux_log_noise("pid 20478 != 20477, skipping destruction (fork without exec?)"));
    CHECK(!linux_log_noise("Updating village-coop v0.3 -> v0.5.8") && !linux_log_noise("ERROR: the game folder was not found") && !linux_log_noise(""));
}

static void test_linux_home(const fs::path&) {
    const std::string nul(1, '\0');
    const std::string deck_environ = "LANG=en_US.UTF-8" + nul + "HOME=/home/deck" + nul + "XDG_DATA_HOME=/home/deck/.local/share" + nul + "HOMEDRIVE=C:" + nul;
    const std::string deck_status = "Name:\tre7mp.exe\nUmask:\t0022\nUid:\t1000\t1000\t1000\t1000\nGid:\t1000\t1000\t1000\t1000\n";
    const std::string deck_passwd = "root:x:0:0:root:/root:/bin/bash\ndeck:x:1000:1000:Steam Deck User:/home/deck:/bin/bash\n";

    // the Proton case from the notes: HOME empty, no WINEHOMEDIR, the Windows user is "steamuser"; the process's own environment has it
    {
        LinuxHomeHints h;
        h.proc_environ = deck_environ;
        h.user_name = "steamuser";
        const LinuxHome r = find_linux_home(h);
        CHECK(r.path == "/home/deck" && r.how.find("/proc/self/environ") != std::string::npos);
    }
    // HOME wins when something did set it (trailing slashes dropped); a relative or root value is not a home folder
    {
        LinuxHomeHints h;
        h.home_env = "/home/anna//";
        h.proc_environ = deck_environ;
        CHECK(find_linux_home(h).path == "/home/anna");
        h.home_env = "relative/dir";
        CHECK(find_linux_home(h).path == "/home/deck");  // skipped, the next route answers
        h.home_env = "/";
        CHECK(find_linux_home(h).path == "/home/deck");
    }
    // WINEHOMEDIR (an NT path) when Wine offers it, both prefix spellings; a path that is not on the Linux drive is no answer
    {
        LinuxHomeHints h;
        h.wine_home_dir = "\\??\\Z:\\home\\kira";
        CHECK(find_linux_home(h).path == "/home/kira" && find_linux_home(h).how == "Wine's WINEHOMEDIR");
        h.wine_home_dir = "\\\\?\\Z:\\home\\kira\\";
        CHECK(find_linux_home(h).path == "/home/kira");
        h.wine_home_dir = "\\??\\C:\\users\\steamuser";
        h.proc_environ = deck_environ;
        CHECK(find_linux_home(h).path == "/home/deck");  // C: is the prefix, not the home
    }
    // no HOME in the environment (it could not be read): the Linux user id from /proc/self/status picks the /etc/passwd line, even though Wine's user name is "steamuser"
    {
        LinuxHomeHints h;
        h.proc_status = deck_status;
        h.passwd = deck_passwd;
        h.user_name = "steamuser";
        const LinuxHome r = find_linux_home(h);
        CHECK(r.path == "/home/deck" && r.how.find("user id 1000") != std::string::npos);
        h.proc_status = "Name:\tx\n";  // no Uid line: the user name is the last name-based try
        h.user_name = "deck";
        CHECK(find_linux_home(h).path == "/home/deck" && find_linux_home(h).how.find("by user name") != std::string::npos);
        h.user_name = "steamuser";
        CHECK(find_linux_home(h).path.empty());  // nothing matches, and no /home folders were given
        // the uid line must win over a user that merely shares the name
        h.proc_status = deck_status;
        h.passwd = "steamuser:x:1001:1001::/home/other:/bin/sh\r\n" + deck_passwd;
        CHECK(find_linux_home(h).path == "/home/deck");
        // a placeholder home is no home
        h.passwd = "deck:x:1000:1000::/nonexistent:/usr/sbin/nologin\n";
        CHECK(find_linux_home(h).path.empty());
    }
    // the folders under /home: the only one; the Deck's "deck" among several; hidden folders and lost+found do not count
    {
        LinuxHomeHints h;
        h.home_subfolders = {"lost+found", ".cache", "mira"};
        CHECK(find_linux_home(h).path == "/home/mira" && find_linux_home(h).how == "the only folder under /home");
        h.home_subfolders = {"mira", "deck"};
        CHECK(find_linux_home(h).path == "/home/deck");
        h.home_subfolders = {"mira", "tom"};
        const LinuxHome none = find_linux_home(h);
        CHECK(none.path.empty() && none.tried.find("several user folders") != std::string::npos);
    }
    // nothing at all: empty answer, and the "tried" line names every route so a bug report shows what this computer gave
    {
        const LinuxHome none = find_linux_home(LinuxHomeHints{});
        CHECK(none.path.empty() && none.how.empty());
        CHECK(none.tried.find("HOME is not set") != std::string::npos && none.tried.find("WINEHOMEDIR is not set") != std::string::npos &&
              none.tried.find("Linux environment could not be read") != std::string::npos && none.tried.find("/etc/passwd") != std::string::npos && none.tried.find("/home has no user folders") != std::string::npos);
    }
    // environ_value: whole names only (HOME is not HOMEDRIVE), empty values, NUL or newline separated, the last entry without a separator
    {
        CHECK(environ_value(deck_environ, "HOME") == "/home/deck" && environ_value(deck_environ, "HOMEDRIVE") == "C:" && environ_value(deck_environ, "XDG_DATA_HOME") == "/home/deck/.local/share");
        CHECK(environ_value("A=1\nHOME=/h/x\nB=2", "HOME") == "/h/x" && environ_value("A=1" + nul + "HOME=/last", "HOME") == "/last");
        CHECK(environ_value("HOMEDRIVE=C:" + nul, "HOME").empty() && environ_value("HOME=" + nul, "HOME").empty() && environ_value("", "HOME").empty() && environ_value("HOME=/a", "").empty());
    }
}

// ---- (12.32, 2 Dec) the Linux game search, and the SteamID64 from Steam's own files (src/re8_coop.hpp) ---------------------------------------------------------
static void test_re8_linux_and_steam_people(const fs::path& tmp) {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    const fs::path root = tmp / "re8_people";
    fs::remove_all(root);

    // the places Steam may be on Linux / SteamOS
    {
        const auto g = linux_steam_root_guesses("/home/deck/", "/data/share");
        CHECK(!g.empty() && g[0] == "/data/share/Steam");
        CHECK(std::find(g.begin(), g.end(), "/home/deck/.local/share/Steam") != g.end() && std::find(g.begin(), g.end(), "/home/deck/.steam/steam") != g.end() &&
              std::find(g.begin(), g.end(), "/home/deck/.var/app/com.valvesoftware.Steam/.local/share/Steam") != g.end() &&
              std::find(g.begin(), g.end(), "/home/deck/.var/app/com.valvesoftware.Steam/data/Steam") != g.end() && std::find(g.begin(), g.end(), "/home/deck/snap/steam/common/.local/share/Steam") != g.end());
        CHECK(std::find(linux_steam_root_guesses("", "").begin(), linux_steam_root_guesses("", "").end(), "/home/deck/.local/share/Steam") != linux_steam_root_guesses("", "").end());  // no HOME: the Deck's own user
        CHECK(linux_steam_root_guesses("relative", "also/relative").front() == "/home/deck/.local/share/Steam");
    }

    // drives mounted under /run/media, /media or /mnt: a Steam library one or two levels down (the SD card)
    {
        const fs::path mnt = root / "mnt";
        fs::create_directories(mnt / "card one" / "steamapps");
        fs::create_directories(mnt / "deck" / "card two" / "SteamLibrary" / "steamapps");
        fs::create_directories(mnt / "stick" / "documents");
        const auto libs = mounted_libraries({mnt, root / "does not exist"});
        CHECK(libs.size() == 2 && std::find(libs.begin(), libs.end(), mnt / "card one") != libs.end() && std::find(libs.begin(), libs.end(), mnt / "deck" / "card two" / "SteamLibrary") != libs.end());
        CHECK(mounted_libraries({mnt}, 1).size() <= 1);  // the cap
    }

    // what was looked at
    {
        fs::create_directories(root / "steam_here" / "steamapps");
        fs::create_directories(root / "not_steam");
        const auto lines = explain_re8_search({root / "missing", root / "not_steam", root / "steam_here"}, false);
        CHECK(lines.size() == 3 && has(lines[0], "not there") && has(lines[1], "no steamapps folder") && has(lines[2], "a Steam folder") && has(lines[2], "re8.exe is in none"));
    }

    // Steam's two files, as text
    const std::string login =
        "\"users\"\n{\n\t\"76561198000000001\"\n\t{\n\t\t\"AccountName\"\t\t\"alpha\"\n\t\t\"PersonaName\"\t\t\"Alpha One\"\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n"
        "\t\"76561198000000002\"\n\t{\n\t\t\"AccountName\"\t\t\"beta\"\n\t\t\"PersonaName\"\t\t\"\"\n\t\t\"MostRecent\"\t\t\"1\"\n\t}\n\t\"notanid\"\n\t{\n\t\t\"AccountName\"\t\t\"x\"\n\t}\n}\n";
    size_t recent = 99;
    const auto accounts = parse_loginusers(login, &recent);
    CHECK(accounts.size() == 2 && accounts[0].id == 76561198000000001ULL && accounts[0].name == "Alpha One" && accounts[1].id == 76561198000000002ULL && accounts[1].name == "beta" && recent == 1);  // no profile name: the account name
    CHECK(parse_loginusers("", nullptr).empty() && parse_loginusers("\"users\" { ", nullptr).empty() && parse_loginusers("garbage {{{ }}} \"a\"", nullptr).empty());
    const std::string cfg =
        "\"UserLocalConfigStore\"\n{\n\t\"Software\"\n\t{\n\t\t\"Valve\"\n\t\t{\n\t\t\t\"Steam\"\n\t\t\t{\n\t\t\t\t\"friends\"\n\t\t\t\t{\n\t\t\t\t\t\"999999\"\n\t\t\t\t\t{\n\t\t\t\t\t\t\"name\"\t\t\"wrong place\"\n\t\t\t\t\t}\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n"
        "\t\"friends\"\n\t{\n\t\t\"PersonaName\"\t\t\"Beta\"\n\t\t\"100000001\"\n\t\t{\n\t\t\t\"name\"\t\t\"Zed\"\n\t\t\t\"avatar\"\t\t\"abc\"\n\t\t}\n"
        "\t\t\"76561198012345678\"\n\t\t{\n\t\t\t\"name\"\t\t\"alice\"\n\t\t}\n\t\t\"100000002\"\n\t\t{\n\t\t\t\"avatar\"\t\t\"no name\"\n\t\t}\n"
        "\t\t\"39734274\"\n\t\t{\n\t\t\t\"name\"\t\t\"me myself\"\n\t\t}\n\t\t\"12345678901\"\n\t\t{\n\t\t\t\"name\"\t\t\"too long to be an account\"\n\t\t}\n\t}\n}\n";
    const auto friends = parse_localconfig_friends(cfg);
    CHECK(friends.size() == 3 && friends[0].name == "alice" && friends[0].id == 76561198012345678ULL && friends[1].name == "me myself" && friends[1].id == 76561198000000002ULL &&
          friends[2].name == "Zed" && friends[2].id == 76561198060265729ULL);  // sorted by name without regard to case; a nameless entry and a number that is no account are left out; the wrong block is not read
    CHECK(parse_localconfig_friends("").empty() && parse_localconfig_friends("\"UserLocalConfigStore\" { }").empty());

    // a Steam folder on disk: who is signed in, and their friends (not themselves)
    {
        const fs::path steam = root / "Steam";
        write_text(steam / "config" / "loginusers.vdf", login);
        write_text(steam / "userdata" / "39734274" / "config" / "localconfig.vdf", cfg);
        write_text(steam / "userdata" / "1" / "config" / "localconfig.vdf", "\"UserLocalConfigStore\" { \"friends\" { \"5\" { \"name\" \"other account's friend\" } } }");
        const auto people = read_steam_local_people(steam);
        CHECK(people.found_steam && people.me.id == 76561198000000002ULL && people.accounts.size() == 2 && people.accounts[0].id == 76561198000000002ULL && people.accounts[1].id == 76561198000000001ULL);  // the one who signed in last comes first
        CHECK(people.friends.size() == 2 && people.friends[0].name == "alice" && people.friends[1].name == "Zed" && people.note.empty());
        CHECK(describe_person(people.friends[1]) == "Zed (76561198060265729)" && describe_person({76561198060265729ULL, ""}) == "76561198060265729");
        // no loginusers.vdf: you are not known, and the friends file with the most names is used
        fs::remove(steam / "config" / "loginusers.vdf");
        const auto blind = read_steam_local_people(steam);
        CHECK(blind.found_steam && blind.me.id == 0 && blind.friends.size() == 3 && !blind.note.empty());
        CHECK(!read_steam_local_people(root / "no steam here").found_steam && read_steam_local_people(root / "no steam here").friends.empty());
    }

#ifndef _WIN32
    // the game search of the Linux script, for real: a fake home whose Steam folder lists a library (a path with a space, on an "SD card"), once in the new format and once in the old one
    {
        const fs::path home = root / "home" / "deck";
        const fs::path steam = home / ".local" / "share" / "Steam";
        const fs::path sd = root / "SD card" / "SteamLibrary", old_lib = root / "Old Library";
        write_text(steam / "steamapps" / "libraryfolders.vdf",
                   "\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"" + steam.string() + "\"\n\t}\n\t\"1\"\n\t{\n\t\t\"path\"\t\t\"" + sd.string() + "\"\n\t}\n}\n");
        write_text(steam / "config" / "libraryfolders.vdf", "\"LibraryFolders\"\n{\n\t\"TimeNextStatsReport\"\t\t\"1\"\n\t\"1\"\t\t\"" + old_lib.string() + "\"\n}\n");
        const std::string script = linux_install_script("/d", "a.tar.gz", "76561198000000001", "l");
        const size_t b = script.find("re8_find_game() {"), e = script.find("\n}\n", b);
        CHECK(b != std::string::npos && e != std::string::npos);
        write_text(root / "finder.sh", script.substr(b, e + 3 - b) + "re8_find_game\n");
        const auto run_finder = [&]() {
            fs::remove(root / "finder.out");
            const std::string cmd = "HOME='" + home.string() + "' XDG_DATA_HOME='' sh '" + (root / "finder.sh").string() + "' > '" + (root / "finder.out").string() + "' 2>/dev/null";
            const int rc = std::system(cmd.c_str());
            std::string out = text_of_file(root / "finder.out");
            while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
            return std::make_pair(rc, out);
        };
        CHECK(run_finder().second.empty());  // no game anywhere: it prints nothing (and still succeeds)
        write_text(sd / "steamapps" / "common" / "Odd Folder" / "re8.exe", "MZ");
        CHECK(run_finder().second == (sd / "steamapps" / "common" / "Odd Folder").string());  // found through the new libraryfolders.vdf, in a folder with a space
        fs::remove_all(root / "SD card");
        write_text(old_lib / "steamapps" / "common" / "Another" / "re8.exe", "MZ");
        CHECK(run_finder().second == (old_lib / "steamapps" / "common" / "Another").string());  // found through the old format
        fs::remove_all(old_lib);
        write_text(steam / "steamapps" / "common" / "Resident Evil Village BIOHAZARD VILLAGE" / "re8.exe", "MZ");
        CHECK(run_finder().second == (steam / "steamapps" / "common" / "Resident Evil Village BIOHAZARD VILLAGE").string());  // and in Steam's own folder
    }
#endif
}

static void test_ui_theme() {
    using namespace ui_theme;
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    // Both modes are readable: text, notes, boxes and the white / black on a tab's colour keep a contrast of at least 4.5 : 1 (WCAG's limit for normal text)
    for (const bool dark : {false, true}) {
        const Palette p = palette(dark);
        CHECK(contrast(p.text, p.window) >= 7.0 && contrast(p.muted, p.window) >= 4.5 && contrast(p.text, p.panel) >= 4.5 && contrast(p.muted, p.panel) >= 4.5);
        CHECK(contrast(p.edit_text, p.edit_bg) >= 7.0);
        CHECK(contrast(p.on_accent, p.accent_re7) >= 4.5 && contrast(p.on_accent, p.accent_re8) >= 4.5);  // the selected tab
        CHECK(contrast(p.accent_re7, p.panel) >= 1.4 && contrast(p.accent_re8, p.panel) >= 1.4);  // the shown tab stands out from the other one
        CHECK(contrast(p.accent_re7, p.accent_re8) >= 1.25);  // and the two games' tabs are told apart
        CHECK(accent_of(p, Game::Re7) == p.accent_re7 && accent_of(p, Game::Re8) == p.accent_re8 && p.accent_re7 != p.accent_re8);
        CHECK(p.window <= 0xFFFFFF && p.border <= 0xFFFFFF);
    }
    for (const bool dark : {false, true}) {  // (13.108) Resident Evil 8's own colours: readable too, and colder than the tapes'
        const Palette p = palette_re8(dark);
        CHECK(contrast(p.text, p.window) >= 7.0 && contrast(p.muted, p.window) >= 4.5 && contrast(p.text, p.panel) >= 4.5 && contrast(p.muted, p.panel) >= 4.5 && contrast(p.edit_text, p.edit_bg) >= 7.0);
        CHECK(contrast(p.on_accent, p.accent_re8) >= 4.5 && contrast(p.accent_re8, p.panel) >= 1.4 && contrast(p.knob, p.switch_on) >= 4.5 && contrast(p.knob, p.switch_off) >= 4.5);
        CHECK((p.window & 255u) > ((p.window >> 16) & 255u));
    }
    for (const Palette& p : {palette_mold(), palette_winter()}) {  // (13.143, 13.145)
        for (const uint32_t c : {p.text, p.muted, p.accent_re7, p.accent_re8}) CHECK(contrast(c, p.window) >= 4.5 && contrast(c, p.panel) >= 4.5);
        CHECK(contrast(p.edit_text, p.edit_bg) >= 4.5 && contrast(p.on_accent, p.accent_re7) >= 4.5);
    }
    CHECK(luminance(palette(true).window) < luminance(palette(false).window));  // the dark one really is darker
    CHECK(palette(true).window != palette(false).window && palette(true).text != palette(false).text);
    CHECK(contrast(0x000000, 0xFFFFFF) > 20.9 && contrast(0x000000, 0xFFFFFF) < 21.1 && contrast(0x777777, 0x777777) == 1.0);  // the measure itself
    // re7mp.ini: theme=dark|light; anything else follows the Windows setting
    CHECK(theme_from_ini("dark", false) && theme_from_ini(" Dark\r", false) && !theme_from_ini("light", true) && !theme_from_ini("LIGHT", true));
    CHECK(theme_from_ini("", true) && !theme_from_ini("", false) && theme_from_ini("blue", true) && !theme_from_ini("1", false));
    CHECK(std::string(theme_ini_value(true)) == "dark" && std::string(theme_ini_value(false)) == "light");
    CHECK(theme_from_ini(theme_ini_value(true), false) && !theme_from_ini(theme_ini_value(false), true));  // what is written is what is read back
    // The words: the buttons say what a click does; the credit line is the one the owners asked for; the RE8 tab says it is not built
    CHECK(theme_button_text(true) == "Light mode" && theme_button_text(false) == "Dark mode");
    for (const bool dark : {false, true}) {  // RE7 is orange, RE8 is gold (red high, green middle / high, blue low)
        const Palette p = palette(dark);
        const auto r = [](uint32_t c) { return (c >> 16) & 255u; };
        const auto g = [](uint32_t c) { return (c >> 8) & 255u; };
        const auto b = [](uint32_t c) { return c & 255u; };
        CHECK(r(p.accent_re7) >= 0xD0 && g(p.accent_re7) >= 0x60 && g(p.accent_re7) <= 0xA0 && b(p.accent_re7) <= 0x40);
        CHECK(r(p.accent_re8) >= 0xD0 && g(p.accent_re8) >= 0xA0 && b(p.accent_re8) <= 0x50);
        CHECK(g(p.accent_re8) > g(p.accent_re7));  // gold is the yellower one
    }
    CHECK(tab_title(Game::Re7) == "Resident Evil 7" && tab_title(Game::Re8) == "Resident Evil 8");  // (12.31, 29 Nov) the RE8 tab is real now: no "(soon)"
    // (12.31, 16:33) the red BioRand menu and the on / off switches (green pill, knob right = ON; red pill, knob left = OFF; white knob)
    for (const bool dark : {false, true}) {
        const Palette p = palette(dark);
        CHECK(contrast(p.on_biorand, p.accent_biorand) >= 4.5);                 // the white on the red of the selected BioRand menu
        CHECK(contrast(p.accent_biorand, p.window) >= 3.0 && contrast(p.accent_biorand, p.panel) >= 2.2);  // the red stands out from the window and the other buttons
        CHECK(contrast(p.knob, p.switch_on) >= 4.5 && contrast(p.knob, p.switch_off) >= 4.5);  // the knob is seen on both tracks
        CHECK(contrast(p.switch_on, p.window) >= 2.5 && contrast(p.switch_off, p.window) >= 2.5);  // and the pill on the window
        CHECK(p.switch_on != p.switch_off);  // the two states are told apart by colour as well as by the knob
        const auto r = [](uint32_t c) { return (c >> 16) & 255u; };
        const auto g = [](uint32_t c) { return (c >> 8) & 255u; };
        const auto b = [](uint32_t c) { return c & 255u; };
        CHECK(r(p.accent_biorand) >= 0xC0 && g(p.accent_biorand) <= 0x40 && b(p.accent_biorand) <= 0x40);  // it is red
        CHECK(g(p.switch_on) > r(p.switch_on) && g(p.switch_on) > b(p.switch_on));                         // ON is green
        CHECK(r(p.switch_off) > g(p.switch_off) && r(p.switch_off) > b(p.switch_off));                     // OFF is red
        CHECK(p.knob == 0xFFFFFF);
    }
    CHECK(accent_of(palette(true), Game::BioRand) == palette(true).accent_biorand && accent_of(palette(false), Game::BioRand) == palette(false).accent_biorand);
    CHECK(accent_of(palette(true), Game::BioRand) != accent_of(palette(true), Game::Re7) && accent_of(palette(true), Game::BioRand) != accent_of(palette(true), Game::Re8));
    CHECK(game_of_page(1) == Game::Re7 && game_of_page(2) == Game::Re8 && game_of_page(3) == Game::BioRand && game_of_page(0) == Game::Re7 && game_of_page(9) == Game::Re7);
    // (13.55) the BioRand page works: it says it is experimental, not tried, that everyone needs the same ZIP and a new game, and what to leave off
    CHECK(tab_title(Game::BioRand) == "BioRand 7" && has(seed_page_heading(), "BioRand 7") && has(seed_page_heading(), "EXPERIMENTAL"));
    CHECK(has(seed_page_text(), "made by the BioRand team, not by us") && has(seed_page_text(), "NOT been played through") && has(seed_site_note(), "switch OFF: random enemies, extra enemies and random events") && has(seed_site_note(), "Only the HOST"));
    CHECK(has(seed_others_note(), "One click") && has(seed_others_note(), "NEW GAME") && std::string(kBioRandSite) == "https://re7.biorand.net" && seed_site_button()[0] == '1' && seed_add_button()[0] == '2');
    {
        bool plain_b = true;
        for (const char c : seed_page_text() + seed_page_heading() + seed_site_button() + seed_site_note() + seed_add_note() + seed_others_note() + seed_add_button() + seed_remove_button() + tab_title(Game::BioRand)) plain_b = plain_b && (c == '\r' || c == '\n' || (c >= 32 && c < 127));
        CHECK(plain_b);
    }
    CHECK(credit_line() == "Made by kingkiller1195 and croissant" && app_title() == "Molded Together Launcher");
    // (12.31, 29 Nov) the Resident Evil 8 tab: croissant's mod, the package for this system, Start through Steam
    CHECK(has(re8_heading(), "co-op by croissant"));
    CHECK(has(re8_text(false), "Windows") && has(re8_text(false), "Install.cmd") && !has(re8_text(false), "install-linux.sh") && !has(re8_text(false), "Proton"));
    CHECK(has(re8_text(true), "Linux / SteamOS") && has(re8_text(true), "install-linux.sh") && !has(re8_text(true), "Install.cmd") && has(re8_text(true), "SteamID64 has to be filled in"));
    CHECK(has(re8_text(false), "github.com/xXCroissantXx/RE8-coop") && has(re8_text(true), "github.com/xXCroissantXx/RE8-coop") && has(re8_text(false), "Start runs Resident Evil Village through Steam"));
    CHECK(re8_friend_hint(true) != re8_friend_hint(false) && has(re8_friend_hint(true), "needed") && has(re8_friend_hint(false), "installer asks") && has(re8_friend_label(), "SteamID64"));
    CHECK(re8_install_button() == "Install / update co-op" && re8_start_button() == "Start Resident Evil 8" && re8_releases_button() == "Releases page" && has(re8_copy_button(), "launch option"));
    CHECK(has(re8_launch_note(), "Launch Options") && has(re8_launch_note(), "REFramework") && has(re8_launch_note(), "Linux / SteamOS"));
    CHECK(has(re8_status_text(""), "Not installed from here yet") && has(re8_status_text("v0.3"), "Installed from here: v0.3") && !has(re8_status_text("v0.3"), "Not installed"));
    {
        const std::string win = re8_confirm_text("v0.3", "village-coop-v0.3.zip (70 KB)", false), lin = re8_confirm_text("v0.3", "village-coop-v0.3-linux.tar.gz (1.4 MB)", true);
        CHECK(has(win, "Install Resident Evil 8 co-op v0.3?") && has(win, "village-coop-v0.3.zip (70 KB)") && has(win, "github.com/xXCroissantXx/RE8-coop") && has(win, "Install.cmd") &&
              has(win, "A window opens") && has(win, "Saves are never touched.") && !has(win, "background") && !has(win, "dinput8.dll.backup"));
        CHECK(has(lin, "village-coop-v0.3-linux.tar.gz (1.4 MB)") && has(lin, "install-linux.sh in the background") && has(lin, "dinput8.dll.backup") && has(lin, "Saves are never touched.") && !has(lin, "Install.cmd"));
    }
    CHECK(kRe8SteamAppId == 1196590 && steam_run_url(kRe8SteamAppId) == "steam://rungameid/1196590" && std::string(kRe8LaunchOption) == "WINEDLLOVERRIDES=\"dinput8=n,b\" %command%");
    bool plain = true;
    for (const bool lx : {false, true}) {
        for (const char c : re8_text(lx) + re8_heading() + credit_line() + re8_friend_hint(lx) + re8_confirm_text("v0.3", "f.zip (1 KB)", lx)) plain = plain && (c == '\r' || c == '\n' || (c >= 32 && c < 127));
    }
    for (const char c : re8_friend_label() + re8_install_button() + re8_start_button() + re8_releases_button() + re8_copy_button() + re8_launch_note() + re8_status_text("v0.3") + app_title() +
                        tab_title(Game::Re8)) plain = plain && (c == '\r' || c == '\n' || (c >= 32 && c < 127));
    CHECK(plain);  // plain ASCII: it is drawn by the window's own font in any language setting
    // The death box's words: the modes with the script's own labels, one calm line each, and the experimental one says so
    CHECK(kDeathModeFirst == 2 && kDeathModeLast == 4 && std::string(death_mode_label(1)) == death_mode_label(4) && std::string(death_mode_label(2)) == "Shared fate: both players die");
    CHECK(has(death_mode_label(3), "tape recorder") && has(death_mode_label(3), "EXPERIMENTAL") && has(death_mode_label(4), "Downed and revive"));
    CHECK(std::string(death_mode_label(0)) == death_mode_label(4) && std::string(death_mode_label(9)) == death_mode_label(4));  // out of range = the default's words
    for (int m = kDeathModeFirst; m <= kDeathModeLast; ++m) {
        const int other = m == kDeathModeLast ? kDeathModeFirst : m + 1;
        CHECK(std::string(death_mode_note(m)).size() > 20 && std::string(death_mode_note(m)).size() < 100);  // one row of the window
        CHECK(std::string(death_mode_label(m)) != death_mode_label(other) && std::string(death_mode_note(m)) != death_mode_note(other));
    }
    CHECK(has(death_mode_note(3), "Experimental") && has(death_mode_note(3), "free camera") && !has(death_mode_note(4), "xperimental"));
    CHECK(!death_auto_matters(2) && death_auto_matters(3) && death_auto_matters(4));
    CHECK(std::string(death_auto_label()) == "An autosave brings a dead player back too");
    CHECK(has(balance_text(), "WARNING: experimental") && has(balance_heading(), "EXPERIMENTAL") && balance_hint(75, 40, 150, "%") == "preset 75% (40 to 150)");  // (13.23, 13.55)
}

// ---- (13.24) the lobby for up to 4: roster and kick texts, the next host, the hub over the mock Steam ----------------------------------------------
static void test_lobby4() {
    const uint64_t A = 76561198000000001ULL, B = 76561198000000002ULL, C = 76561198000000003ULL, D = 76561198000000004ULL, H = 76561198900000009ULL;
    // texts
    Roster r;
    r.epoch = 3;
    r.host = H;
    r.next = B;
    r.members = {{H, "Hana|x"}, {A, "Al"}, {B, "Bo~b"}};
    Roster back;
    CHECK(parse_roster(roster_text(r), back) && back.epoch == 3 && back.host == H && back.next == B && back.members.size() == 3 &&
          back.members[0].name == "Hana|x" && back.members[2].name == "Bo~b");
    const std::string hs = std::to_string(H), as = std::to_string(A);
    CHECK(!parse_roster("roster|1|3|" + hs + "|0", back));                                      // nobody in it
    CHECK(!parse_roster("roster|1|3|" + hs + "|0|" + as + "~a", back));                         // the host is not in it
    CHECK(!parse_roster("roster|1|3|" + hs + "|0|" + hs + "~h|" + hs + "~h", back));            // a member twice
    CHECK(!parse_roster("roster|1|3|" + hs + "|0|" + hs + "~h|1~a|2~b|3~c|4~d", back));         // more than 4
    CHECK(!parse_roster("lobby|1|3|" + hs + "|" + hs + "|x", back));
    CHECK(parse_roster("roster|1|1|" + hs + "||" + hs + "~h", back) && back.next == 0);       // an empty next host
    uint64_t k = 0;
    CHECK(parse_kick(kick_text(A), k) && k == A);
    {   // (13.88) the hours on RE7: the message, the words, and Steam's file (the app's number is in it several times)
        uint64_t hid = 0;
        int hm = 0;
        CHECK(parse_hours(hours_text(A, 18838), hid, hm) && hid == A && hm == 18838);
        CHECK(!parse_hours("hours|1|0|5", hid, hm) && !parse_hours("hours|1|5", hid, hm) && !parse_hours("hours|1|5|-1", hid, hm) && !parse_hours("hours|1|5|99999999999", hid, hm));
        CHECK(hours_shown(18838) == "313 h on RE7" && hours_shown(59) == "under 1 h on RE7" && hours_shown(-1).empty());
        const std::string vdf = "\"x\"\n{\n\t\"418370\"\t\t\"5000}{\"\n\t\"418370\"\n\t{\n\t\t\"minutes\"\t\"30\"\n\t}\n\t\"418370\"\n\t{\n\t\t\"cloud\"\n\t\t{\n\t\t\t\"Playtime\"\t\"7\"\n\t\t}\n\t\t\"Playtime2wks\"\t\"9\"\n\t\t\"Playtime\"\t\t\"18838\"\n\t}\n}";
        CHECK(parse_app_playtime(vdf, 418370) == 18838 && parse_app_playtime(vdf, 41837) == -1 && parse_app_playtime("\"418370\" { \"Playtime", 418370) == -1 && parse_app_playtime("", 418370) == -1);
    }
    CHECK(!parse_kick("kick|1|0", k) && !parse_kick("kick|1|x", k) && !parse_kick("kick|2|5", k));
    std::mt19937_64 rng(7);
    CHECK(pick_next_host({}, rng) == 0);
    std::set<uint64_t> picked;
    for (int i = 0; i < 200; ++i) {
        const uint64_t p = pick_next_host({A, B, C}, rng);
        CHECK(p == A || p == B || p == C);
        picked.insert(p);
    }
    CHECK(picked.size() == 3);  // random, not always the same one

    // the lobby: the one who opens it hosts, even with the higher Steam ID
    bool ans = false;
    Lobby h;
    h.reset(H, 0);
    h.start_as_hub();
    CHECK(h.i_host() && h.epoch() == 1);
    CHECK(!h.heard(0, A, A, "Al", ans) && h.i_host() && ans);  // A's old-rule record (epoch 0) loses; ours goes back
    Lobby a;
    a.reset(A, H);
    CHECK(a.i_host());  // the old rule, until the hub's record comes
    CHECK(a.heard(1, H, H, "Hana", ans) && a.host() == H);
    // the roster, then the host leaves: everybody takes the same next host
    std::vector<std::pair<uint64_t, std::string>> mem = {{H, "Hana"}, {A, "Al"}, {B, "Bo"}, {C, "Cy"}};
    CHECK(!a.adopt(1, H, B, mem) && a.size() == 4 && a.next_host() == B);
    Lobby b, c;
    b.reset(B, H);
    c.reset(C, H);
    b.adopt(1, H, B, mem);
    c.adopt(1, H, B, mem);
    CHECK(a.left(H) && b.left(H) && c.left(H));
    CHECK(a.host() == B && b.host() == B && c.host() == B && b.i_host() && a.epoch() == 2 && b.epoch() == 2 && c.epoch() == 2);
    // no next host named: the lowest id still here
    Lobby c2;
    c2.reset(C, H);
    c2.adopt(1, H, 0, mem);
    CHECK(c2.left(H) && c2.host() == A);
    // a roster without us, or behind ours, is not taken
    Lobby d;
    d.reset(D, H);
    CHECK(!d.adopt(1, H, B, mem) && d.size() == 2);
    CHECK(!a.adopt(1, H, B, mem) && a.host() == B);
    // a joiner leaving (or kicked) does not move the host; the next host is forgotten when it was them
    h.heard(1, H, B, "Bo", ans);
    h.set_next_host(B);
    CHECK(!h.left(B) && h.i_host() && h.next_host() == 0);
    // a two-player game: the host leaving makes you the host
    Lobby two;
    two.reset(A, B);
    two.heard(0, A, B, "Bo", ans);
    std::string why;
    CHECK(two.transfer(B, why) && two.host() == B);  // A handed it to B, then B left
    CHECK(two.left(B) && two.i_host());

    // the hub over the mock Steam: H opens it; A, B, C, D knock (D is one too many)
    auto net = std::make_shared<MockSteamHub>();
    auto now = std::chrono::steady_clock::now();
    auto clk = [&] { return now; };
    std::string err, st;
    auto api_a = std::make_unique<MockSteamApi>(net, A, "Al");
    auto api_b = std::make_unique<MockSteamApi>(net, B, "Bo");
    auto api_c = std::make_unique<MockSteamApi>(net, C, "Cy");
    auto api_d = std::make_unique<MockSteamApi>(net, D, "Di");
    auto th = SteamTransport::create_hub(std::make_unique<MockSteamApi>(net, H, "Hana"), 3, err);
    CHECK(th != nullptr && th->hub() && th->peer_id() == 0);
    if (!th) return;
    th->set_clock_for_tests(clk);
    CHECK(th->take_status(st) && st.find("lobby is open for up to 3") != std::string::npos);
    uint8_t buf[64];
    CHECK(!th->send("x", 1));          // nobody to send to yet
    CHECK(th->recv(buf, sizeof(buf), 0) == 0);  // the friends' sessions are accepted now
    auto ta = SteamTransport::create(std::move(api_a), H, err);
    auto tb = SteamTransport::create(std::move(api_b), H, err);
    auto tc = SteamTransport::create(std::move(api_c), H, err);
    auto td = SteamTransport::create(std::move(api_d), H, err);
    for (auto* t : {ta.get(), tb.get(), tc.get(), td.get()}) t->set_clock_for_tests(clk);
    th->recv(buf, sizeof(buf), 0);
    CHECK(th->peer_id() == A);  // the first who reached it is the primary
    CHECK((th->extra_ids() == std::vector<uint64_t>{B, C}));
    CHECK(th->extra_connected(B) && th->extra_connected(C));
    // game data only with the primary
    CHECK(th->send("game", 4));
    CHECK(ta->recv(buf, sizeof(buf), 0) == 4 && std::memcmp(buf, "game", 4) == 0);
    CHECK(tb->recv(buf, sizeof(buf), 0) == 0 && tb->connected());  // B heard the hub's hello, nothing else
    // the lobby's messages with the others
    CHECK(tb->send("lobby", 5));
    th->recv(buf, sizeof(buf), 0);
    uint64_t from = 0;
    std::vector<uint8_t> dd;
    CHECK(th->recv_extra(from, dd) && from == B && dd.size() == 5);
    CHECK(!th->recv_extra(from, dd));
    CHECK(th->send_to(C, "hi", 2) && tc->recv(buf, sizeof(buf), 0) == 2);
    CHECK(!th->send_to(D, "no", 2));  // D is not in
    // kicking the primary: its slot goes to B; A is refused from now on, and D gets the free slot
    th->ban(A);
    CHECK(th->peer_id() == B && (th->extra_ids() == std::vector<uint64_t>{C}) && th->is_banned(A));
    CHECK(ta->send("still here", 10));
    CHECK(th->recv(buf, sizeof(buf), 0) == 0);
    now += std::chrono::milliseconds(1100);
    td->recv(buf, sizeof(buf), 0);  // D says hello again
    th->recv(buf, sizeof(buf), 0);
    CHECK((th->extra_ids() == std::vector<uint64_t>{C, D}));
    // silence: the extras leave, then the primary (a hub only)
    now += std::chrono::milliseconds(kJoinerGoneMs + 1000);
    th->recv(buf, sizeof(buf), 0);
    std::set<uint64_t> left;
    uint64_t g = 0;
    while (th->take_left(g)) left.insert(g);
    CHECK((left == std::set<uint64_t>{B, C, D}) && th->peer_id() == 0 && th->extra_ids().empty());
    // a joiner whose host changed talks to the new one
    tc->retarget(B);
    CHECK(tc->peer_id() == B);
    // a two-player host (no hub) that kicks its partner stays alone
    auto net2 = std::make_shared<MockSteamHub>();
    auto p1 = SteamTransport::create(std::make_unique<MockSteamApi>(net2, A, "Al"), B, err);
    auto p2 = SteamTransport::create(std::make_unique<MockSteamApi>(net2, B, "Bo"), A, err);
    CHECK(p1 && p2);
    if (!p1 || !p2) return;
    p2->send("a", 1);
    CHECK(p1->recv(buf, sizeof(buf), 0) == 1);
    p1->ban(B);
    CHECK(p1->peer_id() == 0 && !p1->connected());
    p2->send("b", 1);
    CHECK(p1->recv(buf, sizeof(buf), 0) == 0);
}

// ---- (13.9998) the black box recorder (recorder.hpp) -------------------------------------------
static void test_recorder() {
    const Recorder::Clock::time_point t0 = Recorder::Clock::now();
    const auto at = [&](double ms) { return t0 + std::chrono::microseconds(static_cast<long long>(ms * 1000)); };
    PositionPacket p{};
    p.x = -3.21f; p.y = 0.02f; p.z = 7.95f; p.qy = 0.71f; p.qw = 0.71f; p.flags = 1024;
    {   // rates: 60 poses and 30 snapshots in one second
        Recorder r;
        r.start("13.9998", 1, 2, t0);
        for (int i = 0; i < 60; ++i) r.pose(1, p, at(i * 1000.0 / 60));
        for (int i = 0; i < 60; ++i) r.pose(2, p, at(i * 1000.0 / 60));  // each player has their own rate
        for (int i = 0; i < 30; ++i) r.enemies(RecDir::Out, "T512.300;Em3000,1.20,0", at(i * 1000.0 / 30));
        const std::string t = r.box_text();
        const int n1 = rec_count(t, "\"pose\",1,"), n2 = rec_count(t, "\"pose\",2,"), e = rec_count(t, "\"en\",\"out\",\"T512.300;Em3000,1.20,0\"]");
        CHECK(n1 >= 10 && n1 <= 11 && n2 >= 10 && n2 <= 11);
        CHECK(e >= 5 && e <= 6);
        CHECK(t.find("{\"re7mp_rec\":1,\"build\":\"13.9998\",\"mode\":\"box\",\"slot\":1,\"players\":2,") == 0);
        CHECK(t.find("[0,\"pose\",1,-3.21,0.02,7.95,0,0.71,0,0.71,1024]\n") != std::string::npos);
        CHECK(rec_all_json(t) && t.size() == r.box_bytes());
    }
    {   // messages: once, the limit, chat, launcher kinds
        Recorder r;
        r.start("b", 1, 2, t0);
        r.message(RecDir::Out, 65, "hands", true, at(1));
        for (int i = 0; i < 40; ++i) r.message(RecDir::In, 27, "l|" + std::to_string(i), false, at(100 + i * 10));
        CHECK(rec_count(r.box_text(), "\"skip\",\"msg\",27,20]") == 1);  // said even if nothing comes after it
        r.message(RecDir::In, 27, "l|later", false, at(1300));
        r.message(RecDir::Out, 1, "hello there", false, at(1400));
        r.message(RecDir::Out, 64, "c|Alice|hello there", false, at(1500));  // the lobby's chat: name and words
        r.message(RecDir::In, 65001, "76561", false, at(1600));
        const std::string t = r.box_text();
        CHECK(rec_count(t, "hands") == 0);
        CHECK(rec_count(t, "\"msg\",\"in\",27,") == 21 && rec_count(t, "\"skip\",\"msg\",27,20]") == 1);
        CHECK(rec_count(t, "\"msg\",\"out\",1,\"(chat 11)\"]") == 1 && rec_count(t, "\"msg\",\"out\",64,\"(chat 19)\"]") == 1);
        CHECK(rec_count(t, "hello") == 0 && rec_count(t, "Alice") == 0);
        CHECK(rec_count(t, "65001") == 0);
        CHECK(rec_all_json(t));
    }
    {   // ten minutes, then start() again
        Recorder r;
        r.start("b", 2, 2, t0);
        for (int s = 0; s <= 660; ++s) r.mark(1, at(s * 1000.0));
        auto l = rec_lines(r.box_text());
        CHECK(l.size() > 2 && l[0].find("re7mp_rec") != std::string::npos && rec_time(l[1]) >= 60000 && rec_time(l.back()) == 660000);
        r.start("b", 2, 2, at(700000));
        r.mark(1, at(700005));
        l = rec_lines(r.box_text());
        CHECK(l.size() == 2 && l[1] == "[5,\"mark\",1]");
    }
    {   // very busy: 4 MB, whole seconds go, a mark with its second
        Recorder r;
        r.start("b", 1, 2, t0);
        r.mark(1, at(500));
        const std::string big(3000, 'x');
        for (int i = 0; i < 600 * 5; ++i) r.enemies(RecDir::In, big, at(i * 200.0 + 1));
        const std::string t = r.box_text();
        CHECK(r.box_bytes() <= 4000000 && r.box_bytes() > 3900000 && t.size() == r.box_bytes());
        CHECK(rec_count(t, "\"mark\"") == 0);
        const auto l = rec_lines(t);
        CHECK(rec_time(l[1]) >= 1000 && static_cast<long long>(rec_time(l[1])) % 1000 == 1);  // a second is there whole or not at all
    }
    {   // odd texts, odd numbers
        Recorder r;
        r.start("b", 1, 2, t0);
        r.message(RecDir::In, 30, "a \"quote\" and \\ slash", false, at(1));
        r.message(RecDir::In, 30, std::string("bad \xff\xfe utf \x01 8"), false, at(2));
        r.enemies(RecDir::In, std::string("cut \xe2\x82"), at(3));
        PositionPacket q = p;
        q.x = std::nanf("");
        q.y = INFINITY;
        r.pose(1, q, at(4));
        r.team(2, std::nanf(""), 100, true, false, at(5));
        r.see("{\"ch\":5,\"e\":[]}", at(6));
        r.see("{\"ch\":5", at(7));       // cut off: left out
        r.see("[1,2]", at(8));           // not an object: left out
        r.see("{\"a\":\n1}", at(9));     // would break the line in two: left out
        r.link(false, at(10));
        r.link(true, at(11));
        r.slot(2, at(12));
        const std::string t = r.box_text();
        CHECK(rec_all_json(t));
        CHECK(rec_count(t, "\"a \\\"quote\\\" and \\\\ slash\"") == 1);
        CHECK(rec_count(t, "\"see\"") == 1 && rec_count(t, "[6,\"see\",{\"ch\":5,\"e\":[]}]") == 1);
        CHECK(rec_count(t, "[10,\"link\",0]") == 1 && rec_count(t, "[11,\"link\",1]") == 1 && rec_count(t, "[12,\"slot\",2]") == 1);
        CHECK(rec_lines(t).size() == 1 + 3 + 1 + 1 + 1 + 3);
    }
}

// The recorder fed by two engines over TCP, the text cleaned as a bug report is, and the copy kept on disk.
static void test_recorder_engines(const fs::path& tmp) {
    Engine host, join;
    Config ch, cj;
    ch.data_dir = tmp / "rec_host";
    cj.data_dir = tmp / "rec_join";
    ch.mode = cj.mode = Mode::Network;
    ch.transport = Transport::TcpHost;
    cj.transport = Transport::TcpJoin;
    ch.listen_port = cj.peer_port = 28947;
    cj.peer_host = "127.0.0.1";
    ch.name = "Alice";
    cj.name = "Bob";
    ch.build = cj.build = "13.9998";
    std::string err;
    CHECK(host.start(ch, err) && join.start(cj, err));
    FakeGames games;
    games.add(ch.data_dir, 10.0, 10.0);
    games.add(cj.data_dir, -50.0, 70.0);
    CHECK(wait_for([&] { return host.status().peer_active && join.status().peer_active && host.status().remote_name == "Bob" && join.status().remote_name == "Alice"; }));
    std::this_thread::sleep_for(milliseconds(500));
    write_state(ch.data_dir, 1, "T1.0;Em3000,1.20,0.00,3.00,0,0,0,1,900,1,3,12,4.0");
    write_msgs(ch.data_dir, {{1, 27, "l|door"}, {2, 7, "h|85|100|1"}, {3, 91, ""}});
    write_msgs(cj.data_dir, {{1, 27, "x|1|Bob"}, {2, 1, "a secret word"}});
    write_text(cj.data_dir / "re7mp_see_out.json", "{\"seq\":1,\"s\":\"{\\\"ch\\\":5}\"}");
    CHECK(wait_for([&] {  // the last of each kind
        const std::string a = host.recording_text(), b = join.recording_text();
        return rec_count(a, "\"mark\",1]") && rec_count(b, "\"mark\",1]") && rec_count(a, "x|1|Bob") && rec_count(a, "(chat 13)") && rec_count(b, "\"en\",\"in\"") && rec_count(b, "\"see\"") && rec_count(b, "\"team\"") && rec_count(b, "l|door");
    }));
    std::string th = host.recording_text(), tj = join.recording_text();
    CHECK(rec_all_json(th) && rec_all_json(tj));
    CHECK(rec_lines(th)[0].find("\"build\":\"13.9998\",\"mode\":\"box\",\"slot\":1,") != std::string::npos && rec_lines(tj)[0].find("\"slot\":2,") != std::string::npos);
    for (const auto* t : {&th, &tj}) CHECK(rec_count(*t, "\"pose\",1,1") > 3 && rec_count(*t, "\"pose\",2,-4") + rec_count(*t, "\"pose\",2,-5") > 3 && rec_count(*t, "\"pose\",3,") == 0);
    CHECK(rec_count(th, "\"en\",\"out\",\"T1.0;Em3000,") == 1 && rec_count(tj, "\"en\",\"in\",\"T1.0;Em3000,") == 1);
    CHECK(rec_count(th, "\"msg\",\"out\",27,\"l|door\"") == 1 && rec_count(tj, "\"msg\",\"in\",27,\"l|door\"") == 1);  // sent again until confirmed, recorded once
    CHECK(rec_count(tj, "\"msg\",\"out\",27,\"x|1|Bob\"") == 1 && rec_count(th, "\"msg\",\"in\",27,\"x|1|Bob\"") == 1);
    CHECK(rec_count(th, "\"team\",1,85,100,1,0]") == 1 && rec_count(tj, "\"team\",1,85,100,1,0]") == 1);
    CHECK(rec_count(th, "\"mark\",1]") == 1 && rec_count(tj, "\"mark\",1]") == 1);
    CHECK(rec_count(tj, "\"see\",{\"ch\":5}]") == 1 && rec_count(th, "\"see\"") == 0);
    CHECK(rec_count(th, "secret") == 0 && rec_count(tj, "secret") == 0 && rec_count(th, "\"msg\",\"in\",1,\"(chat 13)\"") == 1);
    for (auto* t : {&th, &tj}) {  // as a bug report does it
        ReportCleaner c;
        c.me("Alice");
        c.other("Bob");
        std::vector<std::pair<std::string, std::string>> f = {{"recording.jsonl", *t}};
        c.clean_files(f);
        CHECK(f[0].second.find("Alice") == std::string::npos && f[0].second.find("Bob") == std::string::npos && f[0].second.find("x|1|(") != std::string::npos);
        CHECK(rec_all_json(f[0].second));
    }
    // the link drops (nothing for 6 s) and comes back
    join.stop();
    CHECK(!join.recording_text().empty());  // still there after Stop
    CHECK(wait_for([&] { return host.recording_text().find("\"link\",0]") != std::string::npos; }));
    CHECK(join.start(cj, err));
    CHECK(wait_for([&] { const std::string t = host.recording_text(); const size_t down = t.find("\"link\",0]"); return down != std::string::npos && t.find("\"link\",1]", down) != std::string::npos; }));
    // (13.138) the connection log saw the same silence; the other launcher was a new one afterwards
    CHECK(wait_for([&] { return read_text(ch.data_dir / "re7mp_link.txt").find("Their launcher was started again.") != std::string::npos; }));
    CHECK(rec_count(join.recording_text(), "l|door") == 0);  // a new start is a new recording
    games.stop();
    host.stop();
    join.stop();
    CHECK(read_text(ch.data_dir / "re7mp_link.txt").find("; the link was up") != std::string::npos || read_text(ch.data_dir / "re7mp_link.txt").find("stopped; still nothing") != std::string::npos);
}

// (13.138) the connection log (link_log.hpp): what each kind of silence is called
static void test_link_log() {
    struct Sim {  // two launchers that send 25 positions a second and a name every 2 s
        LinkLog log;
        long long t = 1000;
        uint32_t seq = 0, session = 7;
        std::string said;
        void take() { for (const auto& l : log.drain()) if (l.tell) said += l.text + "\n"; }
        void run(long long ms, bool they_send, bool arrives, bool game = true) {
            for (const long long end = t + ms; t < end; t += 10) {
                log.pass(t);
                if (they_send && game && t % 40 == 0) { ++seq; if (arrives) { log.heard(t); log.position(t, session, seq); } }
                if (they_send && t % 2000 == 0 && arrives) log.heard(t);
                take();
            }
        }
    };
    const auto after = [](const std::function<void(Sim&)>& f) { Sim s; s.run(20000, true, true); f(s); s.run(10000, true, true); return s; };
    const auto one = [](const std::string& t) { return std::count(t.begin(), t.end(), '\n') == 1; };
    Sim s = after([](Sim&) {});
    CHECK(s.said.empty() && s.log.take_word().empty());
    s = after([](Sim& x) { x.run(4000, false, false); });
    CHECK(s.said.empty());  // a short one is nothing
    s = after([](Sim& x) { x.run(12000, true, false); });  // lost on the way
    CHECK(one(s.said) && s.said.find("They kept sending: it was the connection.") != std::string::npos && s.log.take_word().compare(0, 5, "1|120") == 0);
    s = after([](Sim& x) { x.run(12000, true, false); for (int i = 0; i < 300; ++i) { x.log.heard(x.t); x.log.position(x.t, x.session, x.seq - 299 + static_cast<uint32_t>(i)); } });  // held back, then all at once
    CHECK(one(s.said) && s.said.find("it was the connection.") != std::string::npos);
    s = after([](Sim& x) { x.run(12000, false, false); });
    CHECK(one(s.said) && s.said.find("They sent nothing in that time: their launcher or their PC stood still.") != std::string::npos);
    s = after([](Sim& x) { x.t += 12000; x.seq += 300; });  // our own loop
    CHECK(one(s.said) && s.said.find("This launcher stood still itself for 12.0 s") != std::string::npos && s.log.take_word().compare(0, 5, "1|120") == 0);
    s = after([](Sim& x) { x.run(12000, false, false); x.session = 8, x.seq = 0; });
    CHECK(one(s.said) && s.said.find("Their launcher was started again.") != std::string::npos);
    s = after([](Sim& x) { x.run(9000, true, true, false); x.run(12000, false, false); });  // their game had stopped sending before
    CHECK(one(s.said) && s.said.find("it cannot be told why") != std::string::npos);
    s = after([](Sim& x) { x.log.told("1|12030|12010"); x.log.told("1|8000|40"); x.log.told("nonsense"); x.log.told("1|-5|3"); });
    CHECK(s.said.find("because it stood still itself for 12.0 s (their PC") != std::string::npos && s.said.find("nothing came from you for 8.0 s; it did not stand still itself.") != std::string::npos && std::count(s.said.begin(), s.said.end(), '\n') == 2);
    s = after([](Sim& x) { x.run(12000, false, false); x.log.stop(x.t); });
    CHECK(valid_payload("1|12030|12010"));
}

// (13.103) the launcher's watchdog (watchdog.hpp) and the crash in words (crash_summary.hpp)
static void test_watchdog(const fs::path& tmp) {
    const auto has = [](const std::vector<std::string>& v, const std::string& t) { return std::any_of(v.begin(), v.end(), [&](const auto& l) { return l.find(t) != std::string::npos; }); };
    {
        Beat b;
        WatchLogic w;
        w.add("the engine", &b, 3000);
        long long t = 1000;
        const auto run = [&](long long ms, bool beats) { std::vector<std::string> all; for (const long long end = t + ms; t < end;) { t += 250; if (beats) b.at = t; for (auto& l : w.tick(t)) all.push_back(l); } return all; };
        CHECK(run(10000, false).empty());  // not watched yet
        CHECK(run(10000, true).empty());
        b.step = "receiving";
        b.call = "Steam: receiving";
        const auto stuck = run(20000, false);
        CHECK(stuck.size() == 2 && has(stuck, "the engine stands still since 3.") && has(stuck, "at: receiving / Steam: receiving"));
        const auto on = run(1000, true);
        CHECK(on.size() == 1 && has(on, "goes on; it stood still for 20."));
        t += 30000;  // the PC slept: said once, and nobody is blamed
        const auto slept = run(1000, false);
        CHECK(slept.size() == 1 && has(slept, "the whole PC stood still"));
        CHECK(run(5000, true).empty());
        run(5000, false);
        b.at = 0;
        CHECK(has(run(500, false), "ended after standing still"));
    }
    {   // the real thread, a loop that hangs, the files
        const fs::path d = tmp / "watch";
        std::string text;
        {
            Watchdog w;
            w.start(d, [] { return std::string("memory: fine"); });
            std::thread loop([&] {
                WatchedLoop l(&w.engine);
                watch_step("messages from the game");
                const WatchCall c("reading a game file");
                std::this_thread::sleep_for(std::chrono::milliseconds(4000));
            });
            loop.join();
            std::this_thread::sleep_for(std::chrono::milliseconds(600));
            CHECK(fs::exists(d / "alive.txt"));
            CHECK(has(w.drain(), "messages from the game / reading a game file"));
            w.stop();
            CHECK(!fs::exists(d / "alive.txt"));
        }
        write_text(d / "alive.txt", "then, the engine at: here");
        fs::last_write_time(d / "alive.txt", fs::file_time_type::clock::now() - std::chrono::minutes(5));
        Watchdog again;
        again.start(d, [] { return std::string(); });
        CHECK(has(again.drain(), "did not close properly the last time") );
        again.stop();
        std::ifstream f(d / "watchdog.txt", std::ios::binary);
        text.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        CHECK(text.find("stands still since") != std::string::npos && text.find("launcher closed") != std::string::npos && text.find("then, the engine at: here") != std::string::npos);
    }
    {   // any bytes: no crash of our own
        CHECK(crash_summary("").find("not a crash dump") != std::string::npos);
        std::string junk = "MDMP" + std::string(400, '\xFF');
        CHECK(!crash_summary(junk).empty());
        for (size_t i = 4; i < junk.size(); ++i) { junk[i] = static_cast<char>(i * 7 % 23); crash_summary(junk); }
        if (const char* real = std::getenv("RE7MP_DUMP")) std::printf("%s", crash_summary(read_file_text(real)).c_str());
    }
}

static void test_recorder_files(const fs::path& tmp) {
    {   // a .jsonl stays JSON: an account number outside quotes becomes a small number
        ReportCleaner c;
        c.account(12345678);
        std::vector<std::pair<std::string, std::string>> f = {{"recording.jsonl", "[12345678,\"mark\",1]\n[5,\"msg\",\"in\",30,\"12345678\"]\n"}};
        c.clean_files(f);
        CHECK(rec_all_json(f[0].second) && f[0].second.find("12345678") == std::string::npos);
    }
    const fs::path d = tmp / "recordings";
    CHECK(kept_recording(d, false).empty());
    CHECK(keep_recording(d, "one\n", false) && kept_recording(d, false) == "one\n" && kept_recording(d, true).empty());
    CHECK(keep_recording(d, "one, later\n", true) && kept_recording(d, false) == "one, later\n" && kept_recording(d, true).empty());  // the same session: written over
    CHECK(keep_recording(d, "two\n", false) && kept_recording(d, false) == "two\n" && kept_recording(d, true) == "one, later\n");
    fs::last_write_time(d / "last.jsonl", fs::file_time_type::clock::now() - std::chrono::minutes(61));
    CHECK(kept_recording(d, false).empty());  // over an hour old
    write_text(tmp / "a_file", "x");
    CHECK(!keep_recording(tmp / "a_file", "three\n", false));  // no such folder can be made: false, no exception
}

static void test_other_mods(const fs::path& tmp) {  // (13.999994)
    const fs::path game = tmp / "othermods", run = game / "reframework" / "autorun", plug = game / "reframework" / "plugins", stm = game / "natives" / "stm";
    CHECK(find_other_mods(game).none());  // no folder at all
    // a normal install, with BioRand and REFramework.NET: silent
    for (const char* n : {"re7mp.lua", "re7mp_probe.lua", "BioRand7.lua", "re8_vr.lua"}) write_text(run / n, "re7mp_body");
    for (const char* n : {"re2_sharpness_removal.lua", "re2_smooth_movement.lua", "re2_vr_crosshair.lua", "re2_vr_grenade.lua", "re2_vr_melee.lua", "re4_vr_crosshair.lua"}) write_text(run / n, "--");  // (13.102) REFramework's
    write_text(run / "re7mp" / "vr.lua", "x");
    write_text(run / "coop_old.lua.off", "x");
    write_text(plug / "REFramework.NET.dll", "x");
    write_text(plug / "Ijwhost.dll", "x");
    write_text(plug / "managed" / "Some.Library.dll", "x");
    write_text(stm / "coop" / "character" / "a.user.2", "x");
    write_text(stm / "character" / "skin.tex.35", "x");
    CHECK(find_other_mods(game).none());
    // croissant's, and a second copy of our script
    write_text(run / "coop_dummy.lua", "x");
    write_text(run / "Coop8_menu.lua", "x");
    write_text(run / "re7mp - Copy.lua", "... re7mp_body ...");
    write_text(plug / "source" / "CoopNet.cs", "x");
    CHECK(find_other_mods(game).breaks.size() == 4 && find_other_mods(game).maybe.empty());
    // not known: told, not in the way
    write_text(run / "cooperate.lua", "x");
    write_text(run / "re7_trainer.lua", "x");
    write_text(plug / "Trainer.dll", "x");
    write_text(stm / "level" / "a.scn.20", "x");
    write_text(stm / "level" / "b.scn.20", "x");
    OtherMods m = find_other_mods(game);
    CHECK(m.breaks.size() == 4 && m.maybe.size() == 4 && m.maybe.back() == "natives/stm/level/a.scn.20");
    // VR Reloaded brings re7_*.lua and plugins of its own
    write_text(run / "re7_vr_holster.lua", "x");
    write_text(run / "re7_vr_reload.lua", "x");
    m = find_other_mods(game);
    CHECK(m.breaks.size() == 4 && m.maybe.size() == 2);
    CHECK(write_other_mods(game / "data", m, 5) && write_other_mods(game / "data", OtherMods{}, 6));
    CHECK(read_file_text(game / "data" / "re7mp_mods.json") == "{\"breaks\":[],\"maybe\":[],\"time\":6}\n");
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // (13.66) a test that ends the program would take the lines before it along
    std::set_terminate([] {  // ... and says why
        try {
            if (std::current_exception()) std::rethrow_exception(std::current_exception());
        } catch (const std::exception& e) {
            std::printf("STOPPED by an exception: %s\n", e.what());
        } catch (...) {
            std::printf("STOPPED by an exception\n");
        }
        std::abort();
    });
    const fs::path tmp = fs::temp_directory_path() / "re7mp_test_data";
    fs::remove_all(tmp);
    fs::create_directories(tmp);
    if (std::getenv("RE7MP_ONLY_LOBBY")) {  // (13.24) quick run of the lobby and Steam link checks only
        test_lobby4();
        test_bridge_messages(tmp);  // (13.55) the route lists the script gives with its messages
        test_steam_transport();
        test_steam_hello();
        test_steam_engines(tmp);  // two engines over the mock Steam: the two-player link is unchanged
        test_lobby4_engines(tmp);  // (13.26) three engines: players 3 and 4 seen
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "lobby checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_SAVES")) {  // (13.119) quick run of the co-op save folder only
        test_save_backup(tmp);
        test_coop_folder(tmp); test_coop_limit(tmp); test_delete_save(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "save folder checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_WATCH")) {  // (13.103) quick run of the watchdog and the crash summary only
        test_watchdog(tmp);
        test_link_log();
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "watchdog checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_REC")) {  // (13.9998) quick run of the black box recorder only
        test_recorder();
        test_recorder_files(tmp);
        test_recorder_engines(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "recorder checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_TCP")) {  // (13.24) quick run of the two-engine TCP checks only
        test_tcp_network(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "tcp checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_IP")) {  // (13.9996) quick run of the lobby over an IP address only
        test_ip_lobby(tmp);
        test_order_after_reconnect(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "ip lobby checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_MODS")) {  // (13.999994) quick run of the other-mods check only
        test_other_mods(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "other mods checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_RESIGN")) {  // quick run of the re-signing unit checks only (used for mutation testing)
        test_save_resign(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "resign checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_BALANCE")) {  // (13.55) quick run of the balancing options and the window's words only
        test_balance_options(tmp);
        test_future_ui();
        test_ui_theme();
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "balancing checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_VOICE")) {  // (13.207) quick run of the voice chat only
        test_voice_rules();
        test_voice_engines(tmp);
        test_voice_tcp(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "voice checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_LOCAL")) {  // (13.91) quick run of the local co-op checks only
        test_local_coop(tmp);
        test_local_report(tmp);
        test_local_saves(tmp);
        test_local_link(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "local co-op checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_INSTALLER")) {  // (13.14) quick run of the install checks only
        test_installer(tmp);
        test_probe_install(tmp);  // (13.36) the add-on files (the probe, Ethan's friend, the VR add-on) are installs too
        test_future_ui();         // (13.36) and the words of the VR support box that installs one
        test_biorand_seed(tmp);   // (13.55)
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "installer checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_BIORAND")) {  // (13.55) the BioRand checks only (about a minute: launchers in mock lobbies)
        test_biorand_seed(tmp);
        test_seed_lobby(tmp);
        test_seed_share_all(tmp);  // (13.66)
        test_ui_theme();  // the words of its page
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "BioRand checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_CARD")) {  // (13.129) the rank card (some seconds: three launchers in a mock lobby)
        test_rank_card(tmp);
        test_card_lobby(tmp);
        test_fair_names(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "rank card checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_LABEL")) {  // quick run of the 12.16 label-only checks
        test_save_label(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "label checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_ACCOUNTS")) {  // quick run of the Steam-account checks only
        test_save_accounts(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "account checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_SLOTS")) {  // quick run of the save-slot checks only (used for mutation testing)
        test_save_sync_units(tmp);
        test_save_slots_full(tmp);
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "slot checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_BOT")) {  // (10.26) quick run of Ethan's friend (the loopback bot) checks only: the modes, the gifts, the acts
        test_stationary_bot(tmp);
        test_bot_pose_schedule();
        test_follow_bot(tmp);
        test_bot_modes_with_copy(tmp);
        test_bot_logic_units();
        test_bot_gifts_and_down(tmp);
        test_bot_act(tmp);
        test_character(tmp);  // (13.999992) "Play as": the same list for the window, the script and the friend
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "bot checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    if (std::getenv("RE7MP_ONLY_ALPHA")) {  // (10.24) quick run of the alpha-channel checks only
        test_alpha_channel(tmp);
        test_stable_and_next_alpha();  // (12.177)
        test_future_ui();  // (10.25)
        fs::remove_all(tmp);
        std::printf(g_failed ? "%d check(s) FAILED\n" : "alpha checks passed\n", g_failed);
        return g_failed ? 1 : 0;
    }
    test_packets();
    test_character(tmp);
    test_story_sync(tmp);
    test_enemy_sync(tmp);
    test_health_bars(tmp);  // 12.4
    test_death_options(tmp);  // 12.31
    test_balance_options(tmp);  // 13.23
    test_ui_theme();  // 12.31
    test_re8_coop(tmp);  // 12.31 (29 Nov): the Resident Evil 8 tab
    test_re8_folder_and_updates(tmp);  // 12.31 (30 Nov): its folder box, Installed row and Updates row
    test_re8_linux_and_steam_people(tmp);  // 12.32 (2 Dec): the Linux game search and the SteamID64 from Steam's files
    test_linux_home(tmp);  // 12.51 (4 Dec, alpha 11): the Linux home folder when Wine hides HOME
    test_linux_steam_account_and_noise(tmp);  // 12.53 (4 Dec): Linux Steam's signed-in account; the overlay's noise in the install log
    test_start_options();  // 12.31 (16:33)
    test_smooth_shapes();  // 12.31 (16:55)
    test_json_mini();
    test_message_packets();
    test_update_ask();
    test_inbox();  // (13.135)
    test_locator(tmp);
    test_install(tmp);
    test_bridge(tmp);
    test_bridge_messages(tmp);
    test_loopback(tmp);
    test_network(tmp);
    test_stationary_bot(tmp);
    test_bot_pose_schedule();
    test_follow_bot(tmp);
    test_bot_modes_with_copy(tmp);
    test_bot_poses(tmp);
    test_loopback_messages_and_tcp(tmp, Transport::TcpHost, 28975, "tcp");
    test_bot_logic_units();
    test_bot_gifts_and_down(tmp);
    test_bot_friendly_fire(tmp);
    test_bot_character(tmp);
    test_friend_look(tmp);  // 10.5
    test_bot_act(tmp);
    test_tcp_network(tmp);
    test_message_retransmission(tmp);
    test_frozen_game(tmp);  // (13.135)
    test_file_packets();
    test_save_sync_units(tmp);
    test_save_backup(tmp);
    test_coop_folder(tmp); test_coop_limit(tmp); test_delete_save(tmp);
    test_local_coop(tmp);
    test_local_report(tmp);
    test_local_saves(tmp);
    test_local_link(tmp);
    test_coop_session(tmp);
    test_save_transfer(tmp);
    test_save_label(tmp);
    test_save_resign(tmp);
    test_save_transfer_resign(tmp);
    test_save_accounts(tmp);
    test_save_slots_full(tmp);
    test_save_loopback_echo(tmp);
    test_state_packets(tmp);
    test_state_over_tcp(tmp);
    test_loopback_enemies(tmp);
    test_versions(tmp);
    test_zip_extract();
    test_update_check();
    test_fetch_and_swap(tmp);
    test_reframework_install(tmp);
    test_reframework_nightly(tmp);  // 12.53 (4 Dec): the newest REFramework nightly instead of the stable one
    test_probe_install(tmp);  // 12.54 (4 Dec): the developer probe carried by the exe
    test_installer(tmp);
    test_biorand_seed(tmp);  // (13.55)
    test_seed_lobby(tmp);
    test_seed_share_all(tmp);
    test_rank_card(tmp);  // (13.129 to 13.134)
    test_card_lobby(tmp);
    test_fair_names(tmp);
    test_invite();  // 10.9
    test_steam_helpers();
    test_steam_names_and_invites();  // 12.35  // 10.10
    test_steam_transport();
    test_steam_hello();
    test_steam_engines(tmp);
    test_ip_lobby(tmp);
    test_order_after_reconnect(tmp);  // (13.9996)
    test_voice_rules(), test_voice_engines(tmp), test_voice_tcp(tmp);  // (13.207)
    test_lobby4_engines(tmp);
    test_model_pack(tmp);
    test_update_package(tmp);
    test_alpha_channel(tmp);
    test_stable_and_next_alpha();  // 12.177
    test_other_mods(tmp);  // (13.999994)
    test_future_ui();  // (10.25)
    test_recorder();  // (13.9998)
    test_watchdog(tmp);  // (13.103)
    test_recorder_files(tmp);
    test_link_log();  // (13.138)
    test_recorder_engines(tmp);
    fs::remove_all(tmp);
    std::printf(g_failed ? "%d check(s) FAILED\n" : "all checks passed\n", g_failed);
    return g_failed ? 1 : 0;
}
