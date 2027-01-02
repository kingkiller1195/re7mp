// (10.10) STEAM on Windows: see steam_dyn.hpp. Every function comes from the game's own steam_api64.dll by name (GetProcAddress), so a missing one is
// reported by name in the log instead of the exe failing to start, and the exe has no link-time dependency on Steam at all.
//
// The calls and structure layouts are the ones the other mod (Molded Together, CoopNet.cs) uses against the same DLL:
//   SteamNetworkingIdentity = 136 bytes, filled by SteamAPI_SteamNetworkingIdentity_SetSteamID64.
//   SteamNetworkingMessage_t: void* m_pData at 0, int m_cbSize at 8, the sender's SteamNetworkingIdentity at 16; freed with ..._t_Release.
//   FriendGameInfo_t starts with the CGameID; its low 24 bits are the app id (418370 = Resident Evil 7).
//   SteamNetConnectionInfo_t (696 bytes): m_idPOPRemote at 168, m_idPOPRelay at 172, m_eState at 176, m_eEndReason at 180, m_szEndDebug (128) at 184.
//
// (10.13) ONE Steam connection per exe run (struct Core below): started the first time anything needs Steam and never shut down until the exe ends. The
// friends menu and the link used to start and shut Steam down in turn (SteamAPI_Shutdown + FreeLibrary), and the app id was always the game's (418370),
// so to Steam the exe and the running game were two copies of the same program on one account: a session request from the other player could be handed
// to the game's own Steam connection, which never answers it ("relay ready (100)" and nothing else). The default is now Spacewar's 480.
#ifdef _WIN32
#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <cstring>
#include <deque>
#include <iterator>
#include <mutex>

#include "steam_dyn.hpp"
#include "watchdog.hpp"  // (13.103)

