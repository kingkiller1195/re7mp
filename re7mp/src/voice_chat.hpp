// (13.207, 2 Jan 2027, the owner: "What about adding proximity voice chat to the game?") PROXIMITY VOICE CHAT, the part without Windows in it: what goes over the
// wire, how loud and from which side somebody is heard, and the mixer. Tests: tests/voice_tests.hpp.
//   microphone (voice_win.cpp, 20 ms at a time) -> voice_pack -> VoicePacket -> the other launcher -> voice_unpack -> VoiceMixer -> the loudspeaker
// (13.208, the owner: "my voice is delayed when I speak into it by about a second, we should make it directional audio supported too") Steam recorded and packed it
// in 13.207: its pieces come late and in heaps, and a heap stayed in the queue until the speaker paused. Now Windows gives the microphone directly, and the mixer
// plays a little faster whenever more waits than it needs.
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
constexpr size_t kVoiceFrame = kVoiceRate / 50;  // one piece: 20 ms
constexpr size_t kMaxVoiceBytes = 8192;
constexpr int kVoiceStartMs = 30;             // so much is collected before somebody is heard: late packets do not tear the voice
constexpr int kVoiceSpareMs = 10;             // (13.209) more than this on top of it: caught up
constexpr int kVoiceStartMostMs = 120;        // ... it grows up to this on a line that keeps being late
constexpr int kVoiceMostMs = 200;             // more than this is waiting: cut down at once
constexpr float kVoiceCatchUp = 1.08f;        // a little too much is waiting: played this much faster until it is used up (hardly heard)

