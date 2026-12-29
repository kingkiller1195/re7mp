#pragma once
// File bridge between the REFramework Lua script and the engine. All files live in
// <RE7 folder>/reframework/data and are plain JSON.
//
//   re7mp_out.json      Lua -> engine   local pose+flags  {seq,x,y,z,qx,qy,qz,qw,flags}
//   re7mp_in.json       engine -> Lua   remote pose+name  {seq,x,y,z,qx,qy,qz,qw,flags,recv_count,name,transport,role,exe,proto}
//   re7mp_evt_out.json  Lua -> engine   event to send     {id,type,arg}
//   re7mp_evt_in.json   engine -> Lua   event received    {session,id,type,arg}
//   re7mp_msg_out.json  Lua -> engine   messages to send   {msgs:[{id,k,p}, ...],routes,got,gotep}   (got = the script has read the inbox of run gotep up to n = got; see inbox.hpp)
//   re7mp_msg_in.json   engine -> Lua   messages received  {epoch,top,lost,skipped,msgs:[{n,id,k,p}, ...]}  (64 at most, oldest unread first)
//   re7mp_state_out.json Lua -> engine  latest state blob  {seq,p}   p = text, <= 3000 bytes (enemy snapshot)
//   re7mp_state_in.json  engine -> Lua  latest state blob received  {seq,n,p}   n = how many have arrived
//
// The state blob is the host's enemy snapshot: entries separated by ';', each entry
//   name,x,y,z,qx,qy,qz,qw,hp,flags,bank,motion,frame
// (hp is -1 when unknown; flags bit 0 = alive). The engine passes it through without reading it.
//
// The Lua side writes in place (the reader tolerates half-written files); the engine side
// writes a temp file and renames it so Lua never sees a partial file.
#include <algorithm>
#include <cmath>
#include <set>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "inbox.hpp"
#include "json_mini.hpp"
#include "packet.hpp"
#include "version.hpp"
#include "watchdog.hpp"  // (13.103)

namespace re7mp {

struct LocalPose {
    uint32_t lua_seq = 0;
    float x = 0, y = 0, z = 0;
    float qx = 0, qy = 0, qz = 0, qw = 1;
    uint16_t flags = 0;
};

struct RemotePose {
    uint32_t seq = 0;
    float x = 0, y = 0, z = 0;
    float qx = 0, qy = 0, qz = 0, qw = 1;
    uint16_t flags = 0;
};

struct LocalEvent {
    uint64_t lua_id = 0;
    uint8_t type = 0;
    uint8_t arg = 0;
};

// (13.30) 4-player lobby step 4a: how each script message kind travels when players 3 and 4 are in. Sent by the script with its messages
// ("routes" in re7mp_msg_out.json), so the list can change without a new exe. Kinds not listed go to the first joiner only, as in a two-player game.
struct MessageRoutes {
    std::set<uint16_t> all;  // the host's own message also goes to players 3 and 4
    std::set<uint16_t> fwd;  // a joiner's message: the host takes it and passes it on to the other joiners
    std::set<uint16_t> up;   // a joiner's report: the host takes it, nobody else gets it
    std::set<uint16_t> live; // (13.34) passed on like fwd, but never played again to a player who joins later (deaths, retries, revives)
    std::set<uint16_t> once; // (13.55) sent one time and never again (a VR player's hands, about 15 a second: a late one is worthless); where it goes is still up to the lists above
    std::set<uint16_t> late; // (13.135) worthless when late: left out first when the game has not read for a while (inbox.hpp)
    bool have = false;
};

struct LocalMessage {  // Lua -> engine
    uint64_t lua_id = 0;
    uint16_t kind = 0;
    std::string payload;
};

struct LocalState {  // Lua -> engine
    uint64_t lua_seq = 0;
    std::string payload;
};

struct LocalTeam {  // (13.28) Lua -> engine, only in a lobby of 3 or 4: my health and state for the team
    uint64_t lua_seq = 0;
    float hp = 0, max = 0;
    bool down = false, dead = false;
};

class FileBridge {
public:
    explicit FileBridge(std::filesystem::path data_dir)
        : dir_(std::move(data_dir)),
          pose_out_{dir_ / "re7mp_out.json"},
          evt_out_{dir_ / "re7mp_evt_out.json"},
          msg_out_{dir_ / "re7mp_msg_out.json"},
          state_out_{dir_ / "re7mp_state_out.json"},
          team_out_{dir_ / "re7mp_team_out.json"},
          see_out_{dir_ / "re7mp_see_out.json"} {}