namespace re7mp {
namespace {

constexpr int kChannel = 7;  // the exe's own channel: the other mod uses another one, so the two cannot read each other's packets
constexpr int kSendNoNagle = 1;
constexpr int kSendReliable = 8;
constexpr int kSendAutoRestart = 32;
constexpr int kIdentitySize = 136;
constexpr int kInfoBuffer = 1024;        // SteamNetConnectionInfo_t is 696 bytes; a newer SDK may grow it, so ask for room
constexpr int kFriendFlagImmediate = 4;  // regular friends
constexpr int kMaxFriends = 400;

using Ptr = void*;
using Fn_Ptr = Ptr(__cdecl*)();
using Fn_Void = void(__cdecl*)();
using Fn_Bool = bool(__cdecl*)();
using Fn_InitFlat = int(__cdecl*)(char* errMsg);  // ESteamAPIInitResult (0 = OK); errMsg is 1024 bytes

const char* app_name(int id) {
    if (id == kSteamAppIdDefault) return "Spacewar";
    if (id == kSteamAppIdRe7) return "Resident Evil 7";
    return "custom";
}

// (12.35) STEAM'S "JOIN GAME". Steam hands a friend's connect line to the running program as a CALLBACK (GameRichPresenceJoinRequested_t, id 337): the program
// gives Steam an object (a C++ CCallbackBase) and Steam calls its virtual functions. The exe has no Steam SDK headers, so the object is made by hand: a pointer to
// a table of three functions, then the two data members of CCallbackBase (a flags byte at offset 8 and the callback id at offset 12). Steam's own SteamAPI_RegisterCallback
// fills in the id and the flags. The three slots are Run(void*) and Run(void*, bool, uint64) (in the order the compiler chose: MSVC puts the second first) and
// GetCallbackSizeBytes(). The SAME function stands in both Run slots and reads only the first argument, so the order does not matter.
constexpr int kCbGameRichPresenceJoinRequested = 337;  // k_iSteamFriendsCallbacks (300) + 37
struct JoinRequestedParam {
    uint64_t friend_id;    // CSteamID of the friend who asked
    char connect[256];     // the "connect" line from that friend's rich presence
};

struct JoinInbox {
    std::mutex mu;  // separate from Core::mu: the callback runs inside SteamAPI_RunCallbacks, which is called with Core::mu held
    std::deque<std::pair<uint64_t, std::string>> queue;
    uint64_t seen = 0;
};
JoinInbox& join_inbox() {
    static JoinInbox* j = new JoinInbox();
    return *j;
}

void __cdecl join_run(void* self, void* param, bool io_failure, uint64_t call) {
    (void)self;
    (void)io_failure;
    (void)call;
    if (!param) return;
    const auto* p = static_cast<const JoinRequestedParam*>(param);
    char text[257];
    std::memcpy(text, p->connect, 256);
    text[256] = 0;  // Steam's text is terminated, but never trust a buffer that long without checking
    JoinInbox& j = join_inbox();
    std::lock_guard<std::mutex> g(j.mu);
    ++j.seen;
    if (j.queue.size() < 8) j.queue.emplace_back(p->friend_id, std::string(text));
}
int __cdecl join_size(void* self) {
    (void)self;
    return static_cast<int>(sizeof(JoinRequestedParam));
}

struct CallbackObject {
    void* const* vtable;
    uint8_t flags;      // CCallbackBase::m_nCallbackFlags (Steam sets the "registered" bit)
    int callback_id;    // CCallbackBase::m_iCallback (Steam sets it)
};
static_assert(sizeof(void*) == 8, "the callback object layout below is the 64-bit one");
static_assert(offsetof(CallbackObject, flags) == 8 && offsetof(CallbackObject, callback_id) == 12, "CCallbackBase layout");
void* const g_join_vtable[3] = {reinterpret_cast<void*>(&join_run), reinterpret_cast<void*>(&join_run), reinterpret_cast<void*>(&join_size)};

// The one Steam connection of this process. Every SteamDyn (the link, the friends menu) is a thin handle onto it; calls are serialised with `mu`
// because the friends menu runs on its own thread while the link runs on the engine thread.
struct Core {
    std::mutex mu;
    std::string path, missing;
    HMODULE lib = nullptr;
    bool inited = false, ready = false;
    int app_id = 0;
    uint64_t self = 0;
    Fn_Void run = nullptr;
    Ptr msgs = nullptr, utils = nullptr, user = nullptr, friends = nullptr;
    uint64_t(__cdecl* f_get_id)(Ptr) = nullptr;
    const char*(__cdecl* f_persona)(Ptr) = nullptr;
    const char*(__cdecl* f_fname)(Ptr, uint64_t) = nullptr;
    int(__cdecl* f_fcount)(Ptr, int) = nullptr;
    uint64_t(__cdecl* f_fbyidx)(Ptr, int, int) = nullptr;
    int(__cdecl* f_fstate)(Ptr, uint64_t) = nullptr;
    bool(__cdecl* f_fgame)(Ptr, uint64_t, Ptr) = nullptr;
    void(__cdecl* f_reqinfo)(Ptr, uint64_t, bool) = nullptr;
    void(__cdecl* f_relay_init)(Ptr) = nullptr;
    int(__cdecl* f_relay_get)(Ptr, Ptr) = nullptr;
    void(__cdecl* f_id_clear)(Ptr) = nullptr;
    void(__cdecl* f_id_set)(Ptr, uint64_t) = nullptr;
    uint64_t(__cdecl* f_id_get)(Ptr) = nullptr;
    int(__cdecl* f_send)(Ptr, Ptr, const void*, uint32_t, int, int) = nullptr;
    int(__cdecl* f_recv)(Ptr, int, Ptr*, int) = nullptr;
    bool(__cdecl* f_accept)(Ptr, Ptr) = nullptr;
    void(__cdecl* f_release)(Ptr) = nullptr;
    // (10.13) optional: the session's own state and its closing. A DLL without them still carries data; the log just says less.
    int(__cdecl* f_sess_info)(Ptr, Ptr, Ptr, Ptr) = nullptr;
    bool(__cdecl* f_sess_close)(Ptr, Ptr) = nullptr;
    // (12.35) rich presence and the join-request callback; all optional (a DLL without them just has no "Join Game")
    bool(__cdecl* f_set_rp)(Ptr, const char*, const char*) = nullptr;
    void(__cdecl* f_clear_rp)(Ptr) = nullptr;
    void(__cdecl* f_cb_register)(void*, int) = nullptr;
    // (12.120) avatars (ISteamFriends + ISteamUtils) and Steam's game invite; all optional
    Ptr sutils = nullptr;
    int(__cdecl* f_avatar)(Ptr, uint64_t) = nullptr;
    bool(__cdecl* f_img_size)(Ptr, int, uint32_t*, uint32_t*) = nullptr;
    bool(__cdecl* f_img_rgba)(Ptr, int, uint8_t*, int) = nullptr;
    bool(__cdecl* f_invite)(Ptr, uint64_t, const char*) = nullptr;
    CallbackObject join_cb{g_join_vtable, 0, 0};
    std::string join_note = "join requests: not set up yet";

    template <class F>
    F proc(const char* name, bool required) {
        F f = lib ? reinterpret_cast<F>(GetProcAddress(lib, name)) : nullptr;
        if (!f && required) {
            if (!missing.empty()) missing += ", ";
            missing += name;
        }
        return f;
    }
    static Ptr call(Fn_Ptr f) { return f ? f() : nullptr; }
    void make_identity(uint8_t* ident, uint64_t id) {
        std::memset(ident, 0, kIdentitySize);
        f_id_clear(ident);
        f_id_set(ident, id);
    }

