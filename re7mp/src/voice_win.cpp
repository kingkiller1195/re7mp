// (13.207, 13.208) see voice_win.hpp
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <propidl.h>
#include <audioclient.h>
#include <mmdeviceapi.h>

#include "voice_win.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <fstream>

#include "engine.hpp"

namespace re7mp {
namespace {

constexpr uint64_t kMyself = 1ULL << 63;  // the test, in the mixer: nobody's Steam ID
constexpr int kTailMs = 150;              // after the key is let go: the end of the word
constexpr int kOutMs = 25;                // so much is given to Windows ahead: two and a half of its 10 ms steps

// By hand: not every compiler's libraries have them
constexpr GUID kEnumerator = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
constexpr GUID kIEnumerator = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
constexpr GUID kIClient = {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
constexpr GUID kIRender = {0xF294ACFC, 0x3146, 0x4483, {0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2}};
constexpr GUID kICapture = {0xC8ADBD64, 0xE71E, 0x48A0, {0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17}};
constexpr PROPERTYKEY kFriendlyName = {{0xA45C254E, 0xDF1C, 0x4EFD, {0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0}}, 14};
constexpr DWORD kStreamFlags = 0x00040000 /* events */ | 0x80000000 /* Windows changes the rate */ | 0x08000000 /* ... well */;

template <class T>
void drop(T*& p) { if (p) p->Release(); p = nullptr; }

struct Com {  // for the thread it is made in
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ~Com() { if (SUCCEEDED(hr)) CoUninitialize(); }
};

IMMDeviceEnumerator* enumerator() {
    IMMDeviceEnumerator* e = nullptr;
    return SUCCEEDED(CoCreateInstance(kEnumerator, nullptr, CLSCTX_ALL, kIEnumerator, reinterpret_cast<void**>(&e))) ? e : nullptr;
}
std::wstring name_of(IMMDevice* d) {
    IPropertyStore* p = nullptr;
    std::wstring n;
    if (FAILED(d->OpenPropertyStore(STGM_READ, &p))) return n;
    PROPVARIANT v;
    PropVariantInit(&v);
    if (SUCCEEDED(p->GetValue(kFriendlyName, &v)) && v.vt == VT_LPWSTR && v.pwszVal) n = v.pwszVal;
    PropVariantClear(&v);
    p->Release();
    return n;
}
template <class F>
void each_microphone(IMMDeviceEnumerator* e, F&& f) {  // f: true = enough
    IMMDeviceCollection* all = nullptr;
    if (!e || FAILED(e->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &all))) return;
    UINT n = 0;
    all->GetCount(&n);
    bool done = false;
    for (UINT i = 0; i < n && !done; ++i) {
        IMMDevice* d = nullptr;
        if (FAILED(all->Item(i, &d))) continue;
        done = f(d, name_of(d));
        d->Release();
    }
    all->Release();
}
std::wstring id_of(IMMDevice* d) {
    LPWSTR s = nullptr;
    std::wstring o;
    if (d && SUCCEEDED(d->GetId(&s)) && s) o = s, CoTaskMemFree(s);
    return o;
}
int64_t now_100ns() {
    static const int64_t f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return static_cast<int64_t>(q.QuadPart); }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return c.QuadPart / f * 10000000 + c.QuadPart % f * 10000000 / f;
}

class Stream {  // one end: opened shared, so the game and everything else goes on sounding
public:
    explicit Stream(bool mic) : mic_(mic) { ready = CreateEventW(nullptr, FALSE, FALSE, nullptr); }
    ~Stream() { close(); CloseHandle(ready); }
    Stream(const Stream&) = delete;
    Stream& operator=(const Stream&) = delete;
    HANDLE ready;
    bool is_open() const { return client_ != nullptr; }
    HRESULT open(const std::wstring& wanted) {
        close();
        IMMDeviceEnumerator* e = enumerator();
        IMMDevice* d = nullptr;
        if (!e) return E_FAIL;
        if (!wanted.empty()) each_microphone(e, [&](IMMDevice* x, const std::wstring& n) { if (n == wanted) d = x, d->AddRef(); return d != nullptr; });
        HRESULT hr = d ? S_OK : e->GetDefaultAudioEndpoint(mic_ ? eCapture : eRender, eConsole, &d);
        e->Release();
        if (FAILED(hr)) return hr;
        device_ = id_of(d);
        hr = d->Activate(kIClient, CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client_));
        d->Release();
        WAVEFORMATEX f{};
        f.wFormatTag = WAVE_FORMAT_PCM;
        f.nChannels = mic_ ? 1 : 2;
        f.nSamplesPerSec = kVoiceRate;
        f.wBitsPerSample = 16;
        f.nBlockAlign = static_cast<WORD>(f.nChannels * 2);
        f.nAvgBytesPerSec = kVoiceRate * f.nBlockAlign;
        if (SUCCEEDED(hr)) hr = client_->Initialize(AUDCLNT_SHAREMODE_SHARED, kStreamFlags, 1000000 /* room for 0.1 s; how much is in it is ours */, 0, &f, nullptr);
        if (SUCCEEDED(hr)) hr = client_->SetEventHandle(ready);
        if (SUCCEEDED(hr)) hr = client_->GetBufferSize(&room_);
        if (SUCCEEDED(hr)) hr = mic_ ? client_->GetService(kICapture, reinterpret_cast<void**>(&in_)) : client_->GetService(kIRender, reinterpret_cast<void**>(&out_));
        REFERENCE_TIME t = 0;
        if (SUCCEEDED(hr) && SUCCEEDED(client_->GetStreamLatency(&t))) own_ms = static_cast<int>(t / 10000);
        if (SUCCEEDED(hr)) hr = client_->Start();
        if (FAILED(hr)) close();
        return hr;
    }
    void close() {
        if (client_) client_->Stop();
        drop(in_), drop(out_), drop(client_);
    }
    // the loudspeaker. false: the device is gone (headphones pulled out)
    template <class Fill>
    bool feed(Fill&& fill) {
        UINT32 full = 0;
        if (FAILED(client_->GetCurrentPadding(&full))) return false;
        const UINT32 want = std::min<UINT32>(room_, kVoiceRate * kOutMs / 1000);
        waiting_ms = static_cast<int>(std::max(full, want) * 1000 / kVoiceRate);
        if (full >= want) return true;
        BYTE* p = nullptr;
        if (FAILED(out_->GetBuffer(want - full, &p))) return false;
        fill(reinterpret_cast<int16_t*>(p), static_cast<size_t>(want - full));
        return SUCCEEDED(out_->ReleaseBuffer(want - full, 0));
    }
    // the microphone: what came since the last time, added to pcm. at: when the last of it was spoken
    bool take(std::vector<int16_t>& pcm, int64_t& at) {
        for (UINT32 next = 0;;) {
            if (FAILED(in_->GetNextPacketSize(&next))) return false;
            if (next == 0) return true;
            BYTE* p = nullptr;
            UINT32 n = 0;
            DWORD flags = 0;
            UINT64 clock = 0;
            if (FAILED(in_->GetBuffer(&p, &n, &flags, nullptr, &clock))) return false;
            const auto* s = reinterpret_cast<const int16_t*>(p);
            if (flags & AUDCLNT_BUFFERFLAGS_SILENT) pcm.insert(pcm.end(), n, 0);
            else pcm.insert(pcm.end(), s, s + n);
            if (!(flags & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR)) at = static_cast<int64_t>(clock) + static_cast<int64_t>(n) * 10000000 / kVoiceRate;
            in_->ReleaseBuffer(n);
        }
    }
    bool another_default() const {  // headphones plugged in: Windows now uses these
        IMMDeviceEnumerator* e = enumerator();
        IMMDevice* d = nullptr;
        bool other = false;
        if (e && SUCCEEDED(e->GetDefaultAudioEndpoint(mic_ ? eCapture : eRender, eConsole, &d))) other = id_of(d) != device_, d->Release();
        if (e) e->Release();
        return other;
    }
    int own_ms = 0, waiting_ms = 0;

private:
    bool mic_;
    IAudioClient* client_ = nullptr;
    IAudioRenderClient* out_ = nullptr;
    IAudioCaptureClient* in_ = nullptr;
    UINT32 room_ = 0;
    std::wstring device_;
};