    // Deletes leftovers from a previous run so stale positions/events aren't replayed.
    void clear_stale() {
        std::error_code ec;
        for (const char* f : {"re7mp_out.json", "re7mp_in.json", "re7mp_evt_out.json", "re7mp_evt_in.json",
                              "re7mp_in.tmp", "re7mp_evt_in.tmp", "re7mp_msg_out.json", "re7mp_msg_in.json",
                              "re7mp_msg_in.tmp", "re7mp_state_out.json", "re7mp_state_in.json",
                              "re7mp_state_in.tmp", "re7mp_peers_in.json", "re7mp_peers_in.tmp", "re7mp_team_out.json",
                              "re7mp_team_in.json", "re7mp_team_in.tmp", "re7mp_see_out.json"}) {
            std::filesystem::remove(dir_ / f, ec);
        }
    }

    // True when the game wrote a new, valid pose since the last call.
    bool poll_pose(LocalPose& out) {
        std::string text;
        if (!read_changed(pose_out_, text)) return false;
        double seq, x, y, z;
        if (!find_number(text, "seq", seq) || !find_number(text, "x", x) || !find_number(text, "y", y) ||
            !find_number(text, "z", z)) {
            return false;  // probably caught Lua mid-write; retried next poll
        }
        accept(pose_out_);
        const auto s = static_cast<uint32_t>(seq);
        if (have_pose_seq_ && s == last_pose_seq_) return false;
        have_pose_seq_ = true;
        last_pose_seq_ = s;
        out.lua_seq = s;
        out.x = static_cast<float>(x);
        out.y = static_cast<float>(y);
        out.z = static_cast<float>(z);
        double qx, qy, qz, qw;  // rotation is optional so older scripts still work
        if (find_number(text, "qx", qx) && find_number(text, "qy", qy) && find_number(text, "qz", qz) &&
            find_number(text, "qw", qw)) {
            out.qx = static_cast<float>(qx);
            out.qy = static_cast<float>(qy);
            out.qz = static_cast<float>(qz);
            out.qw = static_cast<float>(qw);
        } else {
            out.qx = out.qy = out.qz = 0;
            out.qw = 1;
        }
        double fl;  // ready-check flags are optional too
        out.flags = (find_number(text, "flags", fl) && fl >= 0 && fl < 65536) ? static_cast<uint16_t>(fl) : 0;
        return true;
    }

    // True when the game asked to send a new event.
    bool poll_event(LocalEvent& out) {
        std::string text;
        if (!read_changed(evt_out_, text)) return false;
        double id, type, arg;
        if (!find_number(text, "id", id) || !find_number(text, "type", type) || !find_number(text, "arg", arg)) {
            return false;
        }
        accept(evt_out_);
        if (id < 0 || type < 0 || type > 255 || arg < 0 || arg > 255) return false;
        const auto uid = static_cast<uint64_t>(id);
        if (have_evt_id_ && uid == last_evt_id_) return false;
        have_evt_id_ = true;
        last_evt_id_ = uid;
        out.lua_id = uid;
        out.type = static_cast<uint8_t>(type);
        out.arg = static_cast<uint8_t>(arg);
        return true;
    }

