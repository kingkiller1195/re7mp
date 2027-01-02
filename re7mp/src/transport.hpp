#pragma once
// Transport abstraction. Game-side code only talks to ITransport, so a Steam
// networking backend can be added later without touching the rest.
#include <cstddef>
#include <chrono>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace re7mp {

class ITransport {
public:
    virtual ~ITransport() = default;

    // Send one datagram to the peer. Returns true if the whole datagram was sent.
    virtual bool send(const void* data, size_t len) = 0;

    // Wait up to timeout_ms for one datagram. Returns bytes received,
    // 0 if nothing usable arrived (timeout, or a datagram from an unexpected sender),
    // or -1 on a fatal error.
    virtual int recv(void* buf, size_t cap, int timeout_ms) = 0;

    // (13.66) Bytes that were taken by send() and still wait here (TCP; Steam keeps its own queue): a seed only goes out while little does, so a game packet never waits behind it here.
    virtual size_t queued() const { return 0; }

    // (13.207) One datagram that may be lost and must not wait (a piece of a voice). Here: only while nothing much else waits, so it never stands in front of the game's packets.
    virtual bool send_fast(const void* data, size_t len) { return queued() < kFastRoom && send(data, len); }
    static constexpr size_t kFastRoom = 16384;

    // (13.110) How often the link to the other player has been made: one more after every reconnect. What was on its way then is lost, so the engine sends it again
    // before anything newer (Engine: resend_in_order).
    virtual uint32_t links() const { return 0; }

    // Connection-state messages worth showing the user (TCP: connected / lost). One per call.
    virtual bool take_status(std::string& msg) {
        (void)msg;
        return false;
    }
};

// TCP: reliable and ordered (the only transport since 9.7). The host needs a reachable port (a VPN such as Radmin VPN, or a forwarded one).
// Messages are framed with a 2-byte length so datagram-style send/recv keep working. One side Hosts (listens),
// the other Joins (connects, retrying every second and reconnecting if the link drops).
class TcpTransport : public ITransport {
public:
    enum class Role { Host, Join };

    // Host: listens on local_port; peer_host (optional) restricts who may connect.
    // Join: connects to peer_host:peer_port. Returns nullptr and fills `err` on failure.
    static std::unique_ptr<TcpTransport> create(Role role, uint16_t local_port, const std::string& peer_host,
                                                uint16_t peer_port, std::string& err);
    ~TcpTransport() override;

    bool send(const void* data, size_t len) override;
    int recv(void* buf, size_t cap, int timeout_ms) override;
    bool take_status(std::string& msg) override;
    bool connected() const { return conn_ != kNoSock; }
    size_t queued() const override { return out_.size(); }  // (13.66)
    // (13.24) Kick (host only): the connection is closed and its address refused until this link ends. The joiner's exe also stops by itself when it gets
    // the host's kick message; this is for an exe too old to understand it.
    void kick();

private:
    static constexpr uintptr_t kNoSock = static_cast<uintptr_t>(-1);
    static constexpr size_t kMaxFrame = 16384;
    static constexpr size_t kMaxOutBuffer = 262144;

    TcpTransport() = default;
    void service();
    void begin_connect();
    void check_connect();
    void on_connected(uintptr_t s, const std::string& what);
    void disconnect(const std::string& why);
    void note_refused(uint32_t ip_be);
    void flush();
    void read_some();
    bool extract_frame(void* buf, size_t cap, int& n_out);

    Role role_ = Role::Join;
    uintptr_t listen_ = kNoSock;      // Host
    uintptr_t conn_ = kNoSock;        // the live connection
    uintptr_t connecting_ = kNoSock;  // Join: a connect in progress
    uint32_t peer_ip_be_ = 0;
    uint16_t peer_port_ = 0;
    bool have_peer_ = false;
    std::vector<uint8_t> in_, out_;
    size_t in_off_ = 0;
    std::chrono::steady_clock::time_point next_connect_{}, connect_started_{};
    std::deque<std::string> status_;
    bool wsa_started_ = false;
    // 10.19a: what the log can say about a link that connects and drops at once (seen over Radmin VPN: "connected to the host", one second later "read failed")
    std::chrono::steady_clock::time_point connected_at_{}, refused_at_{};
    int quick_drops_ = 0;           // Join: connections in a row that were dropped within 3 s
    uint32_t refused_ip_be_ = 0;    // Host: the last address that was turned away (logged once, again after 30 s)
    uint32_t conn_ip_be_ = 0;       // (13.24) Host: the address of the live connection
    std::vector<uint32_t> banned_ips_;  // (13.24) Host: kicked addresses
};

}  // namespace re7mp