std::string why_no_microphone(HRESULT hr) {
    if (hr == E_ACCESSDENIED) return "Windows does not allow it (Settings, Privacy, Microphone: let desktop apps use it)";
    if (hr == HRESULT_FROM_WIN32(ERROR_NOT_FOUND)) return "Windows knows of none";
    if (hr == static_cast<HRESULT>(0x8889000A)) return "another program keeps it for itself";
    char b[40];
    snprintf(b, sizeof(b), "Windows says 0x%08lX", static_cast<unsigned long>(hr));
    return b;
}

void first_in_line() {  // the game keeps the processor busy: a late loudspeaker crackles. What Windows has for sound programs
    if (const HMODULE m = LoadLibraryW(L"avrt.dll")) {
        DWORD n = 0;
        using Set = HANDLE(WINAPI*)(LPCWSTR, LPDWORD);
        if (const auto f = reinterpret_cast<Set>(reinterpret_cast<void*>(GetProcAddress(m, "AvSetMmThreadCharacteristicsW")))) if (f(L"Pro Audio", &n)) return;
    }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
}

bool game_in_front() {  // the key only counts in RE7 or in the launcher, not while you write to somebody else
    DWORD pid = 0;
    const HWND w = GetForegroundWindow();
    if (!w || !GetWindowThreadProcessId(w, &pid)) return false;
    if (pid == GetCurrentProcessId()) return true;
    const HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return false;
    wchar_t path[MAX_PATH * 2] = L"";
    DWORD n = MAX_PATH * 2;
    const bool ok = QueryFullProcessImageNameW(p, 0, path, &n) != 0;
    CloseHandle(p);
    const wchar_t* slash = ok ? std::wcsrchr(path, L'\\') : nullptr;
    return slash && _wcsicmp(slash + 1, L"re7.exe") == 0;
}

}  // namespace