    // Messages the game wants to send, oldest first. Returns true if there are new ones.
    bool poll_messages(std::vector<LocalMessage>& out) {
        out.clear();
        std::string text;
        if (!read_changed(msg_out_, text)) return false;
        mini::Value root;
        if (!mini::parse(text, root) || root.type != mini::Value::Type::Obj) return false;  // half-written: retry
        accept(msg_out_);
        if (const mini::Value* r = root.get("routes"); r && r->type == mini::Value::Type::Obj) {  // (13.30)
            MessageRoutes nr;
            const auto fill = [&](const char* key, std::set<uint16_t>& into) {
                const mini::Value* a = r->get(key);
                if (!a || a->type != mini::Value::Type::Arr) return;
                for (const auto& v : a->arr)
                    if (v.type == mini::Value::Type::Num && v.num >= 0 && v.num <= 65535) into.insert(static_cast<uint16_t>(v.num));
            };
            fill("all", nr.all);
            fill("fwd", nr.fwd);
            fill("up", nr.up);
            fill("live", nr.live);
            fill("once", nr.once);
            fill("late", nr.late);
            nr.have = true;
            routes_ = std::move(nr);
        }
        {   // (13.135) how far the script has read the inbox
            const mini::Value *g = root.get("got"), *ge = root.get("gotep");
            if (g && ge && g->type == mini::Value::Type::Num && ge->type == mini::Value::Type::Num && g->num >= 0 && g->num < 9e15 && ge->num >= 0 && ge->num <= 4294967295.0) {
                got_ = static_cast<uint64_t>(g->num);
                got_epoch_ = static_cast<uint32_t>(ge->num);
                have_got_ = true;
            }
        }
        const mini::Value* msgs = root.get("msgs");
        if (!msgs || msgs->type != mini::Value::Type::Arr) return false;
        uint64_t max_id = last_msg_id_;
        for (const auto& m : msgs->arr) {
            if (m.type != mini::Value::Type::Obj) continue;
            const mini::Value* id = m.get("id");
            const mini::Value* k = m.get("k");
            const mini::Value* p = m.get("p");
            if (!id || id->type != mini::Value::Type::Num || id->num < 1) continue;
            const auto uid = static_cast<uint64_t>(id->num);
            if (uid <= last_msg_id_) continue;  // already handled
            if (uid > max_id) max_id = uid;
            if (!k || k->type != mini::Value::Type::Num || k->num < 0 || k->num > 65535) continue;
            if (!p || p->type != mini::Value::Type::Str || !valid_payload(p->str)) continue;
            LocalMessage lm;
            lm.lua_id = uid;
            lm.kind = static_cast<uint16_t>(k->num);
            lm.payload = p->str;
            out.push_back(std::move(lm));
        }
        last_msg_id_ = max_id;
        std::sort(out.begin(), out.end(), [](const LocalMessage& a, const LocalMessage& b) { return a.lua_id < b.lua_id; });
        return !out.empty();
    }

    // True when the game wrote a new enemy snapshot since the last call.
    // (13.28) re7mp_team_out.json {seq, hp, max, down, dead}: written by the script only in a lobby of 3 or 4
    bool poll_team(LocalTeam& out) {
        std::string text;
        if (!read_changed(team_out_, text)) return false;
        mini::Value root;
        if (!mini::parse(text, root) || root.type != mini::Value::Type::Obj) return false;
        accept(team_out_);
        const auto num = [&](const char* k, double& v) {
            const mini::Value* x = root.get(k);
            if (!x || x->type != mini::Value::Type::Num || !std::isfinite(x->num)) return false;
            v = x->num;
            return true;
        };
        double seq = 0, hp = 0, mx = 0, dn = 0, dd = 0;
        if (!num("seq", seq) || seq < 0 || !num("hp", hp) || !num("max", mx)) return false;
        num("down", dn);
        num("dead", dd);
        const auto useq = static_cast<uint64_t>(seq);
        if (have_team_seq_ && useq == last_team_seq_) return false;
        have_team_seq_ = true;
        last_team_seq_ = useq;
        out.lua_seq = useq;
        out.hp = static_cast<float>(std::clamp(hp, 0.0, 100000.0));
        out.max = static_cast<float>(std::clamp(mx, 0.0, 100000.0));
        out.down = dn != 0;
        out.dead = dd != 0;
        return true;
    }

