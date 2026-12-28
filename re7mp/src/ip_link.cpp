// (13.9996) See ip_link.hpp.
#include "ip_link.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <random>

#include "sock_util.hpp"

namespace re7mp {

namespace {
constexpr char kIpMagic[9] = "RE7MPIP1";
constexpr size_t kGreeting = 16, kHead = 12;
enum : uint64_t { kWelcome = 0, kFull = 1, kIdInUse = 2 };

void put(std::vector<uint8_t>& v, uint64_t n, int bytes) {
    for (int i = 0; i < bytes; ++i) v.push_back(static_cast<uint8_t>(n >> (8 * i)));
}
uint64_t get(const uint8_t* p, int bytes) {
    uint64_t n = 0;
    for (int i = 0; i < bytes; ++i) n |= static_cast<uint64_t>(p[i]) << (8 * i);
    return n;
}
void greet(std::vector<uint8_t>& out, uint64_t word) {
    out.insert(out.end(), kIpMagic, kIpMagic + 8);
    put(out, word, 8);
}
bool past(std::chrono::steady_clock::time_point from, std::chrono::steady_clock::time_point now, int ms) {
    return now - from > std::chrono::milliseconds(ms);
}
}  // namespace

uint64_t ip_link_player_id(const std::filesystem::path& data_dir) {
    const std::filesystem::path file = data_dir / "re7mp_ip_id.txt";
    uint64_t n = 0;
    {
        std::ifstream f(file);
        f >> n;
    }
    if (n == 0) {
        std::random_device rd;
        n = (static_cast<uint64_t>(rd()) << 32 | rd()) | 1;
        std::ofstream f(file, std::ios::trunc);
        f << n << "\n";
    }
#ifdef _WIN32
    char pc[256] = {};
    DWORD len = sizeof(pc);
    if (!GetComputerNameA(pc, &len)) pc[0] = 0;
#else
    char pc[256] = {};
    gethostname(pc, sizeof(pc) - 1);
#endif
    uint64_t h = 1469598103934665603ull ^ n;  // FNV-1a
    for (const char* c = pc; *c; ++c) h = (h ^ static_cast<uint8_t>(*c)) * 1099511628211ull;
    h ^= h >> 32;
    return kIpLinkHost + 1 + h % 0xFFFFFE;
}

std::vector<std::string> my_ipv4_addresses() {
    std::vector<std::string> out;
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return out;
#endif
    char name[256] = {};
    if (gethostname(name, sizeof(name) - 1) == 0) {
        addrinfo hints{};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo* res = nullptr;
        if (getaddrinfo(name, nullptr, &hints, &res) == 0)
            for (const addrinfo* a = res; a; a = a->ai_next) {
                const std::string t = ip_text(reinterpret_cast<const sockaddr_in*>(a->ai_addr)->sin_addr.s_addr);
                if (t.rfind("127.", 0) != 0 && t.rfind("169.254.", 0) != 0 && std::find(out.begin(), out.end(), t) == out.end()) out.push_back(t);
            }
        if (res) freeaddrinfo(res);
    }
#ifdef _WIN32
    WSACleanup();
#endif
    std::stable_partition(out.begin(), out.end(), [](const std::string& t) { return t.rfind("26.", 0) == 0; });
    return out;
}

IpLink::~IpLink() {
    for (auto& c : conns_) shut(c);
    if (connecting_ != kNoSock) close_raw(connecting_);
    if (listen_ != kNoSock) close_raw(listen_);
#ifdef _WIN32
    if (wsa_) WSACleanup();
#endif
}

bool IpLink::init(std::string& err) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        err = "WSAStartup failed";
        return false;
    }
    wsa_ = true;
#endif
    if (!o_.host) {
        if (o_.address.empty() || !resolve_ipv4(o_.address, host_ip_)) {
            err = o_.address.empty() ? "enter the host's address" : "could not resolve '" + o_.address + "'";
            return false;
        }
        trying_since_ = next_connect_ = Clock::now();
        return true;
    }
    for (const auto& a : o_.allow) {
        uint32_t ip = 0;
        if (!resolve_ipv4(a, ip)) {
            err = "could not resolve '" + a + "' in the 'Allow only' box (it is optional: empty lets anyone join)";
            return false;
        }
        allowed_ips_.push_back(ip);
    }
    const auto s = static_cast<uintptr_t>(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (static_cast<RawSock>(s) == static_cast<RawSock>(kNoSock)) {
        err = "socket() failed, error " + std::to_string(last_error());
        return false;
    }
    listen_ = s;
#ifndef _WIN32
    int one = 1;
    setsockopt(raw(s), SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));  // quick restart after a crash
