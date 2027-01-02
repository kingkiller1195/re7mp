// (13.207) PROXIMITY VOICE CHAT on Windows: the microphone (Steam records and packs it), the loudspeaker (waveOut) and the key. One thread of its own, so neither
// the window nor the link waits for it. The rules are in voice_chat.hpp.
#pragma once
#include <atomic>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "steam_api.hpp"
#include "voice_chat.hpp"

namespace re7mp {

class Engine;

class VoiceChat {
public:
    struct State {
        bool running = false, recording = false, me = false;  // me: I am heard right now
        std::string problem;                                  // in plain words, "" = none
        std::map<uint64_t, bool> talking;
    };
    ~VoiceChat() { stop(); }
    // engine: nullptr for "Hear yourself" without a session. steam: opens Steam when the launcher has not yet (the same maker the link uses)
    void start(Engine* engine, std::function<std::unique_ptr<ISteamApi>()> steam, const std::filesystem::path& data_dir);
    void stop();
    bool running() const { return running_; }
    void set(const VoiceSettings& s) { std::lock_guard<std::mutex> g(mu_); set_ = s; }
    void set_volume_of(uint64_t who, int percent) { std::lock_guard<std::mutex> g(mu_); own_[who] = percent; }
    void set_test(bool on) { test_ = on; }  // hear yourself: nothing is sent while it is on
    bool test() const { return test_; }
    State state() const { std::lock_guard<std::mutex> g(mu_); return state_; }

private:
    void run();
    Engine* engine_ = nullptr;
    std::function<std::unique_ptr<ISteamApi>()> make_steam_;
    std::filesystem::path dir_;
    std::thread thread_;
    std::atomic<bool> stop_{false}, running_{false}, test_{false};
    mutable std::mutex mu_;
    VoiceSettings set_;
    std::map<uint64_t, int> own_;
    State state_;
};

}  // namespace re7mp