    // (13.9998) re7mp_see_out.json {seq, s}: what this game shows (CFG.see), 4 times a second, for the recorder only. s is a JSON object as text; Recorder::see checks it.
    bool poll_see(std::string& json_object) {
        std::string text;
        if (!read_changed(see_out_, text)) return false;
        mini::Value root;
        if (!mini::parse(text, root) || root.type != mini::Value::Type::Obj) return false;  // half-written: retry
        accept(see_out_);
        const mini::Value* seq = root.get("seq");
        const mini::Value* s = root.get("s");
        if (!seq || seq->type != mini::Value::Type::Num || !s || s->type != mini::Value::Type::Str || s->str.empty()) return false;
        if (have_see_seq_ && seq->num == last_see_seq_) return false;
        have_see_seq_ = true;
        last_see_seq_ = seq->num;
        json_object = s->str;
        return true;
    }

    // (13.28) every other player's state, {seq, me, team:[{slot,name,hp,max,down,dead,age_ms}]}; no Steam IDs
    // (13.47) me = this player's own name, as the others see it (the script signs its chat lines and pings with it)
    struct TeamOut {
        int slot = 0;
        std::string name;
        float hp = 0, max = 0;
        bool down = false, dead = false;
        long long age_ms = 0;
    };
    bool publish_team(uint32_t seq, const std::vector<TeamOut>& team, const std::string& me = std::string()) {
        std::string s = "{\"seq\":" + std::to_string(seq) + ",\"me\":\"" + json_escape(me) + "\",\"team\":[";
        for (size_t i = 0; i < team.size(); ++i) {
            const auto& t = team[i];
            char buf[300];
            std::snprintf(buf, sizeof(buf), "%s{\"slot\":%d,\"name\":\"%s\",\"hp\":%.1f,\"max\":%.1f,\"down\":%d,\"dead\":%d,\"age_ms\":%lld}",
                          i ? "," : "", t.slot, json_escape(t.name).c_str(), t.hp, t.max, t.down ? 1 : 0, t.dead ? 1 : 0, t.age_ms);
            s += buf;
        }
        s += "]}\n";
        return write_atomic("re7mp_team_in.tmp", "re7mp_team_in.json", s.c_str());
    }

    bool poll_state(LocalState& out) {
        std::string text;
        if (!read_changed(state_out_, text)) return false;
        mini::Value root;
        if (!mini::parse(text, root) || root.type != mini::Value::Type::Obj) return false;  // half-written: retry
        accept(state_out_);
        const mini::Value* seq = root.get("seq");
        const mini::Value* p = root.get("p");
        if (!seq || seq->type != mini::Value::Type::Num || seq->num < 0) return false;
        if (!p || p->type != mini::Value::Type::Str || p->str.empty() || !valid_state_payload(p->str)) return false;
        const auto useq = static_cast<uint64_t>(seq->num);
        if (have_state_seq_ && useq == last_state_seq_) return false;
        have_state_seq_ = true;
        last_state_seq_ = useq;
        out.lua_seq = useq;
        out.payload = p->str;
        return true;
    }

    bool publish_state(uint32_t seq, uint64_t recv_count, const std::string& payload) {
        std::string s = "{\"seq\":" + std::to_string(seq) + ",\"n\":" + std::to_string(recv_count) + ",\"p\":\"" +
                        json_escape(payload) + "\"}\n";
        return write_atomic("re7mp_state_in.tmp", "re7mp_state_in.json", s.c_str());
    }

    bool publish_messages(uint32_t epoch, const std::vector<InMessage>& msgs, uint64_t top = 0, uint64_t lost = 0, uint64_t skipped = 0) {
        std::string s = "{\"epoch\":" + std::to_string(epoch) + ",\"top\":" + std::to_string(top) + ",\"lost\":" + std::to_string(lost) + ",\"skipped\":" + std::to_string(skipped) + ",\"msgs\":[";
        for (size_t i = 0; i < msgs.size(); ++i) {
            if (i) s += ",";
            s += "{\"n\":" + std::to_string(msgs[i].n) + ",\"id\":" + std::to_string(msgs[i].id) +
                 ",\"k\":" + std::to_string(msgs[i].kind) + ",\"p\":\"" + json_escape(msgs[i].payload) + "\"}";
        }
        s += "]}\n";
        return write_atomic("re7mp_msg_in.tmp", "re7mp_msg_in.json", s.c_str());
    }

