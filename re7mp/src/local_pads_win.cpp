#include "local_pads_win.hpp"

#include <windows.h>
#include <cfgmgr32.h>
#include <hidsdi.h>

#include <cwchar>
#include <map>
#include <mutex>
#include <string>
#include <thread>

namespace re7mp {
namespace {

struct Dev {
    PadSeen pad;
    std::vector<uint8_t> parsed;  // Windows' description of its reports
};
std::mutex g_mu;
std::map<HANDLE, Dev> g_devs;

std::string plain(const std::wstring& w) {
    std::string s;
    for (const wchar_t c : w) s += c < 128 ? static_cast<char>(c) : '?';
    return s;
}

// A wired Xbox One / Series pad says 02FF whatever it is; the USB device above it carries the real model.
uint16_t real_xbox_pid(const std::wstring& path) {  // \\?\HID#VID_045E&PID_02FF&IG_00#7&...#{...}
    const size_t end = path.rfind(L'#');
    if (path.size() < 8 || end == std::wstring::npos || end <= 4) return 0x02FF;
    std::wstring id = path.substr(4, end - 4);
    for (auto& c : id) if (c == L'#') c = L'\\';
    DEVINST node = 0;
    if (CM_Locate_DevNodeW(&node, id.data(), CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS) return 0x02FF;
    for (int up = 0; up < 5 && CM_Get_Parent(&node, node, 0) == CR_SUCCESS; ++up) {
        wchar_t t[MAX_DEVICE_ID_LEN]{};
        if (CM_Get_Device_IDW(node, t, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) break;
        const wchar_t* at = std::wcsstr(t, L"VID_045E&PID_");
        const unsigned long p = at ? std::wcstoul(at + 13, nullptr, 16) : 0;
        if (p != 0 && p < 0xFFFF && p != 0x02FF) return static_cast<uint16_t>(p);
    }
    return 0x02FF;
}

void add(HANDLE h) {
    RID_DEVICE_INFO info{};
    info.cbSize = sizeof(info);
    UINT n = sizeof(info);
    if (GetRawInputDeviceInfoW(h, RIDI_DEVICEINFO, &info, &n) == static_cast<UINT>(-1) || info.dwType != RIM_TYPEHID) return;
    if (info.hid.usUsagePage != 1 || (info.hid.usUsage != 4 && info.hid.usUsage != 5)) return;
    if (info.hid.dwVendorId == 0x28DE && info.hid.dwProductId == 0x11FF) return;  // Steam's own stand-in for a real one
    Dev d;
    d.pad.vid = static_cast<uint16_t>(info.hid.dwVendorId);
    d.pad.pid = static_cast<uint16_t>(info.hid.dwProductId);
    n = 0;
    GetRawInputDeviceInfoW(h, RIDI_DEVICENAME, nullptr, &n);
    std::wstring path(n, L'\0');
    if (n == 0 || GetRawInputDeviceInfoW(h, RIDI_DEVICENAME, path.data(), &n) == static_cast<UINT>(-1)) return;
    while (!path.empty() && path.back() == L'\0') path.pop_back();
    d.pad.path = plain(path);
    if (d.pad.vid == 0x045E && d.pad.pid == 0x02FF) d.pad.pid = real_xbox_pid(path);
    n = 0;
    GetRawInputDeviceInfoW(h, RIDI_PREPARSEDDATA, nullptr, &n);
    d.parsed.resize(n);
    if (n) GetRawInputDeviceInfoW(h, RIDI_PREPARSEDDATA, d.parsed.data(), &n);
    HANDLE f = CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        wchar_t t[128]{};
        if (HidD_GetProductString(f, t, sizeof(t) - sizeof(wchar_t))) d.pad.product = plain(t);
        CloseHandle(f);
    }
    std::lock_guard<std::mutex> lk(g_mu);
    if (!g_devs.count(h)) g_devs[h] = std::move(d);
}

void report(HRAWINPUT in) {
    static std::vector<uint8_t> buf;
    UINT n = 0;
    GetRawInputData(in, RID_INPUT, nullptr, &n, sizeof(RAWINPUTHEADER));
    if (buf.size() < n) buf.resize(n);
    if (n == 0 || GetRawInputData(in, RID_INPUT, buf.data(), &n, sizeof(RAWINPUTHEADER)) == static_cast<UINT>(-1)) return;
    const auto* raw = reinterpret_cast<const RAWINPUT*>(buf.data());
    if (raw->header.dwType != RIM_TYPEHID) return;
    std::lock_guard<std::mutex> lk(g_mu);
    const auto it = g_devs.find(raw->header.hDevice);
    if (it == g_devs.end() || it->second.parsed.empty()) return;
    Dev& d = it->second;
    for (DWORD i = 0; i < raw->data.hid.dwCount; ++i) {
        const BYTE* r = raw->data.hid.bRawData + i * raw->data.hid.dwSizeHid;
        bool down = false;
        if (const auto sony = sony_long_report_pressed(d.pad.vid, r, raw->data.hid.dwSizeHid)) {
            down = *sony;
        } else {
            USAGE used[64];
            ULONG count = 64;
            if (HidP_GetUsages(HidP_Input, HID_USAGE_PAGE_BUTTON, 0, used, &count, reinterpret_cast<PHIDP_PREPARSED_DATA>(d.parsed.data()),
                               reinterpret_cast<PCHAR>(const_cast<BYTE*>(r)), raw->data.hid.dwSizeHid) != HIDP_STATUS_SUCCESS) continue;  // another kind of report
            down = count > 0;
        }
        if (down && !d.pad.pressed) ++d.pad.presses;
        d.pad.pressed = down;
    }
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INPUT) report(reinterpret_cast<HRAWINPUT>(l));
    if (m == WM_INPUT_DEVICE_CHANGE) {
        if (w == GIDC_ARRIVAL) add(reinterpret_cast<HANDLE>(l));
        else {
            std::lock_guard<std::mutex> lk(g_mu);
            g_devs.erase(reinterpret_cast<HANDLE>(l));
        }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

void listen() {
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"re7mp_pads";
    RegisterClassW(&wc);
    HWND h = CreateWindowW(wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
    if (!h) return;
    const DWORD how = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;  // also while a game is in front; arrivals and departures (those here already are told as arrivals)
    RAWINPUTDEVICE want[] = {{1, 4, how, h}, {1, 5, how, h}};
    RegisterRawInputDevices(want, 2, sizeof(want[0]));
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) DispatchMessageW(&msg);
}

}  // namespace

std::vector<PadSeen> seen_pads() {
    static std::once_flag once;
    std::call_once(once, [] { std::thread(listen).detach(); });
    std::vector<PadSeen> v;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        for (const auto& [h, d] : g_devs) v.push_back(d.pad);
    }
    name_pads(v);
    return v;
}

}  // namespace re7mp