std::vector<std::wstring> voice_microphones() {
    std::vector<std::wstring> out;
    std::thread([&] {  // (the window's own thread has another kind of COM)
        Com com;
        IMMDeviceEnumerator* e = enumerator();
        each_microphone(e, [&](IMMDevice*, const std::wstring& n) { if (!n.empty()) out.push_back(n); return false; });
        if (e) e->Release();
    }).join();
    return out;
}

void VoiceChat::start(Engine* engine, const std::filesystem::path& data_dir) {
    stop();
    engine_ = engine;
    dir_ = data_dir;
    stop_ = false;
    running_ = true;
    thread_ = std::thread([this] { run(); });
}

void VoiceChat::stop() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
    running_ = false;
    std::lock_guard<std::mutex> g(mu_);
    state_ = State{};
}

void VoiceChat::run() {
    using namespace std::chrono;
    Com com;
    first_in_line();
    const auto t0 = steady_clock::now();
    const auto now_ms = [&] { return duration_cast<milliseconds>(steady_clock::now() - t0).count(); };
    VoiceMixer mixer;
    VoiceGate gate;
    VoiceSteps steps;
    Stream mic(true), speaker(false);
    std::string mic_problem, out_problem, sign_last;
    std::wstring mic_name;
    std::vector<int16_t> spoken, before;  // not yet a whole piece; the piece before the gate opened
    int64_t mic_try = -100000, tail_until = -1, out_try = -100000, mine_until = -1, front_at = -1000, state_at = -100000, look_at = 0, spoken_at = 0;
    uint64_t sign_seq = 0;
    bool front = false, sending = false;
    float own = 0;
    std::map<uint64_t, std::pair<int64_t, bool>> others;  // when their launcher last said so, and whether their microphone is off
    if (engine_) engine_->voice_listen(true);
    while (!stop_) {
        const HANDLE wait[2] = {speaker.ready, mic.ready};
        WaitForMultipleObjects(2, wait, FALSE, 10);
        const int64_t now = now_ms();
        VoiceSettings set;
        std::map<uint64_t, int> volumes;
        { std::lock_guard<std::mutex> g(mu_); set = set_; volumes = own_; }
        const int test = test_;
        Engine::VoiceRoom room;
        if (engine_) room = engine_->voice_room();

        // the microphone: only while it is wanted, so Windows' own sign for it tells the truth
        if (now - front_at >= 100) front = game_in_front(), front_at = now;
        const bool someone = !room.others.empty();
        const bool key = (GetAsyncKeyState(set.key) & 0x8000) != 0 && front;
        const bool talk = set.on && someone && !muted_;
        // with the key the microphone stays ready for a while after a word: opening it takes Windows a moment, and the next word would lose its beginning
        if (talk && !set.open_mic && key) tail_until = now + 10000;
        const bool want = test || (talk && (set.open_mic || now < tail_until));
        if (mic.is_open() && (!want || mic_name != set.mic)) mic.close(), spoken.clear(), before.clear();
        if (!want) mic_problem.clear();
        if (want && !mic.is_open() && now - mic_try >= 2000) {
            mic_name = set.mic;
            const HRESULT hr = mic.open(mic_name);
            mic_problem = SUCCEEDED(hr) ? std::string() : why_no_microphone(hr);
            if (FAILED(hr)) mic_try = now;
        }
        if (mic.is_open() && !mic.take(spoken, spoken_at)) mic.close(), mic_try = now - 1500;
        if (key) mine_until = now + kTailMs;
        if (test && !spoken.empty()) {  // (13.209) as it comes: nothing is sent, so nothing has to fill a whole piece or wait for a late line
            mixer.set_least(kMyself, 10);
            mixer.push(kMyself, spoken.data(), spoken.size());
            spoken.clear();
            const float ms = static_cast<float>(now_100ns() - spoken_at) / 10000.0f + static_cast<float>(mixer.waiting(kMyself) * 1000 / kVoiceRate + static_cast<size_t>(speaker.waiting_ms + speaker.own_ms));
            own += (ms - own) * (own == 0 ? 1.0f : 0.05f);
        }
        while (spoken.size() >= kVoiceFrame) {
            const std::vector<int16_t> piece(spoken.begin(), spoken.begin() + static_cast<std::ptrdiff_t>(kVoiceFrame));
            spoken.erase(spoken.begin(), spoken.begin() + static_cast<std::ptrdiff_t>(kVoiceFrame));
            const bool voice = gate.open(piece.data(), piece.size());
            const bool go = engine_ && talk && (set.open_mic ? voice : now < mine_until);
            if (go) {
                if (!sending && set.open_mic && !before.empty()) engine_->send_voice(voice_pack(steps, before.data()));
                engine_->send_voice(voice_pack(steps, piece.data()));
            }
            sending = go;
            before = piece;
        }
        if (!test) own = 0;
        if (!mic.is_open()) sending = false;
        if (engine_ && set.on && now - state_at >= 1000) state_at = now, engine_->send_voice({kVoiceState, static_cast<uint8_t>(muted_ ? 1 : 0)});

        // the others
        if (engine_) for (auto& v : engine_->drain_voice()) {
            if (!set.on || v.sound.empty() || !mixer.fresh(v.who, v.seq, now)) continue;
            auto& o = others[v.who];
            o.first = now;
            std::vector<int16_t> pcm;
            if (v.sound[0] == kVoiceState && v.sound.size() >= 2) {
                o.second = (v.sound[1] & 1) != 0;
            } else if (voice_unpack(v.sound, pcm)) {
                o.second = false;
                mixer.push(v.who, pcm.data(), pcm.size());
            }
        }
        mixer.set_volume(static_cast<float>(set.volume) / 100.0f);
        const auto& reach = voice_reaches();
        const float far_m = reach[static_cast<size_t>(std::max(0, std::min(static_cast<int>(reach.size()) - 1, set.reach)))].far_m;
        for (const auto& o : room.others) mixer.set_ear(o.id, voice_ear(room.me, o.at, far_m, set.way));
        for (const auto& kv : volumes) mixer.set_volume_of(kv.first, static_cast<float>(kv.second) / 100.0f);
        if (test) {
            VoicePlace here, there;
            here.known = there.known = true;
            const float a = static_cast<float>(now % 8000) / 8000.0f * 6.2832f;  // once around in 8 s: in front, right, behind, left
            there.x = 2 * std::sin(a), there.z = -2 * std::cos(a);
            mixer.set_ear(kMyself, test == kCircle ? voice_ear(here, there, 0, set.way) : VoiceEar{});
        }

        if (now - look_at >= 2000) {
            look_at = now;
            if (speaker.is_open() && speaker.another_default()) speaker.close(), out_try = -100000;
            if (mic.is_open() && mic_name.empty() && mic.another_default()) mic.close(), mic_try = -100000;
        }
        if (!speaker.is_open() && now - out_try >= 1000) {
            out_try = now;
            out_problem = SUCCEEDED(speaker.open({})) ? "" : "Windows gave no loudspeaker";
        }
        if (speaker.is_open() && !speaker.feed([&](int16_t* p, size_t n) { mixer.pull(p, n); })) speaker.close();

        // who is talking: for the page and the lobby, and for the game's own small sign
        State st;
        st.running = true;
        st.recording = mic.is_open();
        st.me = sending && (set.open_mic || key);
        st.problem = !mic_problem.empty() ? "Microphone: " + mic_problem : out_problem;
        st.own_ms = static_cast<int>(own);
        st.out_ms = speaker.is_open() ? speaker.waiting_ms + speaker.own_ms : 0;
        std::vector<std::string> names;
        for (const auto& o : room.others) {
            const bool t = mixer.talking(o.id);
            st.talking[o.id] = t;
            const auto w = others.find(o.id);
            if (w != others.end() && now - w->second.first < 6000) st.muted[o.id] = w->second.second;
            if (t && mixer.volume_of(o.id) > 0) names.push_back(o.name);
        }
        { std::lock_guard<std::mutex> g(mu_); state_ = st; }
        if (!dir_.empty()) {
            const std::string what = voice_sign_json(0, st.me, names);
            if (what != sign_last) {
                sign_last = what;
                const auto tmp = dir_ / "re7mp_voice.tmp";
                { std::ofstream f(tmp, std::ios::binary | std::ios::trunc); f << voice_sign_json(++sign_seq, st.me, names); }
                std::error_code ec;
                std::filesystem::rename(tmp, dir_ / "re7mp_voice.json", ec);
                if (ec) sign_last.clear();  // (the game is reading it: again in a moment)
            }
        }
    }
    if (engine_) engine_->voice_listen(false);
    mic.close(), speaker.close();
    std::error_code ec;
    if (!dir_.empty()) std::filesystem::remove(dir_ / "re7mp_voice.json", ec);
}

}  // namespace re7mp