    bool publish_remote(const RemotePose& p, uint64_t recv_count, const std::string& name,
                        const char* transport = "tcp", const char* role = "none") {
        char buf[640];
        std::snprintf(buf, sizeof(buf),
                      "{\"seq\":%u,\"x\":%.4f,\"y\":%.4f,\"z\":%.4f,\"qx\":%.5f,\"qy\":%.5f,\"qz\":%.5f,\"qw\":%.5f,"
                      "\"flags\":%u,\"recv_count\":%llu,\"name\":\"%s\",\"transport\":\"%s\",\"role\":\"%s\","
                      "\"exe\":\"%s\",\"proto\":%d}\n",
                      p.seq, p.x, p.y, p.z, p.qx, p.qy, p.qz, p.qw, static_cast<unsigned>(p.flags),
                      static_cast<unsigned long long>(recv_count),
                      json_escape(name).c_str(), transport, role, kReleaseVersion, static_cast<int>(kProtocolVersion));
        return write_atomic("re7mp_in.tmp", "re7mp_in.json", buf);
    }

    // (13.26) 4-player lobby: the players beyond the one in re7mp_in.json, {seq, peers:[{slot,name,seq,x,y,z,qx,qy,qz,qw,flags,age_ms}]}.
    // Written only while a lobby of 3 or 4 is up (and once empty when it ends); no Steam IDs in it.
    struct PeerOut {
        int slot = 0;
        std::string name;
        RemotePose pose;
        long long age_ms = 0;
    };
    bool publish_peers(uint32_t seq, const std::vector<PeerOut>& peers) {
        std::string s = "{\"seq\":" + std::to_string(seq) + ",\"peers\":[";
        for (size_t i = 0; i < peers.size(); ++i) {
            const auto& p = peers[i];
            char buf[400];
            std::snprintf(buf, sizeof(buf),
                          "%s{\"slot\":%d,\"name\":\"%s\",\"seq\":%u,\"x\":%.4f,\"y\":%.4f,\"z\":%.4f,\"qx\":%.5f,\"qy\":%.5f,"
                          "\"qz\":%.5f,\"qw\":%.5f,\"flags\":%u,\"age_ms\":%lld}",
                          i ? "," : "", p.slot, json_escape(p.name).c_str(), p.pose.seq, p.pose.x, p.pose.y, p.pose.z, p.pose.qx,
                          p.pose.qy, p.pose.qz, p.pose.qw, static_cast<unsigned>(p.pose.flags), p.age_ms);
            s += buf;
        }
        s += "]}\n";
        return write_atomic("re7mp_peers_in.tmp", "re7mp_peers_in.json", s.c_str());
    }

    bool publish_event(uint32_t session, uint32_t id, uint8_t type, uint8_t arg) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "{\"session\":%u,\"id\":%u,\"type\":%u,\"arg\":%u}\n", session, id,
                      static_cast<unsigned>(type), static_cast<unsigned>(arg));
        return write_atomic("re7mp_evt_in.tmp", "re7mp_evt_in.json", buf);
    }