    bool load(const std::vector<std::filesystem::path>& dirs, std::string& err) {
        if (lib) return true;
        std::string tried;
        for (const auto& d : dirs) {
            const std::filesystem::path p = d / L"steam_api64.dll";
            std::error_code ec;
            if (!std::filesystem::exists(p, ec)) continue;
            lib = LoadLibraryExW(p.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            if (lib) {
                path = p.u8string();
                return true;
            }
            tried += (tried.empty() ? "" : "; ") + p.u8string() + " (Windows error " + std::to_string(GetLastError()) + ")";
        }
        err = tried.empty() ? "steam_api64.dll was not found (looked in the RE7 folder and Steam's folder): set the RE7 folder in the Install tab, or use the direct connection."
                            : "could not load steam_api64.dll: " + tried;
        return false;
    }
    void unload() {
        if (lib) FreeLibrary(lib);
        lib = nullptr;
        inited = ready = false;
        msgs = utils = user = friends = nullptr;
    }
    void abandon() {  // a start that failed half way: back to nothing, so the next try is a clean one
        if (inited) {
            if (auto sd = proc<Fn_Void>("SteamAPI_Shutdown", false)) sd();
        }
        unload();
    }

    // Starts Steam once. Called with `mu` held. A second call (any caller) finds it ready and returns at once.
    bool start(const std::vector<std::filesystem::path>& dirs, int want_app, std::string& err) {
        if (ready) return true;
        missing.clear();
        // The Steam interfaces ask which program this process is. It must be said BEFORE the DLL is loaded and started: both the process environment
        // and the C runtime's copy are set, since the DLL may read either.
        const std::string id = std::to_string(want_app);
        SetEnvironmentVariableA("SteamAppId", id.c_str());
        SetEnvironmentVariableA("SteamGameId", id.c_str());
        _putenv_s("SteamAppId", id.c_str());
        _putenv_s("SteamGameId", id.c_str());
        if (!load(dirs, err)) return false;
        char msg[1024] = {0};
        bool ok = false;
        if (auto init_flat = proc<Fn_InitFlat>("SteamAPI_InitFlat", false)) {
            const int r = init_flat(msg);
            ok = (r == 0);
            if (!ok) err = std::string("Steam did not start (answer ") + std::to_string(r) + "): " + (msg[0] ? msg : "no reason given");
        } else if (auto init = proc<Fn_Bool>("SteamAPI_Init", true)) {
            ok = init();
            if (!ok) err = "Steam did not start (SteamAPI_Init said no): is the Steam client running and signed in? Is it the same Windows user as the game?";
        } else {
            err = "steam_api64.dll has no SteamAPI_Init";
            unload();
            return false;
        }
        if (!ok) {
            unload();
            return false;
        }
        inited = true;
        app_id = want_app;
        run = proc<Fn_Void>("SteamAPI_RunCallbacks", true);
        auto acc = [&](const char* n) { return proc<Fn_Ptr>(n, true); };
        msgs = call(acc("SteamAPI_SteamNetworkingMessages_SteamAPI_v002"));
        utils = call(acc("SteamAPI_SteamNetworkingUtils_SteamAPI_v003"));
        user = call(acc("SteamAPI_SteamUser_v021"));
        friends = call(acc("SteamAPI_SteamFriends_v017"));
        if (!msgs || !utils || !user) {
            err = std::string("Steam started, but its interfaces are not available here (") + (!msgs ? "networking messages " : "") + (!utils ? "networking utils " : "") +
                  (!user ? "user " : "") + "missing): this steam_api64.dll is too old for the relay; the direct connection still works.";
            abandon();
            return false;
        }
        f_get_id = proc<uint64_t(__cdecl*)(Ptr)>("SteamAPI_ISteamUser_GetSteamID", true);
        f_persona = proc<const char*(__cdecl*)(Ptr)>("SteamAPI_ISteamFriends_GetPersonaName", false);
        f_fname = proc<const char*(__cdecl*)(Ptr, uint64_t)>("SteamAPI_ISteamFriends_GetFriendPersonaName", false);
        f_fcount = proc<int(__cdecl*)(Ptr, int)>("SteamAPI_ISteamFriends_GetFriendCount", false);
        f_fbyidx = proc<uint64_t(__cdecl*)(Ptr, int, int)>("SteamAPI_ISteamFriends_GetFriendByIndex", false);
        f_fstate = proc<int(__cdecl*)(Ptr, uint64_t)>("SteamAPI_ISteamFriends_GetFriendPersonaState", false);
        f_fgame = proc<bool(__cdecl*)(Ptr, uint64_t, Ptr)>("SteamAPI_ISteamFriends_GetFriendGamePlayed", false);
        f_reqinfo = proc<void(__cdecl*)(Ptr, uint64_t, bool)>("SteamAPI_ISteamFriends_RequestUserInformation", false);
        f_relay_init = proc<void(__cdecl*)(Ptr)>("SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess", true);
        f_relay_get = proc<int(__cdecl*)(Ptr, Ptr)>("SteamAPI_ISteamNetworkingUtils_GetRelayNetworkStatus", true);
        f_id_clear = proc<void(__cdecl*)(Ptr)>("SteamAPI_SteamNetworkingIdentity_Clear", true);
        f_id_set = proc<void(__cdecl*)(Ptr, uint64_t)>("SteamAPI_SteamNetworkingIdentity_SetSteamID64", true);
        f_id_get = proc<uint64_t(__cdecl*)(Ptr)>("SteamAPI_SteamNetworkingIdentity_GetSteamID64", true);
        f_send = proc<int(__cdecl*)(Ptr, Ptr, const void*, uint32_t, int, int)>("SteamAPI_ISteamNetworkingMessages_SendMessageToUser", true);
        f_recv = proc<int(__cdecl*)(Ptr, int, Ptr*, int)>("SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel", true);
        f_accept = proc<bool(__cdecl*)(Ptr, Ptr)>("SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser", true);
        f_release = proc<void(__cdecl*)(Ptr)>("SteamAPI_SteamNetworkingMessage_t_Release", true);
        f_sess_info = proc<int(__cdecl*)(Ptr, Ptr, Ptr, Ptr)>("SteamAPI_ISteamNetworkingMessages_GetSessionConnectionInfo", false);
        f_sess_close = proc<bool(__cdecl*)(Ptr, Ptr)>("SteamAPI_ISteamNetworkingMessages_CloseSessionWithUser", false);
        if (!missing.empty()) {
            err = "steam_api64.dll lacks " + missing + ": it is too old for the relay; the direct connection still works.";
            abandon();
            return false;
        }
        self = f_get_id(user);
        if (f_relay_init) f_relay_init(utils);
        // (12.35) rich presence, and the callback that carries a friend's "Join Game" to this exe
        f_set_rp = proc<bool(__cdecl*)(Ptr, const char*, const char*)>("SteamAPI_ISteamFriends_SetRichPresence", false);
        f_clear_rp = proc<void(__cdecl*)(Ptr)>("SteamAPI_ISteamFriends_ClearRichPresence", false);
        f_cb_register = proc<void(__cdecl*)(void*, int)>("SteamAPI_RegisterCallback", false);
        // (12.120) avatars and invites
        for (const char* nm : {"SteamAPI_SteamUtils_v010", "SteamAPI_SteamUtils_v009"}) {
            if (sutils) break;
            if (auto a = proc<Fn_Ptr>(nm, false)) sutils = call(a);
        }
        f_avatar = proc<int(__cdecl*)(Ptr, uint64_t)>("SteamAPI_ISteamFriends_GetMediumFriendAvatar", false);
        f_img_size = proc<bool(__cdecl*)(Ptr, int, uint32_t*, uint32_t*)>("SteamAPI_ISteamUtils_GetImageSize", false);
        f_img_rgba = proc<bool(__cdecl*)(Ptr, int, uint8_t*, int)>("SteamAPI_ISteamUtils_GetImageRGBA", false);
        f_invite = proc<bool(__cdecl*)(Ptr, uint64_t, const char*)>("SteamAPI_ISteamFriends_InviteUserToGame", false);
        if (f_cb_register && run) {
            f_cb_register(&join_cb, kCbGameRichPresenceJoinRequested);
            join_note = "join requests: listening (callback " + std::to_string(kCbGameRichPresenceJoinRequested) + ")";
        } else {
            join_note = std::string("join requests: not available (steam_api64.dll has no ") + (!f_cb_register ? "SteamAPI_RegisterCallback" : "SteamAPI_RunCallbacks") + ")";
        }
        if (!f_set_rp) join_note += "; no rich presence (no \"Join Game\" for friends)";
        ready = true;
        return true;
    }
};

Core& core() {
    static Core* c = new Core();  // (never destroyed: Steam stays up until the exe ends, and nothing runs at exit that could touch a dead Steam)
    return *c;
}

// (12.120, a function of its own since 13.88) the caller holds c.mu
bool read_avatar(Core& c, uint64_t id, SteamFriendInfo& f) {
    if (!(c.friends && c.f_avatar && c.sutils && c.f_img_size && c.f_img_rgba)) return false;
    const int img = c.f_avatar(c.friends, id);
    uint32_t w = 0, h = 0;
    if (img > 0 && c.f_img_size(c.sutils, img, &w, &h) && w > 0 && h > 0 && w <= 256 && h <= 256) {
        f.avatar_rgba.resize(static_cast<size_t>(w) * h * 4);
        if (c.f_img_rgba(c.sutils, img, f.avatar_rgba.data(), static_cast<int>(f.avatar_rgba.size()))) {
            f.avatar_w = static_cast<int>(w);
            f.avatar_h = static_cast<int>(h);
            return true;
        }
        f.avatar_rgba.clear();
    } else if (img <= 0 && c.f_reqinfo) {
        c.f_reqinfo(c.friends, id, false);  // false = the avatar too
    }
    return false;
}

class SteamDyn : public ISteamApi {
public:
    SteamDyn(std::vector<std::filesystem::path> dirs, int app_id) : dirs_(std::move(dirs)), app_id_(app_id) {}
    ~SteamDyn() override = default;  // (the Steam connection belongs to the process, not to this handle)