#endif
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(o_.address == "127.0.0.1" ? INADDR_LOOPBACK : INADDR_ANY);
    local.sin_port = htons(o_.port);
    if (bind(raw(s), reinterpret_cast<sockaddr*>(&local), sizeof(local)) != 0 || listen(raw(s), 8) != 0) {
        err = "could not listen on TCP port " + std::to_string(o_.port) + ", error " + std::to_string(last_error());
        return false;
    }
    set_nonblocking(s);
    return true;
}

IpLink::Conn* IpLink::find(uint64_t id) {
    for (auto& c : conns_) if (!c.dead && c.id == id && id != 0) return &c;
    return nullptr;
}

void IpLink::shut(Conn& c) {
    if (c.s != kNoSock) close_raw(c.s);
    c.s = kNoSock;
    c.dead = true;
}

void IpLink::kill(Conn& c, const std::string& why) {
    if (c.dead) return;
    shut(c);
    c.why = why;
}

void IpLink::trouble(const std::string& s, Clock::time_point now) {
    if (s == last_note_ && !past(last_note_at_, now, 60000)) return;
    last_note_ = s;
    last_note_at_ = now;
    note(s);
}

void IpLink::queue(Conn& c, uint64_t player, const uint8_t* data, size_t len) {
    put(c.out, len, 4);
    put(c.out, player, 8);
    c.out.insert(c.out.end(), data, data + len);
}

void IpLink::flush(Conn& c) {
    while (!c.dead && c.out_off < c.out.size()) {
        const auto n = ::send(raw(c.s), reinterpret_cast<const char*>(c.out.data() + c.out_off), static_cast<int>(c.out.size() - c.out_off), kSendFlags);
        if (n > 0) {
            c.out_off += static_cast<size_t>(n);
        } else {
            const int e = last_error();
            if (n < 0 && !err_would_block(e)) kill(c, "send failed, " + describe_error(e));
            break;
        }
    }
    if (c.out_off == c.out.size()) {
        c.out.clear();
        c.out_off = 0;
    } else if (c.out_off > 65536) {
        c.out.erase(c.out.begin(), c.out.begin() + static_cast<std::ptrdiff_t>(c.out_off));
        c.out_off = 0;
    }
}

void IpLink::read(Conn& c, Clock::time_point now) {
    uint8_t tmp[16384];
    for (int i = 0; i < 16 && !c.dead && inbox_.size() < kMaxInbox; ++i) {
        const auto n = ::recv(raw(c.s), reinterpret_cast<char*>(tmp), static_cast<int>(sizeof(tmp)), 0);
        if (n > 0) {
            c.last_rx = now;
            c.in.insert(c.in.end(), tmp, tmp + n);
            parse(c, now);  // before a close is noticed: what came with it still counts
        } else {
            const int e = last_error();
            if (n == 0) kill(c, "closed by the other side");
            else if (!err_would_block(e)) kill(c, "read failed, " + describe_error(e));
            return;
        }
    }
}

// The first 16 bytes. Host: a joiner's id. Joiner: the host's answer.
void IpLink::greeted(Conn& c, const uint8_t* p, Clock::time_point now) {
    const uint64_t word = get(p + 8, 8);
    if (!o_.host) {
        if (word == kWelcome) {
            c.id = kIpLinkHost;
            ++links_[c.id];
            early_drops_ = 0;
            last_note_.clear();
            note("IP: connected to the host (" + ip_text(host_ip_) + ").");
            return;
        }
        trouble(word == kFull ? "IP: the host's game is full (4 players). Trying again until somebody leaves."
                              : "IP: the host still holds your old connection. Trying again in a few seconds.", now);
        kill(c, "refused");
        return;
    }
    if (!is_ip_joiner_id(word) || std::find(banned_ids_.begin(), banned_ids_.end(), word) != banned_ids_.end()) {
        kill(c, "refused");
        return;
    }
    uint64_t answer = kWelcome;
    bool again = false;
    if (Conn* old = find(word)) {  // the same player again (restarted, or the old link died without a word); never somebody else's place while that one is alive
        if (old->ip == c.ip || past(old->last_rx, now, 10000)) {
            shut(*old);
            again = true;
        } else {
            answer = kIdInUse;
        }
    }
    const auto here = std::count_if(conns_.begin(), conns_.end(), [](const Conn& x) { return !x.dead && x.id != 0; });
    if (answer == kWelcome && here >= o_.max_joiners) answer = kFull;
    greet(c.out, answer);
    if (answer == kWelcome) {
        c.id = word;
        ++links_[c.id];
        note(std::string("IP: a player ") + (again ? "reconnected" : "connected") + " (from " + ip_text(c.ip) + ").");
    } else {
        flush(c);
        if (answer == kFull) trouble("IP: a player from " + ip_text(c.ip) + " tried to join, but your game is full (4 players).", now);
        kill(c, "refused");
    }
}