private:
    struct Watch {
        std::filesystem::path path;
        std::filesystem::file_time_type mtime{}, seen_mtime{};
        std::uintmax_t size = 0, seen_size = 0;
        bool have = false;
    };

    // Reads the file if it changed since the last accepted read.
    static bool read_changed(Watch& w, std::string& text) {
        const WatchCall watch("reading a game file");  // (13.103)
        std::error_code ec;
        const auto mtime = std::filesystem::last_write_time(w.path, ec);
        if (ec) return false;
        const auto size = std::filesystem::file_size(w.path, ec);
        if (ec) return false;
        if (w.have && mtime == w.mtime && size == w.size) return false;
        std::ifstream f(w.path, std::ios::binary);
        if (!f) return false;
        std::stringstream ss;
        ss << f.rdbuf();
        text = ss.str();
        // (13.996) the script writes over the old text without emptying the file first: written again while it was read here = perhaps half of each, so it is read again at the next poll
        if (std::filesystem::last_write_time(w.path, ec) != mtime || ec) return false;
        w.seen_mtime = mtime;
        w.seen_size = size;
        return true;
    }
    static void accept(Watch& w) {
        w.mtime = w.seen_mtime;
        w.size = w.seen_size;
        w.have = true;
    }

    static bool find_number(const std::string& text, const char* key, double& out) {
        const std::string pattern =
            std::string("\"") + key + "\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?(?:[eE][-+]?[0-9]+)?)";
        std::smatch m;
        if (!std::regex_search(text, m, std::regex(pattern))) return false;
        try {
            out = std::stod(m[1].str());
        } catch (...) {
            return false;
        }
        return true;
    }

    static std::string json_escape(const std::string& s) {
        std::string o;
        for (char c : s) {
            if (c == '"' || c == '\\') o += '\\';
            o += c;
        }
        return o;
    }

    // (12.135, 13 Dec, the owner: "The fps is still horrible ... I still think it was the disk ... I think the exe is polling the game since and its messing with the fps") WRITTEN IN
    // PLACE, NOT MADE AND RENAMED. Each write used to create a .tmp file and rename it over the real one: with the other player's pose 25 times a second, the enemies 60 (12.125) and the
    // messages, well over a hundred file creations and renames a second in the game's data folder. Each of those is a change to the folder itself, which Windows has to write out to
    // the disk; on the joiner's hard drive the game's own small reads and writes stalled every 5.6 s (the 12.124 to 12.134 files; the host's PC barely). Now the file is opened and
    // overwritten where it is: no new file, no rename, only its contents and size change. The game script reads it whole and treats a file it cannot read as "nothing new", so a read
    // that lands in the middle of a write costs one update, not a wrong one. (tmp_name is kept for the call sites and no longer used.)
    bool write_atomic(const char* tmp_name, const char* final_name, const char* text) {
        const WatchCall watch("writing a game file");  // (13.103)
        (void)tmp_name;
#ifdef _WIN32
        std::FILE* f = _wfopen((dir_ / final_name).c_str(), L"wb");  // (13.135) not .string(): a game folder with letters this Windows' code page does not have could not be written
#else
        std::FILE* f = std::fopen((dir_ / final_name).c_str(), "wb");
#endif
        if (!f) return false;
        const size_t n = std::strlen(text);
        const bool ok = std::fwrite(text, 1, n, f) == n;
        return std::fclose(f) == 0 && ok;
    }

public:
    const MessageRoutes& routes() const { return routes_; }  // (13.30)
    bool script_got(uint32_t epoch, uint64_t& n) const {  // (13.135) false: the script has not said it for this run
        if (!have_got_ || got_epoch_ != epoch) return false;
        n = got_;
        return true;
    }

private:
    MessageRoutes routes_;
    uint64_t got_ = 0;  // (13.135)
    uint32_t got_epoch_ = 0;
    bool have_got_ = false;
    std::filesystem::path dir_;
    Watch pose_out_, evt_out_, msg_out_, state_out_, team_out_, see_out_;
    double last_see_seq_ = 0;  // (13.9998)
    bool have_see_seq_ = false;
    uint64_t last_team_seq_ = 0;
    bool have_team_seq_ = false;
    bool have_pose_seq_ = false, have_evt_id_ = false, have_state_seq_ = false;
    uint64_t last_state_seq_ = 0;
    uint32_t last_pose_seq_ = 0;
    uint64_t last_evt_id_ = 0;
    uint64_t last_msg_id_ = 0;
};

}  // namespace re7mp