    bool init(std::string& err) override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (c.ready) {
            if (c.app_id != app_id_) note_ = "this exe run started Steam as app id " + std::to_string(c.app_id) + "; restart it to use " + std::to_string(app_id_);
            return true;
        }
        return c.start(dirs_, app_id_, err);
    }

    void run_callbacks() override {
        const WatchCall watch("Steam: callbacks");  // (13.103) also while it waits for the lock
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (c.ready && c.run) c.run();
    }
    uint64_t self_id() override {
        Core& c = core();
        return c.ready ? c.self : 0;
    }
    std::string self_name() override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready || !c.friends || !c.f_persona) return std::string();
        const char* n = c.f_persona(c.friends);
        return n ? n : "";
    }
    int relay_status() override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        return c.ready ? c.f_relay_get(c.utils, nullptr) : 0;
    }
    std::string app_text() override {
        Core& c = core();
        if (!c.ready) return std::string();
        std::string t = "app id " + std::to_string(c.app_id) + " (" + app_name(c.app_id) + ")";
        if (!note_.empty()) t += "; " + note_;
        t += "; " + c.join_note;  // (12.35)
        return t;
    }

    std::vector<SteamFriendInfo> friends() override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        std::vector<SteamFriendInfo> online, offline;
        if (!c.ready || !c.friends || !c.f_fcount || !c.f_fbyidx) return online;
        alignas(8) uint8_t info[64] = {0};  // FriendGameInfo_t is 24 bytes
        const int n = c.f_fcount(c.friends, kFriendFlagImmediate);
        for (int i = 0; i < n && i < kMaxFriends; ++i) {
            const uint64_t id = c.f_fbyidx(c.friends, i, kFriendFlagImmediate);
            if (id == 0) continue;
            SteamFriendInfo f;
            f.id = id;
            const char* nm = c.f_fname ? c.f_fname(c.friends, id) : nullptr;
            f.name = nm ? nm : "";
            f.state = c.f_fstate ? c.f_fstate(c.friends, id) : 0;
            f.online = f.state != 0;
            // (12.120) the avatar: 0 = none, -1 = Steam is still loading it (asked for below; the picker reads the list again a moment later)
            read_avatar(c, id, f);
            if (f.online && c.f_fgame) {
                std::memset(info, 0, sizeof(info));
                if (c.f_fgame(c.friends, id, info)) {
                    uint64_t gid = 0;
                    std::memcpy(&gid, info, sizeof(gid));
                    f.in_re7 = (gid & 0xFFFFFFULL) == static_cast<uint64_t>(kSteamAppIdRe7);
                }
            }
            (f.online ? online : offline).push_back(std::move(f));
        }
        // In RE7 first, then the other online friends, then the offline ones.
        std::stable_sort(online.begin(), online.end(), [](const SteamFriendInfo& a, const SteamFriendInfo& b) { return a.in_re7 && !b.in_re7; });
        online.insert(online.end(), std::make_move_iterator(offline.begin()), std::make_move_iterator(offline.end()));
        return online;
    }

    bool accept_session(uint64_t peer) override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready) return false;
        alignas(8) uint8_t ident[kIdentitySize];
        c.make_identity(ident, peer);
        if (c.friends && c.f_reqinfo) c.f_reqinfo(c.friends, peer, true);  // so the friend's name is known by the time it is shown
        return c.f_accept(c.msgs, ident);
    }

    int send(uint64_t peer, const void* data, size_t len, bool reliable) override {
        const WatchCall watch("Steam: sending");  // (13.103) also while it waits for the lock
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready || len == 0 || len > 512 * 1024) return 0;
        alignas(8) uint8_t ident[kIdentitySize];
        c.make_identity(ident, peer);
        const int flags = (reliable ? kSendReliable : 0) | kSendNoNagle | kSendAutoRestart;
        return c.f_send(c.msgs, ident, data, static_cast<uint32_t>(len), flags, kChannel);
    }

    void receive(std::vector<SteamMessage>& out, int max) override {
        const WatchCall watch("Steam: receiving");  // (13.103) also while it waits for the lock
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready) return;
        Ptr arr[32];
        if (max > 32) max = 32;
        const int n = c.f_recv(c.msgs, kChannel, arr, max);
        for (int i = 0; i < n; ++i) {
            const uint8_t* m = static_cast<const uint8_t*>(arr[i]);
            Ptr data = nullptr;
            int size = 0;
            std::memcpy(&data, m, sizeof(data));
            std::memcpy(&size, m + 8, sizeof(size));
            SteamMessage sm;
            sm.from = c.f_id_get(const_cast<uint8_t*>(m) + 16);
            if (data && size > 0) sm.data.assign(static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + size);
            c.f_release(arr[i]);
            out.push_back(std::move(sm));
        }
    }

    SteamSessionInfo session_info(uint64_t peer) override {
        const WatchCall watch("Steam: state of the session");  // (13.103)
        SteamSessionInfo si;
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready || !c.f_sess_info) return si;
        alignas(8) uint8_t ident[kIdentitySize];
        c.make_identity(ident, peer);
        alignas(8) uint8_t info[kInfoBuffer];
        std::memset(info, 0, sizeof(info));
        const int state = c.f_sess_info(c.msgs, ident, info, nullptr);
        si.known = true;
        si.state = state;
        if (state != 0) {  // (with no session the structure is not filled in)
            std::memcpy(&si.pop_remote, info + 168, sizeof(si.pop_remote));
            std::memcpy(&si.pop_relay, info + 172, sizeof(si.pop_relay));
            std::memcpy(&si.end_reason, info + 180, sizeof(si.end_reason));
            info[184 + 127] = 0;
            si.end_debug = reinterpret_cast<const char*>(info + 184);
        }
        return si;
    }

    // (12.35) STEAM'S OWN INVITES (see steam_api.hpp)
    bool set_rich_presence(const std::string& key, const std::string& value) override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready || !c.friends || !c.f_set_rp) return false;
        return c.f_set_rp(c.friends, key.c_str(), value.empty() ? nullptr : value.c_str());  // (an empty value clears the key)
    }
    void clear_rich_presence() override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (c.ready && c.friends && c.f_clear_rp) c.f_clear_rp(c.friends);
    }
    bool invite_to_game(uint64_t friend_id, const std::string& connect) override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready || !c.friends || !c.f_invite) return false;
        return c.f_invite(c.friends, friend_id, connect.c_str());
    }
    bool take_join_request(uint64_t& friend_id, std::string& connect) override {
        JoinInbox& j = join_inbox();
        std::lock_guard<std::mutex> g(j.mu);
        if (j.queue.empty()) return false;
        friend_id = j.queue.front().first;
        connect = j.queue.front().second;
        j.queue.pop_front();
        return true;
    }

    void close_session(uint64_t peer) override {
        Core& c = core();
        std::lock_guard<std::mutex> g(c.mu);
        if (!c.ready || !c.f_sess_close) return;
        alignas(8) uint8_t ident[kIdentitySize];
        c.make_identity(ident, peer);
        c.f_sess_close(c.msgs, ident);
    }