void IpLink::parse(Conn& c, Clock::time_point now) {
    while (!c.dead) {
        const size_t have = c.in.size() - c.in_off;
        const uint8_t* p = c.in.data() + c.in_off;
        if (c.id == 0) {
            if (std::memcmp(p, kIpMagic, (std::min<size_t>)(have, 8)) != 0) {
                kill(c, "not this version");
                return;
            }
            if (have < kGreeting) return;
            c.in_off += kGreeting;
            greeted(c, p, now);
            continue;
        }
        if (have < kHead) break;
        const size_t len = static_cast<size_t>(get(p, 4));
        const uint64_t player = get(p + 4, 8);
        if (len == 0 || len > kMaxFrame) {
            kill(c, "bad frame");
            return;
        }
        if (have < kHead + len) break;
        const uint8_t* data = p + kHead;
        if (!o_.host || player == o_.id) {
            SteamMessage m;
            m.from = o_.host ? c.id : player;  // (the host never believes a joiner about who sent it)
            m.data.assign(data, data + len);
            inbox_.push_back(std::move(m));
        } else if (Conn* to = find(player); to && to != &c && to->out.size() - to->out_off < kMaxOut) {
            queue(*to, c.id, data, len);
        }
        c.in_off += kHead + len;
    }
    if (c.in_off == c.in.size()) {
        c.in.clear();
        c.in_off = 0;
    } else if (c.in_off > 65536) {
        c.in.erase(c.in.begin(), c.in.begin() + static_cast<std::ptrdiff_t>(c.in_off));
        c.in_off = 0;
    }
}

void IpLink::pump() {
    const auto now = Clock::now();
    if (o_.host) pump_host(now);
    else pump_join(now);
}

void IpLink::pump_host(Clock::time_point now) {
    for (;;) {
        sockaddr_in from{};
        socklen_t len = sizeof(from);
        const auto s = static_cast<uintptr_t>(accept(raw(listen_), reinterpret_cast<sockaddr*>(&from), &len));
        if (static_cast<RawSock>(s) == static_cast<RawSock>(kNoSock)) break;
        const uint32_t ip = from.sin_addr.s_addr;
        if (conns_.size() >= 16 || std::find(banned_ips_.begin(), banned_ips_.end(), ip) != banned_ips_.end()) {
            close_raw(s);
            continue;
        }
        if (!allowed_ips_.empty() && std::find(allowed_ips_.begin(), allowed_ips_.end(), ip) == allowed_ips_.end()) {
            close_raw(s);
            trouble("IP: turned away a connection from " + ip_text(ip) + ": it is not in your 'Allow only' box. If that is a friend, add " + ip_text(ip) + " there or empty the box.", now);
            continue;
        }
        tune(s);
        Conn c;
        c.s = s;
        c.ip = ip;
        c.since = c.last_rx = now;
        conns_.push_back(std::move(c));
    }
    for (auto& c : conns_) {
        if (c.dead) continue;
        const bool was = c.id != 0;
        read(c, now);
        if (c.dead && !was && c.id == 0 && c.why != "refused") {
            trouble("IP: somebody at " + ip_text(c.ip) + " connected and left without joining. If that is a friend, they have another version: everybody needs this one.", now);
        } else if (!c.dead && c.id == 0 && past(c.since, now, kShakeMs)) {
            kill(c, "refused");
            trouble("IP: somebody at " + ip_text(c.ip) + " connected but did not say hello. If that is a friend, they have an older version: everybody needs this one.", now);
        } else if (!c.dead && past(c.last_rx, now, kQuietMs)) {
            kill(c, "nothing came for 15 s");
        }
    }
    for (auto& c : conns_) if (!c.dead) flush(c);  // after all reads: what one joiner sent another goes out in the same pass
    for (size_t i = 0; i < conns_.size();) {
        Conn& c = conns_[i];
        if (!c.dead) { ++i; continue; }
        if (c.id != 0 && !c.why.empty()) note("IP: the connection to a player at " + ip_text(c.ip) + " ended (" + c.why + ").");
        conns_.erase(conns_.begin() + static_cast<std::ptrdiff_t>(i));
    }
}

