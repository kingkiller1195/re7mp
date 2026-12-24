#include "local_games_win.hpp"

#include <tlhelp32.h>

#include <algorithm>
#include <cwchar>

namespace re7mp {
namespace fs = std::filesystem;
namespace {

struct Found { DWORD pid; HWND hwnd; long area; };
BOOL CALLBACK find_window(HWND h, LPARAM lp) {
    auto* f = reinterpret_cast<Found*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    RECT r{};
    if (pid != f->pid || !IsWindowVisible(h) || GetWindow(h, GW_OWNER) != nullptr || !GetWindowRect(h, &r)) return TRUE;
    const long area = (r.right - r.left) * (r.bottom - r.top);
    if (area > f->area) { f->area = area; f->hwnd = h; }
    return TRUE;
}
HWND window_of(DWORD pid) {
    Found f{pid, nullptr, 0};
    EnumWindows(find_window, reinterpret_cast<LPARAM>(&f));
    return f.hwnd;
}

// This program's environment plus the two names that make steam_api64 take the game for RE7 (as Steam itself sets them)
std::wstring game_environment() {
    std::wstring out;
    if (wchar_t* all = GetEnvironmentStringsW()) {
        for (const wchar_t* p = all; *p; p += std::wcslen(p) + 1)
            if (_wcsnicmp(p, L"SteamAppId=", 11) != 0 && _wcsnicmp(p, L"SteamGameId=", 12) != 0) out.append(p).push_back(L'\0');
        FreeEnvironmentStringsW(all);
    }
    out.append(L"SteamAppId=418370").push_back(L'\0');
    out.append(L"SteamGameId=418370").push_back(L'\0');
    out.push_back(L'\0');
    return out;
}

struct XPad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
struct XState { DWORD packet; XPad pad; };

}  // namespace

DWORD local_game_pid(const fs::path& dir) {
    const std::wstring want = (dir / L"re7.exe").lexically_normal().wstring();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    DWORD pid = 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    for (BOOL ok = Process32FirstW(snap, &pe); ok && pid == 0; ok = Process32NextW(snap, &pe)) {
        if (lstrcmpiW(pe.szExeFile, L"re7.exe") != 0) continue;
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
        if (!h) continue;
        wchar_t buf[MAX_PATH * 2];
        DWORD n = static_cast<DWORD>(sizeof(buf) / sizeof(buf[0]));
        if (QueryFullProcessImageNameW(h, 0, buf, &n) && lstrcmpiW(std::wstring(buf, n).c_str(), want.c_str()) == 0) pid = pe.th32ProcessID;
        CloseHandle(h);
    }
    CloseHandle(snap);
    return pid;
}

bool start_local_game(const fs::path& dir, std::string& err) {
    std::wstring cmd = L"\"" + (dir / L"re7.exe").wstring() + L"\"";
    std::wstring env = game_environment();
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW((dir / L"re7.exe").wstring().c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_UNICODE_ENVIRONMENT, env.data(), dir.wstring().c_str(), &si, &pi)) {
        err = "Windows error " + std::to_string(GetLastError());
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool place_local_game(DWORD pid, const LocalRect& r) {
    HWND h = window_of(pid);
    if (!h || IsHungAppWindow(h) || IsIconic(h)) return false;  // (a player who minimised it meant to)
    const LONG_PTR frame = WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    const LONG_PTR style = GetWindowLongPtrW(h, GWL_STYLE);
    RECT now{};
    GetWindowRect(h, &now);
    if ((style & (WS_CAPTION | WS_THICKFRAME)) == 0 && now.left == r.x && now.top == r.y && now.right - now.left == r.w && now.bottom - now.top == r.h) return true;
    if (style & frame) SetWindowLongPtrW(h, GWL_STYLE, style & ~frame);
    SetWindowPos(h, nullptr, r.x, r.y, r.w, r.h, SWP_ASYNCWINDOWPOS | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    return false;
}

void front_local_game(DWORD pid) {
    if (HWND h = window_of(pid)) SetForegroundWindow(h);
}

DWORD front_pid() {
    DWORD pid = 0;
    if (HWND h = GetForegroundWindow()) GetWindowThreadProcessId(h, &pid);
    return pid;
}

void close_local_game(const fs::path& dir) {
    const DWORD pid = local_game_pid(dir);
    if (pid == 0) return;
    HANDLE p = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid);
    if (HWND h = window_of(pid)) PostMessageW(h, WM_CLOSE, 0, 0);
    if (!p) return;
    if (WaitForSingleObject(p, 3000) != WAIT_OBJECT_0) TerminateProcess(p, 0);
    CloseHandle(p);
}

std::vector<LocalRect> screen_rects(bool whole) {
    struct Ctx { bool whole; std::vector<LocalRect> v; } c{whole, {}};
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM lp) -> BOOL {
        auto* x = reinterpret_cast<Ctx*>(lp);
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoW(m, &mi)) return TRUE;
        const RECT& r = x->whole ? mi.rcMonitor : mi.rcWork;
        const LocalRect l{r.left, r.top, r.right - r.left, r.bottom - r.top};
        if (mi.dwFlags & MONITORINFOF_PRIMARY) x->v.insert(x->v.begin(), l);
        else x->v.push_back(l);
        return TRUE;
    }, reinterpret_cast<LPARAM>(&c));
    return c.v;
}

double free_memory_gb() {
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof(m);
    return GlobalMemoryStatusEx(&m) ? static_cast<double>((std::min)(m.ullAvailPhys, m.ullAvailPageFile)) / 1073741824.0 : 0.0;
}

std::vector<PadSeen> look_at_pads() {
    using Get = DWORD(WINAPI*)(DWORD, XState*);
    static const Get get = [] {
        for (const wchar_t* n : {L"xinput1_4.dll", L"xinput9_1_0.dll"})
            if (HMODULE m = LoadLibraryExW(n, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
                if (auto f = reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(m, "XInputGetState")))) return f;
        return static_cast<Get>(nullptr);
    }();
    std::vector<PadSeen> v(4);
    for (DWORD i = 0; get && i < 4; ++i) {
        XState s{};
        v[i].there = get(i, &s) == ERROR_SUCCESS;
        v[i].pressed = v[i].there && (s.pad.buttons != 0 || s.pad.lt > 60 || s.pad.rt > 60);
    }
    return v;
}

}  // namespace re7mp