private:
    std::vector<std::filesystem::path> dirs_;
    int app_id_;
    std::string note_;
};

}  // namespace

std::unique_ptr<ISteamApi> make_steam_api_dynamic(const std::vector<std::filesystem::path>& dirs, int app_id) {
    return std::make_unique<SteamDyn>(dirs, app_id > 0 ? app_id : kSteamAppIdDefault);
}

std::vector<SteamFriendInfo> steam_friends_once(const std::vector<std::filesystem::path>& dirs, std::string& err, int app_id) {
    auto api = make_steam_api_dynamic(dirs, app_id);
    if (!api->init(err)) return {};
    api->run_callbacks();
    auto list = api->friends();
    // (12.120) avatars Steam had not loaded yet: a second read after it had a moment (callbacks pumped) to fetch them
    bool missing = false;
    for (const auto& f : list) if (f.avatar_rgba.empty()) { missing = true; break; }
    if (missing) {
        for (int i = 0; i < 12; ++i) { Sleep(100); api->run_callbacks(); }
        auto again = api->friends();
        if (again.size() == list.size()) list = std::move(again);
    }
    if (list.empty()) err = "Steam lists no friends for this account (or it has not loaded them yet: try again in a few seconds)";
    return list;
}

bool steam_avatar_now(uint64_t id, SteamFriendInfo& out) {  // (13.88)
    Core& c = core();
    std::unique_lock<std::mutex> g(c.mu, std::try_to_lock);  // (the window asks: it never waits for the link's own calls)
    if (!g.owns_lock() || !c.ready || id == 0) return false;
    out.id = id;
    return read_avatar(c, id, out);
}

