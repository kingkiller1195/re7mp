#pragma once
// (13.9996) The socket helpers of tcp_transport.cpp, moved here unchanged because ip_link.cpp needs them too. Only for those two .cpp files (it brings winsock2.h in).
#include <cstdint>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
static inline int last_error() { return WSAGetLastError(); }
static inline void close_raw(uintptr_t s) { closesocket(static_cast<SOCKET>(s)); }
static inline bool set_nonblocking(uintptr_t s) {
    u_long mode = 1;
    return ioctlsocket(static_cast<SOCKET>(s), FIONBIO, &mode) == 0;
}
static inline bool err_would_block(int e) { return e == WSAEWOULDBLOCK; }
static inline bool err_in_progress(int e) { return e == WSAEWOULDBLOCK; }
constexpr int kSendFlags = 0;
using RawSock = SOCKET;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
static inline int last_error() { return errno; }
static inline void close_raw(uintptr_t s) { close(static_cast<int>(s)); }
static inline bool set_nonblocking(uintptr_t s) {
    const int fd = static_cast<int>(s);
    const int fl = fcntl(fd, F_GETFL, 0);
    return fl >= 0 && fcntl(fd, F_SETFL, fl | O_NONBLOCK) == 0;
}
static inline bool err_would_block(int e) { return e == EWOULDBLOCK || e == EAGAIN; }
static inline bool err_in_progress(int e) { return e == EINPROGRESS; }
#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif
using RawSock = int;
#endif

namespace re7mp {

inline RawSock raw(uintptr_t s) { return static_cast<RawSock>(s); }

inline bool resolve_ipv4(const std::string& host, uint32_t& ip_be) {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) return false;
    ip_be = reinterpret_cast<sockaddr_in*>(res->ai_addr)->sin_addr.s_addr;
    freeaddrinfo(res);
    return true;
}

inline std::string ip_text(uint32_t ip_be) {
    in_addr a{};
    a.s_addr = ip_be;
    char buf[INET_ADDRSTRLEN] = {0};
    if (!inet_ntop(AF_INET, &a, buf, sizeof(buf))) return "?";
    return buf;
}

// The OS error as the log shows it: the number (what to search for) and, for the usual ones, what it means.
inline std::string describe_error(int e) {
    std::string text;
#ifdef _WIN32
    switch (e) {
        case WSAECONNRESET: text = "the other side reset the connection"; break;
        case WSAECONNABORTED: text = "the connection was aborted"; break;
        case WSAETIMEDOUT: text = "timed out"; break;
        case WSAECONNREFUSED: text = "refused"; break;
        case WSAENETUNREACH: case WSAEHOSTUNREACH: text = "no route to the other side"; break;
        case WSAENETDOWN: case WSAENETRESET: text = "the network went down"; break;
        default: break;
    }
#else
    switch (e) {
        case ECONNRESET: text = "the other side reset the connection"; break;
        case ECONNABORTED: text = "the connection was aborted"; break;
        case ETIMEDOUT: text = "timed out"; break;
        case ECONNREFUSED: text = "refused"; break;
        case ENETUNREACH: case EHOSTUNREACH: text = "no route to the other side"; break;
        case EPIPE: text = "the other side closed the connection"; break;
        default: break;
    }
#endif
    return "error " + std::to_string(e) + (text.empty() ? "" : ": " + text);
}

inline void tune(uintptr_t s) {
    set_nonblocking(s);
    int one = 1;
    setsockopt(raw(s), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof(one));
}
}  // namespace re7mp