void IpLink::pump_join(Clock::time_point now) {
    const std::string where = ip_text(host_ip_) + ":" + std::to_string(o_.port);
    auto connected = [&](uintptr_t s) {
        tune(s);
        Conn c;
        c.s = s;
        c.ip = host_ip_;
        c.since = c.last_rx = now;
        greet(c.out, o_.id);
        conns_.push_back(std::move(c));
        trying_since_ = now;
    };
    if (conns_.empty() && connecting_ == kNoSock && now >= next_connect_) {
        next_connect_ = now + std::chrono::seconds(1);
        const auto s = static_cast<uintptr_t>(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
        if (static_cast<RawSock>(s) == static_cast<RawSock>(kNoSock)) return;
        set_nonblocking(s);
        sockaddr_in to{};
        to.sin_family = AF_INET;
        to.sin_addr.s_addr = host_ip_;
        to.sin_port = htons(o_.port);
        if (connect(raw(s), reinterpret_cast<sockaddr*>(&to), sizeof(to)) == 0) {
            connected(s);
        } else if (err_in_progress(last_error())) {
            connecting_ = s;
            connect_started_ = now;
        } else {
            close_raw(s);
        }
    }
    if (connecting_ != kNoSock) {
        fd_set w, e;
        FD_ZERO(&w);
        FD_ZERO(&e);
        FD_SET(raw(connecting_), &w);
        FD_SET(raw(connecting_), &e);
        timeval tv{};
        const int r = select(static_cast<int>(raw(connecting_)) + 1, nullptr, &w, &e, &tv);
        int so_err = 0;
        socklen_t len = sizeof(so_err);
        if (r > 0) getsockopt(raw(connecting_), SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&so_err), &len);
        if (r > 0 && FD_ISSET(raw(connecting_), &w) && so_err == 0) {
            connected(connecting_);
            connecting_ = kNoSock;
        } else if (r > 0 || past(connect_started_, now, 5000)) {
            close_raw(connecting_);
            connecting_ = kNoSock;
            next_connect_ = now + std::chrono::seconds(1);
        }
    }
    if (conns_.empty()) {
        if (past(trying_since_, now, 12000))
            trouble("IP: cannot reach the host at " + where + ". Check that the host has pressed Start with 'Host', that you are both in the same Radmin VPN network, "
                    "that the address is right, and that Windows' firewall on the host's PC lets the launcher through.", now);
        return;
    }
    Conn& c = conns_.front();
    flush(c);
    if (!c.dead) read(c, now);
    if (!c.dead && c.id == 0 && past(c.since, now, kShakeMs)) kill(c, "no answer");
    if (!c.dead && past(c.last_rx, now, kQuietMs)) kill(c, "nothing came for 15 s");
    if (!c.dead) return;
    if (c.id != 0) note("IP: the connection to the host was lost (" + c.why + "); reconnecting...");
    else if (c.why != "refused" && ++early_drops_ >= 2)
        trouble("IP: the host at " + where + " does not take you in (" + c.why + "). Either the host has an older version (everybody needs this one), or their 'Allow only' box does not name your address.", now);
    next_connect_ = now + std::chrono::seconds(c.why == "refused" ? 3 : 1);
    trying_since_ = now;
    conns_.clear();
}

int IpLink::send(uint64_t peer, const void* data, size_t len, bool) {
    if (len == 0 || len > kMaxFrame) return 8;  // (Steam's "invalid parameter")
    Conn* c = o_.host ? find(peer) : find(kIpLinkHost);
    if (!c) return 1;  // not connected: lost, as over Steam (the link says hello until it is answered)
    if (c->out.size() - c->out_off > kMaxOut) return 25;
    queue(*c, o_.host ? o_.id : peer, static_cast<const uint8_t*>(data), len);
    flush(*c);
    return 1;
}

void IpLink::receive(std::vector<SteamMessage>& out, int max) {
    for (; max > 0 && !inbox_.empty(); --max) {
        out.push_back(std::move(inbox_.front()));
        inbox_.pop_front();
    }
}

bool IpLink::take_note(std::string& line) {
    if (notes_.empty()) return false;
    line = std::move(notes_.front());
    notes_.pop_front();
    return true;
}

void IpLink::block(uint64_t peer) {
    if (!o_.host) return;
    banned_ids_.push_back(peer);
    if (Conn* c = find(peer)) {
        banned_ips_.push_back(c->ip);
        kill(*c, "removed by you");
    }
}

size_t IpLink::queued() const {
    size_t most = 0;
    for (const auto& c : conns_) most = (std::max)(most, c.out.size() - c.out_off);
    return most;
}

}  // namespace re7mp