// (13.207) ISteamUser's voice calls. Steam takes the microphone chosen in Steam's own settings, leaves out silence and packs it; each piece can be unpacked by itself.
namespace {
struct VoiceCalls {
    void(__cdecl* start)(Ptr) = nullptr;
    void(__cdecl* stop)(Ptr) = nullptr;
    int(__cdecl* available)(Ptr, uint32_t*, uint32_t*, uint32_t) = nullptr;
    int(__cdecl* get)(Ptr, bool, void*, uint32_t, uint32_t*, bool, void*, uint32_t, uint32_t*, uint32_t) = nullptr;
    int(__cdecl* unpack)(Ptr, const void*, uint32_t, void*, uint32_t, uint32_t*, uint32_t) = nullptr;
    bool all() const { return start && stop && available && get && unpack; }
};
const VoiceCalls& voice_calls(Core& c) {  // (Core::mu is held)
    static VoiceCalls v;
    if (!v.all() && c.lib) {
        const auto get = [&](auto& f, const char* n) { f = reinterpret_cast<std::remove_reference_t<decltype(f)>>(GetProcAddress(c.lib, n)); };
        get(v.start, "SteamAPI_ISteamUser_StartVoiceRecording");
        get(v.stop, "SteamAPI_ISteamUser_StopVoiceRecording");
        get(v.available, "SteamAPI_ISteamUser_GetAvailableVoice");
        get(v.get, "SteamAPI_ISteamUser_GetVoice");
        get(v.unpack, "SteamAPI_ISteamUser_DecompressVoice");
    }
    return v;
}
}  // namespace
bool steam_voice_ready() {
    Core& c = core();
    std::lock_guard<std::mutex> g(c.mu);
    return c.ready && c.user;
}
bool steam_voice_record(bool on, std::string& err) {
    Core& c = core();
    std::lock_guard<std::mutex> g(c.mu);
    if (!c.ready || !c.user) { err = "Steam is not reachable"; return false; }
    const auto& v = voice_calls(c);
    if (!v.all()) { err = "this steam_api64.dll has no voice"; return false; }
    if (on) v.start(c.user); else v.stop(c.user);
    return true;
}
bool steam_voice_read(std::vector<uint8_t>& out) {
    Core& c = core();
    std::lock_guard<std::mutex> g(c.mu);
    if (!c.ready || !c.user) return false;
    const auto& v = voice_calls(c);
    uint32_t n = 0;
    if (!v.all() || v.available(c.user, &n, nullptr, 0) != 0 || n == 0) return false;  // 0 = k_EVoiceResultOK
    out.resize(std::max<uint32_t>(n, 8192));
    uint32_t got = 0;
    if (v.get(c.user, true, out.data(), static_cast<uint32_t>(out.size()), &got, false, nullptr, 0, nullptr, 0) != 0 || got == 0) { out.clear(); return false; }
    out.resize(got);
    return true;
}
bool steam_voice_unpack(const std::vector<uint8_t>& packed, int rate, std::vector<int16_t>& pcm) {
    Core& c = core();
    std::lock_guard<std::mutex> g(c.mu);
    if (!c.ready || !c.user || packed.empty()) return false;
    const auto& v = voice_calls(c);
    if (!v.all()) return false;
    pcm.resize(static_cast<size_t>(rate));  // one second is far more than a piece holds
    uint32_t bytes = 0;
    if (v.unpack(c.user, packed.data(), static_cast<uint32_t>(packed.size()), pcm.data(), static_cast<uint32_t>(pcm.size() * 2), &bytes, static_cast<uint32_t>(rate)) != 0) { pcm.clear(); return false; }
    pcm.resize(bytes / 2);
    return !pcm.empty();
}

