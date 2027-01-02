// (13.207) see voice_win.hpp
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

#include "voice_win.hpp"

#include <chrono>
#include <cwchar>
#include <fstream>

#include "engine.hpp"
#include "steam_dyn.hpp"

namespace re7mp {
namespace {

constexpr int kBuffers = 6, kFrames = kVoiceRate / 50;  // 6 x 20 ms
constexpr uint64_t kMyself = 1ULL << 63;                // "Hear yourself" in the mixer: nobody's Steam ID
constexpr int kTailMs = 400;                            // after the key is let go Steam still has the end of the word

class Speaker {  // the loudspeaker. Windows mixes it with the game by itself
public:
    ~Speaker() { close(); }
    bool open() {
        if (out_) return true;
        WAVEFORMATEX f{};
        f.wFormatTag = WAVE_FORMAT_PCM;
        f.nChannels = 2;
        f.nSamplesPerSec = kVoiceRate;
        f.wBitsPerSample = 16;
        f.nBlockAlign = 4;
        f.nAvgBytesPerSec = kVoiceRate * 4;
        if (waveOutOpen(&out_, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { out_ = nullptr; return false; }
        for (auto& b : buf_) {
            b.pcm.assign(kFrames * 2, 0);
            b.h = WAVEHDR{};
            b.h.lpData = reinterpret_cast<LPSTR>(b.pcm.data());
            b.h.dwBufferLength = static_cast<DWORD>(b.pcm.size() * 2);
            waveOutPrepareHeader(out_, &b.h, sizeof(b.h));
            b.h.dwFlags |= WHDR_DONE;
        }
        return true;
    }
    template <class Fill>
    bool feed(Fill&& fill) {  // false: the device is gone (headphones pulled out): opened again by the caller
        for (auto& b : buf_) {
            if (!(b.h.dwFlags & WHDR_DONE)) continue;
            fill(b.pcm.data());
            b.h.dwFlags &= ~static_cast<DWORD>(WHDR_DONE);
            if (waveOutWrite(out_, &b.h, sizeof(b.h)) != MMSYSERR_NOERROR) return false;
        }
        return true;
    }
    void close() {
        if (!out_) return;
        waveOutReset(out_);
        for (auto& b : buf_) waveOutUnprepareHeader(out_, &b.h, sizeof(b.h));
        waveOutClose(out_);
        out_ = nullptr;
    }

private:
    struct Buf { WAVEHDR h{}; std::vector<int16_t> pcm; };
    HWAVEOUT out_ = nullptr;
    Buf buf_[kBuffers];
};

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

void VoiceChat::start(Engine* engine, std::function<std::unique_ptr<ISteamApi>()> steam, const std::filesystem::path& data_dir) {
    stop();
    engine_ = engine;
    make_steam_ = std::move(steam);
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
    const auto t0 = steady_clock::now();
    const auto now_ms = [&] { return duration_cast<milliseconds>(steady_clock::now() - t0).count(); };
    std::unique_ptr<ISteamApi> steam;
    VoiceMixer mixer;
    Speaker speaker;
    std::string mic_problem, out_problem, sign_last;
    bool recording = false;
    int64_t steam_try = -100000, tail_until = -1, out_try = -100000, mine_until = -1, front_at = -1000;
    uint64_t sign_seq = 0;
    bool front = false;
    if (engine_) engine_->voice_listen(true);
    while (!stop_) {
        const int64_t now = now_ms();
        VoiceSettings set;
        std::map<uint64_t, int> own;
        { std::lock_guard<std::mutex> g(mu_); set = set_; own = own_; }
        const bool test = test_;
        Engine::VoiceRoom room;
        if (engine_) room = engine_->voice_room();

        // the microphone: only while it is wanted, so Windows' own sign for it tells the truth
        if (now - front_at >= 100) front = game_in_front(), front_at = now;
        const bool someone = !room.others.empty();
        const bool key = (GetAsyncKeyState(set.key) & 0x8000) != 0 && front;
        const bool want = test || (set.on && someone && (set.open_mic || key));
        if (want && !recording && now - steam_try >= 2000) {
            std::string err;
            if (!steam_voice_ready() && make_steam_) {
                steam = make_steam_();
                if (steam && !steam->init(err)) steam.reset();
            }
            recording = steam_voice_record(true, err);
            mic_problem = recording ? std::string() : (err.empty() ? std::string("Steam is not reachable") : err);
            if (!recording) steam_try = now;
        }
        if (want) tail_until = now + kTailMs;
        if (!want && recording && now > tail_until) {
            std::string err;
            steam_voice_record(false, err);
            recording = false;
        }
        if (recording) {
            std::vector<uint8_t> piece;
            while (steam_voice_read(piece)) {
                mine_until = now + 250;
                if (test) {
                    std::vector<int16_t> pcm;
                    if (steam_voice_unpack(piece, kVoiceRate, pcm)) mixer.push(kMyself, pcm.data(), pcm.size());
                } else if (engine_) {
                    engine_->send_voice(std::move(piece));
                }
                piece.clear();
            }
        }

        // the others
        if (engine_) for (auto& v : engine_->drain_voice()) {
            if (!set.on || !mixer.fresh(v.who, v.seq, now)) continue;
            std::vector<int16_t> pcm;
            if (steam_voice_ready() || make_steam_) {
                if (!steam_voice_ready()) { std::string err; steam = make_steam_(); if (steam && !steam->init(err)) steam.reset(); }
                if (steam_voice_unpack(v.sound, kVoiceRate, pcm)) mixer.push(v.who, pcm.data(), pcm.size());
            }
        }
        mixer.set_volume(static_cast<float>(set.volume) / 100.0f);
        const auto& reach = voice_reaches();
        const float far_m = reach[static_cast<size_t>(std::max(0, std::min(static_cast<int>(reach.size()) - 1, set.reach)))].far_m;
        for (const auto& o : room.others) mixer.set_ear(o.id, voice_ear(room.me, o.at, far_m));
        for (const auto& kv : own) mixer.set_volume_of(kv.first, static_cast<float>(kv.second) / 100.0f);

        if (speaker.open()) {
            out_problem.clear();
            if (!speaker.feed([&](int16_t* p) { mixer.pull(p, kFrames); })) speaker.close();
        } else if (now - out_try >= 2000) {
            out_try = now;
            out_problem = "Windows gave no loudspeaker";
        }

        // who is talking: for the page, and for the game's own small sign
        State st;
        st.running = true;
        st.recording = recording;
        st.me = now < mine_until && !test;
        st.problem = !mic_problem.empty() && want ? "Microphone: " + mic_problem : out_problem;
        std::vector<std::string> names;
        for (const auto& o : room.others) {
            const bool t = mixer.talking(o.id);
            st.talking[o.id] = t;
            if (t) names.push_back(o.name);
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
        std::this_thread::sleep_for(milliseconds(8));
    }
    if (recording) { std::string err; steam_voice_record(false, err); }
    if (engine_) engine_->voice_listen(false);
    speaker.close();
    std::error_code ec;
    if (!dir_.empty()) std::filesystem::remove(dir_ / "re7mp_voice.json", ec);
}

}  // namespace re7mp