// ---- one piece of sound: a letter for the kind, then IMA ADPCM (4 bits a sample: 12 KB a second). Each piece is complete in itself: a lost one harms no other.
constexpr uint8_t kVoiceSound = 1;  // kind, first sample (2), step (1), the rest
constexpr uint8_t kVoiceState = 2;  // kind, 1 = the microphone is switched off. Sent once a second: no such word for a while = no voice chat over there
struct VoiceSteps {
    static int step(int i) {
        static const int t[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
        return t[std::max(0, std::min(88, i))];
    }
    int value = 0, at = 0;
    int take(int code) {  // the decoder's step; the encoder follows the same one
        static const int go[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
        const int st = step(at);
        int d = st >> 3;
        if (code & 4) d += st;
        if (code & 2) d += st >> 1;
        if (code & 1) d += st >> 2;
        value = std::max(-32768, std::min(32767, value + ((code & 8) ? -d : d)));
        at = std::max(0, std::min(88, at + go[code & 7]));
        return value;
    }
    int code_for(int x) const {
        int d = x - value, c = 0, st = step(at);
        if (d < 0) c = 8, d = -d;
        if (d >= st) c |= 4, d -= st;
        if (d >= (st >> 1)) c |= 2, d -= st >> 1;
        if (d >= (st >> 2)) c |= 1;
        return c;
    }
};
inline std::vector<uint8_t> voice_pack(VoiceSteps& s, const int16_t* pcm) {  // kVoiceFrame samples
    std::vector<uint8_t> o = {kVoiceSound, static_cast<uint8_t>(s.value & 255), static_cast<uint8_t>((s.value >> 8) & 255), static_cast<uint8_t>(s.at)};
    for (size_t i = 0; i + 1 < kVoiceFrame; i += 2) {
        const int a = s.code_for(pcm[i]);
        s.take(a);
        const int b = s.code_for(pcm[i + 1]);
        s.take(b);
        o.push_back(static_cast<uint8_t>(a | (b << 4)));
    }
    return o;
}
inline bool voice_unpack(const std::vector<uint8_t>& p, std::vector<int16_t>& pcm) {
    pcm.clear();
    if (p.size() != 4 + kVoiceFrame / 2 || p[0] != kVoiceSound || p[3] > 88) return false;
    VoiceSteps s;
    s.value = static_cast<int16_t>(static_cast<uint16_t>(p[1] | (p[2] << 8)));
    s.at = p[3];
    for (size_t i = 4; i < p.size(); ++i) pcm.push_back(static_cast<int16_t>(s.take(p[i] & 15))), pcm.push_back(static_cast<int16_t>(s.take(p[i] >> 4)));
    return true;
}

// "Always": is this a voice, or the room? The quiet of the room is learnt; open a little longer than the word, so its end is not cut off.
class VoiceGate {
public:
    bool open(const int16_t* pcm, size_t n) {
        double e = 0;
        for (size_t i = 0; i < n; ++i) e += static_cast<double>(pcm[i]) * pcm[i];
        const float loud = static_cast<float>(std::sqrt(e / static_cast<double>(std::max<size_t>(1, n))) / 32768.0);
        room_ += (loud - room_) * (loud < room_ ? 0.2f : 0.002f);
        if (loud > std::max(0.006f, room_ * 3)) left_ = 20;  // 0.4 s
        else if (left_ > 0) --left_;
        return left_ > 0;
    }

private:
    float room_ = 0.002f;
    int left_ = 0;
};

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
    float left = 1, right = 1;            // how loud
    float late_left = 0, late_right = 0;  // seconds: the far ear hears it later
    float tone_left = 0, tone_right = 0;  // Hz: nothing higher is heard (0 = all of it): the head is in the way, or it comes from behind
};
enum class VoiceWay { Headphones = 0, Loudspeakers = 1, Plain = 2 };
// How far a voice carries. far_m <= 0: everywhere the same. Full up to kVoiceNearM, then less and less, silent at far_m. Without both places nobody can say how far
// it is (one is in a menu): the plain voice, as on the phone.
constexpr float kVoiceNearM = 2.5f;
constexpr float kVoiceOpenHz = 11000;
inline VoiceEar voice_ear(const VoicePlace& me, const VoicePlace& them, float far_m, VoiceWay way = VoiceWay::Headphones) {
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
    e.left = e.right = g;
    if (way == VoiceWay::Plain || d < 0.05f) return e;
    // Where it is, seen from my head. The pose carries the CAMERA's turn: +x is its right and -z is where it looks (CFG.FORWARD in the script; "right = (-fz, fx)")
    const float rx = 1 - 2 * (me.qy * me.qy + me.qz * me.qz), ry = 2 * (me.qx * me.qy + me.qw * me.qz), rz = 2 * (me.qx * me.qz - me.qw * me.qy);
    const float bx = 2 * (me.qx * me.qz + me.qw * me.qy), by = 2 * (me.qy * me.qz - me.qw * me.qx), bz = 1 - 2 * (me.qx * me.qx + me.qy * me.qy);
    const float close = std::min(1.0f, d / 1.0f);  // standing in each other: no side
    const float side = std::max(-1.0f, std::min(1.0f, (dx * rx + dy * ry + dz * rz) / d)) * close;
    const float back = std::max(0.0f, std::min(1.0f, (dx * bx + dy * by + dz * bz) / d)) * close;
    if (way == VoiceWay::Loudspeakers) {  // only louder on one side: late and dull are for an ear that hears nothing of the other side
        e.left = g * std::min(1.0f, 1 - side * 0.85f);
        e.right = g * std::min(1.0f, 1 + side * 0.85f);
        return e;
    }
    const float turn = std::asin(std::fabs(side)), late = 0.000255f * (turn + std::fabs(side));  // (Woodworth's head: 0.66 ms at the most)
    const float open = kVoiceOpenHz * (1 - 0.72f * back), shade = std::fabs(side);               // behind: dull in both ears
    const float far_gain = g * (1 - 0.15f * back) * (1 - 0.55f * shade), near_gain = g * (1 - 0.15f * back);
    const float far_tone = open * (1 - 0.8f * shade);
    if (side >= 0) e.left = far_gain, e.right = near_gain, e.late_left = late, e.tone_left = far_tone, e.tone_right = open;
    else e.right = far_gain, e.left = near_gain, e.late_right = late, e.tone_right = far_tone, e.tone_left = open;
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
        if (!s.playing && s.ran_dry > 0 && s.ran_dry < ms(100)) s.hold = std::min(ms(kVoiceStartMostMs), s.hold + ms(20));  // it ran out in the middle of a word: this line is late
        s.ran_dry = 0;
        s.wait.insert(s.wait.end(), pcm, pcm + n);
        if (s.wait.size() > ms(kVoiceMostMs)) {
            s.wait.erase(s.wait.begin(), s.wait.end() - static_cast<std::ptrdiff_t>(s.hold));
            s.ear[0].gain = s.ear[1].gain = 0;  // (faded in again: no click)
        }
    }
    void set_least(uint64_t who, int m) {  // (13.209, the owner on 13.208: "a little delayed but better") my own test has no line that could be late
        auto& s = from_[who];
        if (s.least != ms(m)) s.least = s.hold = ms(m);
    }
    void set_ear(uint64_t who, VoiceEar e) { from_[who].want = e; }
    // n frames, left and right in turn
    void pull(int16_t* out, size_t n) {
        std::vector<float> sum(n * 2, 0.0f);
        for (auto& kv : from_) {
            Speaker& s = kv.second;
            s.quiet += n;
            if (!s.playing && s.wait.size() >= s.hold) s.playing = true;
            if (!s.playing && !s.wait.empty() && (s.idle += n) >= s.least * 2) s.playing = true;  // the short end of a sentence: nothing more comes
            if (!s.playing) { if (s.ran_dry) s.ran_dry += n; continue; }
            s.idle = 0;
            if ((s.calm += n) > static_cast<size_t>(kVoiceRate) * 60) s.calm = 0, s.hold = s.hold > s.least + ms(10) ? s.hold - ms(10) : s.least;  // 60 s went well: less again
            const float v = volume_ * volume_of(kv.first);
            const float want[2] = {s.want.left * v, s.want.right * v}, late[2] = {s.want.late_left * kVoiceRate, s.want.late_right * kVoiceRate};
            const float tone[2] = {soft(s.want.tone_left), soft(s.want.tone_right)};
            const double speed = s.wait.size() > s.hold + ms(kVoiceSpareMs) ? kVoiceCatchUp : 1.0;
            for (size_t i = 0; i < n; ++i) {
                while (s.part >= 1 && !s.wait.empty()) s.last = s.wait.front(), s.wait.pop_front(), s.part -= 1;
                if (s.part >= 1) { s.playing = false; s.ran_dry = 1; s.last = 0; s.part = 1; break; }
                const float next = s.wait.empty() ? s.last : static_cast<float>(s.wait.front());
                const float x = s.last + (next - s.last) * static_cast<float>(s.part);
                s.part += speed;
                if (std::fabs(x) > 330) s.quiet = 0;
                s.past[s.now = (s.now + 1) % kPast] = x;
                for (int k = 0; k < 2; ++k) {
                    Ear& e = s.ear[k];
                    e.gain += (want[k] - e.gain) * 0.004f;  // (about 10 ms: a turn of the head or a step does not click)
                    e.late += (late[k] - e.late) * 0.002f;
                    e.tone += (tone[k] - e.tone) * 0.004f;
                    const size_t whole = static_cast<size_t>(e.late);
                    const float f = e.late - static_cast<float>(whole);
                    const float y = s.past[(s.now + kPast - whole) % kPast] * (1 - f) + s.past[(s.now + kPast - whole - 1) % kPast] * f;
                    e.a += (y - e.a) * e.tone;
                    e.b += (e.a - e.b) * e.tone;
                    sum[i * 2 + static_cast<size_t>(k)] += e.b * e.gain;
                }
            }
        }
        for (size_t i = 0; i < n * 2; ++i) {  // two loud voices at once bend instead of cracking
            float x = sum[i] / 32768.0f;
            if (x > 0.8f) x = 0.8f + 0.2f * std::tanh((x - 0.8f) / 0.2f);
            else if (x < -0.8f) x = -0.8f + 0.2f * std::tanh((x + 0.8f) / 0.2f);
            out[i] = static_cast<int16_t>(x * 32767.0f);
        }
    }
    bool talking(uint64_t who) const {  // (still true between two words)
        const auto i = from_.find(who);
        return i != from_.end() && i->second.quiet < ms(350);
    }
    size_t waiting(uint64_t who) const {
        const auto i = from_.find(who);
        return i == from_.end() ? 0 : i->second.wait.size();
    }
    void forget(uint64_t who) { from_.erase(who); }
    void clear() { from_.clear(); }

private:
    static constexpr size_t ms(int m) { return static_cast<size_t>(kVoiceRate) * static_cast<size_t>(m) / 1000; }
    static constexpr size_t kPast = 64;  // samples: more than the far ear is ever late (16)
    static float soft(float hz) { return hz <= 0 ? 1.0f : 1 - std::exp(-6.2832f * hz / kVoiceRate); }
    struct Ear { float gain = 0, late = 0, tone = 1, a = 0, b = 0; };
    struct Speaker {
        std::deque<int16_t> wait;
        VoiceEar want;
        Ear ear[2];
        float past[kPast] = {}, last = 0;
        size_t now = 0, idle = 0, hold = ms(kVoiceStartMs), least = ms(kVoiceStartMs), ran_dry = 0, calm = 0, quiet = static_cast<size_t>(kVoiceRate) * 10;
        double part = 1;  // how far between two samples
        bool playing = false, had = false;
        uint16_t seq = 0;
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
    VoiceWay way = VoiceWay::Headphones;
    std::wstring mic;         // Windows' own name for the microphone; empty = the one Windows uses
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