// (12.120) Sends Steam's game invite to a friend with this program's own Steam connection (started for the call, or the one already open).
bool steam_invite_once(const std::vector<std::filesystem::path>& dirs, int app_id, uint64_t friend_id, const std::string& connect, std::string& err) {
    auto api = make_steam_api_dynamic(dirs, app_id);
    if (!api->init(err)) return false;
    api->run_callbacks();
    if (!api->invite_to_game(friend_id, connect)) {
        err = "Steam did not send the invite (this steam_api64.dll may not have InviteUserToGame, or the friend cannot be invited right now)";
        return false;
    }
    for (int i = 0; i < 5; ++i) { Sleep(100); api->run_callbacks(); }
    return true;
}

int steam_list_saves(const std::vector<std::filesystem::path>& dirs, const std::filesystem::path& coop_dir, uint32_t account, const std::string& remove) {
    namespace fs = std::filesystem;
    const std::string id = std::to_string(kSteamAppIdRe7);  // said before the DLL is loaded; the launcher's own 480 is inherited otherwise
    for (const char* n : {"SteamAppId", "SteamGameId"}) {
        SetEnvironmentVariableA(n, id.c_str());
        _putenv_s(n, id.c_str());
    }
    HMODULE lib = nullptr;
    for (const auto& d : dirs) {
        lib = LoadLibraryExW((d / L"steam_api64.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (lib) break;
    }
    if (!lib) return kSavesNoSteam;
    auto get = [&](const char* n) { return reinterpret_cast<void*>(GetProcAddress(lib, n)); };
    if (auto flat = reinterpret_cast<Fn_InitFlat>(get("SteamAPI_InitFlat"))) {
        char msg[1024] = {0};
        if (flat(msg) != 0) return kSavesNoSteam;
    } else {
        auto init = reinterpret_cast<Fn_Bool>(get("SteamAPI_Init"));
        if (!init || !init()) return kSavesNoSteam;
    }
    auto first = [&](const std::string& base, int from, int to) -> Ptr {
        for (int v = from; v >= to; --v) {
            const std::string n = base + (v < 10 ? "00" : "0") + std::to_string(v);
            if (auto f = reinterpret_cast<Fn_Ptr>(get(n.c_str()))) return f();
        }
        return nullptr;
    };
    const int result = [&]() -> int {
        const Ptr rs = first("SteamAPI_SteamRemoteStorage_v", 20, 13), us = first("SteamAPI_SteamUser_v", 30, 20);
        auto steam_id = reinterpret_cast<uint64_t(__cdecl*)(Ptr)>(get("SteamAPI_ISteamUser_GetSteamID"));
        auto exists = reinterpret_cast<bool(__cdecl*)(Ptr, const char*)>(get("SteamAPI_ISteamRemoteStorage_FileExists"));
        auto write = reinterpret_cast<bool(__cdecl*)(Ptr, const char*, const void*, int32_t)>(get("SteamAPI_ISteamRemoteStorage_FileWrite"));
        if (!rs || !us || !steam_id || !exists || !write) return kSavesNoSteam;
        if (static_cast<uint32_t>(steam_id(us) & 0xFFFFFFFFULL) != account) return kSavesOtherAccount;  // Steam would write into the other account's folder
        {   // Steam writes into its own folder whatever path was typed in the launcher: a copy of that folder somewhere else must not end up in the real one
            wchar_t sp[MAX_PATH] = L"";
            DWORD n = sizeof(sp);
            std::error_code e;
            if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, sp, &n) != ERROR_SUCCESS ||
                !fs::equivalent(fs::path(sp) / "userdata" / std::to_string(account) / id / "remote" / coop_dir.filename(), coop_dir, e))
                return kSavesOtherFolder;
        }
        if (!remove.empty()) {  // (13.182)
            auto del = reinterpret_cast<bool(__cdecl*)(Ptr, const char*)>(get("SteamAPI_ISteamRemoteStorage_FileDelete"));
            const std::string name = coop_dir.filename().u8string() + "/" + remove;
            if (!del || remove.find_first_of("/\\:") != std::string::npos || name.rfind("win64_save_coop", 0) != 0) return kSavesNotWritten;
            if (exists(rs, name.c_str())) del(rs, name.c_str());
            return exists(rs, name.c_str()) ? kSavesNotWritten : kSavesListed;
        }
        auto read = [](const fs::path& p, std::string& out) {
            std::ifstream f(p, std::ios::binary);
            if (!f) return false;
            out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
            return !f.bad();
        };
        std::vector<std::pair<fs::file_time_type, fs::path>> files;
        std::error_code ec;
        for (fs::directory_iterator it(coop_dir, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().u8string();
            if (n.rfind("data", 0) == 0 && it->path().extension() == ".bin") files.emplace_back(fs::last_write_time(it->path(), ec), it->path());
        }
        if (ec) return kSavesNotWritten;
        std::sort(files.begin(), files.end());  // oldest first, so the newest save is also the newest to Steam
        for (const auto& [when, p] : files) {
            const std::string name = coop_dir.filename().u8string() + "/" + p.filename().u8string();
            if (exists(rs, name.c_str())) continue;
            std::string data, back;
            if (!read(p, data) || data.empty() || data.size() > 0x7FFFFFFF) return kSavesNotWritten;
            const bool ok = write(rs, name.c_str(), data.data(), static_cast<int32_t>(data.size()));
            if (!read(p, back) || back != data) {  // Steam writes the file again: never leave it any different
                std::ofstream f(p, std::ios::binary | std::ios::trunc);
                f.write(data.data(), static_cast<std::streamsize>(data.size()));
                return kSavesChanged;
            }
            fs::last_write_time(p, when, ec);  // the launcher's list shows when the save was made
            if (!ok || !exists(rs, name.c_str())) return kSavesNotWritten;
        }
        return kSavesListed;
    }();
    if (auto down = reinterpret_cast<Fn_Void>(get("SteamAPI_Shutdown"))) down();
    return result;
}

}  // namespace re7mp
#endif  // _WIN32
