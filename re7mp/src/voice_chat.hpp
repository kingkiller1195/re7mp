// (13.207, 2 Jan 2027, the owner: "What about adding proximity voice chat to the game?") PROXIMITY VOICE CHAT, the part without Windows in it: what goes over the
// wire, how loud and from which side somebody is heard, and the mixer. Tests: tests/voice_tests.hpp.
//   microphone -> Steam packs it (steam_dyn_win.cpp) -> VoicePacket -> the other launcher -> Steam unpacks it -> VoiceMixer -> the loudspeaker (voice_win.cpp)
// A voice packet is never repeated and never waits in front of the game's own messages (ITransport::send_fast). An older launcher does not know the packet and
// leaves it alone. In a lobby the host passes a voice on to the others, as it does with the poses.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <vector>

#include "packet.hpp"

namespace re7mp {

constexpr int kVoiceRate = 24000;             // samples a second, one channel in, two out
constexpr size_t kMaxVoiceBytes = 8192;       // one piece as Steam packs it (usually well under 1 KB)
constexpr int kVoiceStartMs = 60;             // so much is collected before somebody is heard: late packets do not tear the voice
constexpr int kVoiceMostMs = 400;             // more than this is waiting: the oldest is thrown away, or they would be heard later and later
constexpr int kVoiceKeepMs = 120;             // ... down to this

// ---- the wire: header, whose voice (0 = the sender's own; the host fills it in when it passes one on), a counter, the packed sound
#pragma pack(push, 1)
struct VoiceFixed {
    Header h;
    uint64_t who;
    uint16_t seq;
    uint16_t len;
};
#pragma pack(pop)

inline std::vector<uint8_t> encode_voice(uint32_t session, uint64_t who, uint16_t seq, const uint8_t* data, size_t len) {
    std::vector<uint8_t> out;
    if (len == 0 || len > kMaxVoiceBytes) return out;
    VoiceFixed f{};
    f.h = make_header(PacketType::Voice, session);
    f.who = who;
    f.seq = seq;
    f.len = static_cast<uint16_t>(len);
    out.resize(sizeof(f) + len);
    std::memcpy(out.data(), &f, sizeof(f));
    std::memcpy(out.data() + sizeof(f), data, len);
    return out;
}
inline bool decode_voice(const void* data, size_t len, uint64_t& who, uint16_t& seq, std::vector<uint8_t>& sound) {
    VoiceFixed f;
    if (len < sizeof(f) || peek_type(data, len) != static_cast<int>(PacketType::Voice)) return false;
    std::memcpy(&f, data, sizeof(f));
    if (f.len == 0 || f.len > kMaxVoiceBytes || len != sizeof(f) + f.len) return false;
    who = f.who;
    seq = f.seq;
    const auto* p = static_cast<const uint8_t*>(data) + sizeof(f);
    sound.assign(p, p + f.len);
    return true;
}

// ---- where somebody is. known = false: in a menu, loading, or the game is not running
struct VoicePlace {
    bool known = false;
    float x = 0, y = 0, z = 0;
    float qx = 0, qy = 0, qz = 0, qw = 1;  // only used for the listener
};
struct VoiceEar {
    float left = 1, right = 1;
};
// How far a voice carries. far_m <= 0: everywhere the same. Full up to kVoiceNearM, then less and less, silent at far_m. Without both places nobody can say how far
// it is (one is in a menu): the plain voice, as on the phone.
constexpr float kVoiceNearM = 2.5f;
inline VoiceEar voice_ear(const VoicePlace& me, const VoicePlace& them, float far_m) {
    VoiceEar e;
    if (!me.known || !them.known) return e;
    const float dx = them.x - me.x, dy = them.y - me.y, dz = them.z - me.z;
    const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
    float g = 1;
    if (far_m > 0) {
        if (d >= far_m) return {0, 0};
        if (d > kVoiceNearM) {
            const float t = 1 - (d - kVoiceNearM) / std::max(0.1f, far_m - kVoiceNearM);
            g = t * t;
        }
    }
    // which side: the camera's own right, turned by where I look. Close by it hardly matters (a head is not a point), and never is one ear quite deaf
    const float rx = 1 - 2 * (me.qy * me.qy + me.qz * me.qz);
    const float ry = 2 * (me.qx * me.qy + me.qw * me.qz);
    const float rz = 2 * (me.qx * me.qz - me.qw * me.qy);
    float side = d > 0.05f ? (dx * rx + dy * ry + dz * rz) / d : 0;
    side = std::max(-1.0f, std::min(1.0f, side)) * std::min(1.0f, d / kVoiceNearM) * 0.8f;
    e.left = g * std::min(1.0f, 1 - side);
    e.right = g * std::min(1.0f, 1 + side);
    return e;
}

// ---- the mixer: one queue for each speaker. Filled as the packets come, emptied by the loudspeaker in even steps
class VoiceMixer {
public:
    void set_volume(float v) { volume_ = std::max(0.0f, std::min(4.0f, v)); }
    void set_volume_of(uint64_t who, float v) { own_[who] = std::max(0.0f, std::min(4.0f, v)); }  // 0 = muted
    float volume_of(uint64_t who) const {
        const auto i = own_.find(who);
        return i == own_.end() ? 1.0f : i->second;
    }
    // true: newer than the last one of this speaker. A packet that was overtaken is thrown away (it would be heard in the wrong place); after a pause any number is right
    bool fresh(uint64_t who, uint16_t seq, int64_t now_ms) {
        auto& s = from_[who];
        const bool ok = !s.had || now_ms - s.heard_ms > 2000 || static_cast<int16_t>(seq - s.seq) > 0;
        if (ok) s.seq = seq, s.had = true, s.heard_ms = now_ms;
        return ok;
    }
    void push(uint64_t who, const int16_t* pcm, size_t n) {
        auto& s = from_[who];
        s.wait.insert(s.wait.end(), pcm, pcm + n);
        if (s.wait.size() > ms(kVoiceMostMs)) s.wait.erase(s.wait.begin(), s.wait.end() - static_cast<std::ptrdiff_t>(ms(kVoiceKeepMs)));
    }
    void set_ear(uint64_t who, VoiceEar e) { from_[who].want = e; }
    // n frames, left and right in turn
    void pull(int16_t* out, size_t n) {
        std::vector<float> sum(n * 2, 0.0f);
        for (auto& kv : from_) {
            Speaker& s = kv.second;
            s.loud *= 0.8f;
            if (!s.playing && s.wait.size() >= ms(kVoiceStartMs)) s.playing = true;
            if (!s.playing && !s.wait.empty() && ++s.idle * n >= ms(kVoiceStartMs) * 2) s.playing = true;  // the short end of a sentence: nothing more comes
            if (!s.playing) continue;
            s.idle = 0;
            const float v = volume_ * volume_of(kv.first);
            const float l1 = s.want.left * v, r1 = s.want.right * v;
            const size_t have = std::min(n, s.wait.size());
            float peak = 0;
            for (size_t i = 0; i < have; ++i) {
                s.left += (l1 - s.left) * 0.004f;  // (about 10 ms: a turn of the head or a step does not click)
                s.right += (r1 - s.right) * 0.004f;
                const float x = static_cast<float>(s.wait[i]);
                peak = std::max(peak, std::fabs(x));
                sum[i * 2] += x * s.left;
                sum[i * 2 + 1] += x * s.right;
            }
            s.wait.erase(s.wait.begin(), s.wait.begin() + static_cast<std::ptrdiff_t>(have));
            s.loud = std::max(s.loud, peak / 32768.0f);
            if (s.wait.empty()) s.playing = false;
        }
        for (size_t i = 0; i < n * 2; ++i) {  // two loud voices at once bend instead of cracking
            float x = sum[i] / 32768.0f;
            if (x > 0.8f) x = 0.8f + 0.2f * std::tanh((x - 0.8f) / 0.2f);
            else if (x < -0.8f) x = -0.8f + 0.2f * std::tanh((x + 0.8f) / 0.2f);
            out[i] = static_cast<int16_t>(x * 32767.0f);
        }
    }
    bool talking(uint64_t who) const {
        const auto i = from_.find(who);
        return i != from_.end() && i->second.loud > 0.01f;
    }
    size_t waiting(uint64_t who) const {
        const auto i = from_.find(who);
        return i == from_.end() ? 0 : i->second.wait.size();
    }
    void forget(uint64_t who) { from_.erase(who); }
    void clear() { from_.clear(); }

private:
    static constexpr size_t ms(int m) { return static_cast<size_t>(kVoiceRate) * static_cast<size_t>(m) / 1000; }
    struct Speaker {
        std::deque<int16_t> wait;
        VoiceEar want;
        float left = 0, right = 0, loud = 0;
        bool playing = false, had = false;
        uint16_t seq = 0;
        size_t idle = 0;
        int64_t heard_ms = 0;
    };
    std::map<uint64_t, Speaker> from_;
    std::map<uint64_t, float> own_;
    float volume_ = 1;
};

// ---- what the launcher remembers, and its lists on the page
struct VoiceSettings {
    bool on = false;          // off until the player switches it on: no microphone is opened before that
    bool open_mic = false;    // false: only while the key is held
    int key = 0x54;           // T
    int reach = 1;            // kVoiceReach
    int volume = 100;         // percent
};
struct VoiceKey { int vk; const wchar_t* name; };
inline const std::vector<VoiceKey>& voice_keys() {
    static const std::vector<VoiceKey> k = {{0x54, L"T"}, {0x56, L"V"}, {0x42, L"B"}, {0x47, L"G"}, {0x58, L"X"}, {0x5A, L"Z"}, {0x14, L"Caps Lock"}, {0x12, L"Alt"}, {0x05, L"Mouse button 4"}, {0x06, L"Mouse button 5"}};
    return k;
}
struct VoiceReach { float far_m; const wchar_t* name; };
inline const std::vector<VoiceReach>& voice_reaches() {
    static const std::vector<VoiceReach> r = {{12, L"Short (12 m)"}, {25, L"Normal (25 m)"}, {50, L"Far (50 m)"}, {0, L"Everywhere the same"}};
    return r;
}

// For the script (re7mp_voice.json): who is talking, drawn small in the game
inline std::string voice_sign_json(uint64_t seq, bool me, const std::vector<std::string>& names) {
    std::string s = "{\"seq\":" + std::to_string(seq) + ",\"me\":" + (me ? "true" : "false") + ",\"who\":[";
    for (size_t i = 0; i < names.size(); ++i) {
        s += i ? ",\"" : "\"";
        for (const char c : names[i]) {
            if (c == '"' || c == '\\') s += '\\';
            if (static_cast<unsigned char>(c) >= 0x20) s += c;
        }
        s += '"';
    }
    return s + "]}";
}

}  // namespace re7mp
