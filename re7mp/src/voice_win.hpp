// (13.207) PROXIMITY VOICE CHAT on Windows: the microphone and the loudspeaker (WASAPI, 10 ms at a time) and the key. One thread of its own, so neither
// the window nor the link waits for it. The rules are in voice_chat.hpp.
#pragma once
#include <atomic>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "voice_chat.hpp"

namespace re7mp {

class Engine;

class VoiceChat {
public:
    struct State {
        bool running = false, recording = false, me = false;  // me: I am heard right now
        std::string problem;                                  // in plain words, "" = none
        std::map<uint64_t, bool> talking;
        std::map<uint64_t, bool> muted;                       // everyone who has voice chat on; true = their microphone is switched off
        int own_ms = 0, out_ms = 0;                           // the test: from my mouth to my ear; only the loudspeaker's part
    };
    enum Test { kOff = 0, kHear = 1, kCircle = 2 };           // hear yourself; ... walking around you
    ~VoiceChat() { stop(); }
    // engine: nullptr for the test without a session
    void start(Engine* engine, const std::filesystem::path& data_dir);
    void stop();
    bool running() const { return running_; }
    void set(const VoiceSettings& s) { std::lock_guard<std::mutex> g(mu_); set_ = s; }
    void set_volume_of(uint64_t who, int percent) { std::lock_guard<std::mutex> g(mu_); own_[who] = percent; }
    void set_test(int t) { test_ = t; }        // nothing is sent while it is on
    bool test() const { return test_ != kOff; }
    void set_muted(bool on) { muted_ = on; }   // my own microphone, from the lobby
    bool muted() const { return muted_; }
    State state() const { std::lock_guard<std::mutex> g(mu_); return state_; }

private:
    void run();
    Engine* engine_ = nullptr;
    std::filesystem::path dir_;
    std::thread thread_;
    std::atomic<bool> stop_{false}, running_{false}, muted_{false};
    std::atomic<int> test_{kOff};
    mutable std::mutex mu_;
    VoiceSettings set_;
    std::map<uint64_t, int> own_;
    State state_;
};

std::vector<std::wstring> voice_microphones();  // the names, as Windows shows them

}  // namespace re7mp
