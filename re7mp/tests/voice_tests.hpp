// (13.207) proximity voice chat: the packet, how loud and from which side, the mixer, and real engines over the pretended Steam (RE7MP_ONLY_VOICE=1).
#pragma once

static void test_voice_rules() {
    // the packet
    const std::vector<uint8_t> sound = {1, 2, 3, 250, 0, 7};
    auto p = encode_voice(77, 5, 65535, sound.data(), sound.size());
    uint64_t who = 0;
    uint16_t seq = 0;
    std::vector<uint8_t> got;
    CHECK(decode_voice(p.data(), p.size(), who, seq, got) && who == 5 && seq == 65535 && got == sound);
    for (size_t n = 0; n < p.size(); ++n) CHECK(!decode_voice(p.data(), n, who, seq, got));  // cut off anywhere: not taken
    p.push_back(0);
    CHECK(!decode_voice(p.data(), p.size(), who, seq, got));                                 // more than it says: not taken
    CHECK(encode_voice(1, 0, 1, sound.data(), 0).empty() && encode_voice(1, 0, 1, sound.data(), kMaxVoiceBytes + 1).empty());

    // how loud
    VoicePlace me, them;
    me.known = them.known = true;
    const auto at = [&](float x, float z) { them.x = x; them.z = z; return voice_ear(me, them, 25); };
    CHECK(at(0, -1).left == 1 && at(0, -1).right == 1);  // (ahead is -z)
    const float l5 = at(0, -5).left, l12 = at(0, -12).left, l20 = at(0, -20).left;
    CHECK(1 > l5 && l5 > l12 && l12 > l20 && l20 > 0 && at(0, 25).left == 0 && at(0, 300).right == 0);
    them.x = 0, them.z = -300;
    CHECK(voice_ear(me, them, 0).left == 1);                         // "everywhere the same"
    them.known = false;
    CHECK(voice_ear(me, them, 25).left == 1);                        // in a menu or loading: the plain voice
    them.known = true;
    // which side: looking ahead (no turn) the camera's right is +x, and ahead is -z
    const auto by = [&](float x, float z, VoiceWay w) { them.x = x; them.z = z; return voice_ear(me, them, 0, w); };
    for (const auto w : {VoiceWay::Headphones, VoiceWay::Loudspeakers}) {
        CHECK(by(6, 0, w).right > by(6, 0, w).left * 1.5f && by(-6, 0, w).left > by(-6, 0, w).right * 1.5f && by(6, 0, w).left > 0);
        me.qy = 1, me.qw = 0;                                        // turned round: the other ear
        CHECK(by(6, 0, w).left > by(6, 0, w).right * 1.5f);
        me.qy = 0, me.qw = 1;
        CHECK(std::fabs(by(0.1f, 0, w).left - by(0.1f, 0, w).right) < 0.15f);  // standing in each other: both ears
    }
    const auto hp = VoiceWay::Headphones;
    CHECK(by(6, 0, hp).late_left > 0.0006f && by(6, 0, hp).late_left < 0.0007f && by(6, 0, hp).late_right == 0 && by(6, 0, hp).tone_left < by(6, 0, hp).tone_right / 3);
    CHECK(by(0, 6, hp).tone_left < by(0, -6, hp).tone_left / 2 && by(0, 6, hp).tone_left == by(0, 6, hp).tone_right && by(0, -6, hp).late_left < 0.00001f);  // behind: dull, ahead: clear
    me.qy = me.qw = 0.70710678f;                                     // a quarter to the left: ahead is now -x
    CHECK(by(-6, 0, hp).tone_left > by(6, 0, hp).tone_left * 2 && by(0, -6, hp).right > by(0, -6, hp).left * 1.5f);
    me.qy = 0, me.qw = 1;
    CHECK(by(6, 0, VoiceWay::Plain).left == 1 && by(6, 0, VoiceWay::Plain).right == 1);

    // packed and unpacked: the same voice, and a lost piece harms no other
    VoiceSteps st;
    std::vector<int16_t> talk(kVoiceFrame * 10), back, one;
    for (size_t i = 0; i < talk.size(); ++i) talk[i] = static_cast<int16_t>(6000 * std::sin(static_cast<double>(i) * 0.08) + 3000 * std::sin(static_cast<double>(i) * 0.31));
    double wrong = 0, all = 0;
    for (size_t k = 0; k < 10; ++k) {
        const auto piece = voice_pack(st, talk.data() + k * kVoiceFrame);
        CHECK(piece.size() == 244 && voice_unpack(piece, one) && one.size() == kVoiceFrame);
        for (size_t i = 0; k > 0 && i < kVoiceFrame; ++i) { const double w = one[i] - talk[k * kVoiceFrame + i]; wrong += w * w, all += static_cast<double>(talk[k * kVoiceFrame + i]) * talk[k * kVoiceFrame + i]; }
    }
    CHECK(wrong < all / 300);                                        // (25 dB)
    CHECK(!voice_unpack({kVoiceSound, 0, 0, 99}, one) && !voice_unpack({}, one) && !voice_unpack({kVoiceState, 1}, one));

    // "Always": the quiet room stays out, a voice comes in and its end is kept
    VoiceGate gate;
    std::vector<int16_t> hum(kVoiceFrame, 60), word(kVoiceFrame, 3000);
    for (int i = 0; i < 50; ++i) CHECK(!gate.open(hum.data(), hum.size()));
    CHECK(gate.open(word.data(), word.size()) && gate.open(hum.data(), hum.size()));
    int still = 0;
    while (still < 100 && gate.open(hum.data(), hum.size())) ++still;
    CHECK(still > 5 && still < 40);

    // the mixer
    const size_t k20 = kVoiceRate / 50;
    std::vector<int16_t> tone(k20, 10000), out(k20 * 2);
    const auto loud = [&] { double s = 0; for (const int16_t v : out) s += std::abs(v); return s / static_cast<double>(out.size()); };
    VoiceMixer m;
    m.push(1, tone.data(), tone.size());
    m.pull(out.data(), k20);
    CHECK(loud() == 0);                                              // 20 ms: it waits for a little more
    m.push(1, tone.data(), tone.size());
    m.pull(out.data(), k20);
    CHECK(loud() > 1000 && m.talking(1) && !m.talking(2));
    for (int i = 0; i < 5; ++i) m.pull(out.data(), k20);
    CHECK(loud() == 0);                                              // used up: silence, not noise
    m.push(1, tone.data(), tone.size());                             // the short end of a sentence is not swallowed
    double heard = 0;
    for (int i = 0; i < 12; ++i) m.pull(out.data(), k20), heard += loud();
    CHECK(heard > 1000 && m.waiting(1) == 0);
    for (int i = 0; i < 100; ++i) m.push(1, tone.data(), tone.size());
    CHECK(m.waiting(1) <= static_cast<size_t>(kVoiceRate) * kVoiceMostMs / 1000);  // after a hang nobody is heard seconds late
    {   // (13.208) THE DELAY: a heap at the start of a sentence (as Steam's recording gave it) is used up while the speaker goes on, and does not stay until they pause
        VoiceMixer x;
        for (int i = 0; i < 9; ++i) x.push(1, tone.data(), tone.size());
        for (int i = 0; i < 150; ++i) x.push(1, tone.data(), tone.size()), x.pull(out.data(), k20);  // 3 s
        CHECK(x.waiting(1) <= static_cast<size_t>(kVoiceRate) * 60 / 1000 && loud() > 1000);
        VoiceMixer t;  // (13.209) the test: 10 ms at a time, heard at once, and without a gap
        t.set_least(1, 10);
        const size_t k10 = kVoiceRate / 100;
        for (int i = 0; i < 100; ++i) {
            t.push(1, tone.data(), k10), t.pull(out.data(), k10);
            if (i > 10) CHECK(std::abs(out[k10 * 2 - 1]) > 8000 && t.waiting(1) <= k10 * 2);
        }
        // a line that is late again and again gets a longer breath, but never more than the most
        VoiceMixer y;
        for (int i = 0; i < 40; ++i) { y.push(1, tone.data(), tone.size()); y.push(1, tone.data(), tone.size()); for (int k = 0; k < 4; ++k) y.pull(out.data(), k20); }
        y.push(1, tone.data(), tone.size()), y.push(1, tone.data(), tone.size());
        CHECK(y.waiting(1) <= static_cast<size_t>(kVoiceRate) * kVoiceStartMostMs / 1000 + k20 * 2);
    }
    m.clear();
    const auto steady = [&](VoiceMixer& x, uint64_t id) { for (int i = 0; i < 20; ++i) x.push(id, tone.data(), tone.size()), x.pull(out.data(), k20); return loud(); };
    const double full = steady(m, 1);
    m.set_volume_of(1, 0.5f);
    CHECK(std::fabs(steady(m, 1) / full - 0.5) < 0.1);
    m.set_volume_of(1, 0);
    CHECK(steady(m, 1) < full * 0.05);                               // muted
    CHECK(steady(m, 2) > full * 0.9);                                // ... only this one
    m.set_ear(2, {0, 1});
    steady(m, 2);
    CHECK(std::abs(out[out.size() - 2]) < std::abs(out[out.size() - 1]) / 4);  // left, right
    std::vector<int16_t> shout(k20, 32000);
    VoiceMixer both;
    for (int i = 0; i < 20; ++i) { for (uint64_t id = 1; id <= 4; ++id) both.push(id, shout.data(), shout.size()); both.pull(out.data(), k20); }
    for (const int16_t v : out) CHECK(v > 25000);                    // four shout at once: loud, no wrap-around
    CHECK(m.fresh(9, 10, 0) && !m.fresh(9, 10, 1) && !m.fresh(9, 9, 2) && m.fresh(9, 11, 3) && m.fresh(9, 2, 5000));
    CHECK(m.fresh(8, 65535, 0) && m.fresh(8, 0, 1) && !m.fresh(8, 65535, 2));  // the counter starts over

    CHECK(voice_sign_json(3, true, {"A\"b", "C"}) == "{\"seq\":3,\"me\":true,\"who\":[\"A\\\"b\",\"C\"]}");
    CHECK(!VoiceSettings{}.on && voice_keys().front().vk == VoiceSettings{}.key);  // nobody's microphone is on by itself
}

static void test_voice_engines(const fs::path& tmp) {
    const uint64_t H = 76561198000000201ULL, J1 = 76561198000000202ULL, J2 = 76561198000000203ULL;
    auto hub = std::make_shared<MockSteamHub>();
    Engine h, j1, j2;
    Config ch, c1, c2;
    ch.data_dir = tmp / "voh", c1.data_dir = tmp / "voj1", c2.data_dir = tmp / "voj2";
    ch.mode = c1.mode = c2.mode = Mode::Network;
    ch.transport = Transport::SteamHost;
    ch.lobby4 = true;
    c1.transport = c2.transport = Transport::SteamJoin;
    c1.peer_steam_id = c2.peer_steam_id = H;
    ch.steam_api = [hub, H] { return std::make_unique<MockSteamApi>(hub, H, "Hosty"); };
    c1.steam_api = [hub, J1] { return std::make_unique<MockSteamApi>(hub, J1, "Joy"); };
    c2.steam_api = [hub, J2] { return std::make_unique<MockSteamApi>(hub, J2, "Kai"); };
    ch.name = "Hosty", c1.name = "Joy", c2.name = "Kai";
    { std::lock_guard<std::mutex> g(hub->mu); hub->names[J1] = "Joy"; hub->names[J2] = "Kai"; }
    std::string err;
    CHECK(h.start(ch, err) && j1.start(c1, err));
    CHECK(wait_for([&] { return h.status().lobby_rows.size() == 2; }));
    CHECK(j2.start(c2, err));
    CHECK(wait_for([&] { return j1.status().lobby_voice.size() == 3 && j1.status().lobby_rows.size() == 3; }));
    FakeGames games;
    games.add(ch.data_dir, 10.0, 10.0);
    games.add(c1.data_dir, -50.0, 70.0);
    games.add(c2.data_dir, 200.0, -30.0);
    for (auto* e : {&h, &j1, &j2}) e->voice_listen(true);
    const auto find = [](const Engine& e, uint64_t id) { for (const auto& o : e.voice_room().others) if (o.id == id) return o; return Engine::VoiceWho{}; };
    CHECK(wait_for([&] { return find(h, J2).at.known && find(j1, J2).at.known && find(j2, J1).at.known && find(j2, H).at.known && find(j1, H).at.known; }));
    CHECK(std::fabs(find(j1, J2).at.x - 200) < 5 && std::fabs(find(j2, H).at.x - 10) < 5 && find(j2, J1).name == "Joy" && j1.voice_room().me.known && j1.voice_room().others.size() == 2);
    // everyone hears everyone once, under the right name, whoever speaks
    std::map<Engine*, std::vector<std::pair<uint64_t, std::string>>> heard;
    const auto collect = [&] { for (auto* e : {&h, &j1, &j2}) for (auto& v : e->drain_voice()) heard[e].push_back({v.who, std::string(v.sound.begin(), v.sound.end())}); };
    const auto say = [&](Engine& e, const std::string& t) { e.send_voice({t.begin(), t.end()}); };
    const auto both = [&](Engine& a, Engine& b, uint64_t who, const std::string& t) {
        heard.clear();
        CHECK(wait_for([&] { collect(); return heard[&a].size() >= 1 && heard[&b].size() >= 1; }));
        std::this_thread::sleep_for(milliseconds(150));
        collect();
        CHECK(heard[&a].size() == 1 && heard[&b].size() == 1 && heard[&a][0].first == who && heard[&b][0].first == who && heard[&a][0].second == t && heard[&b][0].second == t);
    };
    say(h, "host"), both(j1, j2, H, "host");
    CHECK(heard[&h].empty());
    say(j1, "joy"), both(h, j2, J1, "joy");
    CHECK(heard[&j1].empty());
    say(j2, "kai"), both(h, j1, J2, "kai");
    // the host's own switch is off: it still passes voices on
    h.voice_listen(false);
    heard.clear();
    say(j1, "through");
    CHECK(wait_for([&] { collect(); return heard[&j2].size() == 1; }) && heard[&h].empty());
    // a flood of talk does not hold up the game's own messages
    h.voice_listen(true);
    for (int i = 0; i < 400; ++i) say(j1, std::string(900, 'x'));
    write_text(c1.data_dir / "re7mp_msg_out.json", "{\"msgs\":[{\"id\":900500,\"k\":5,\"p\":\"still here\"}]}");
    CHECK(wait_for([&] { const auto i = inbox_payloads(ch.data_dir, 5); return !i.empty() && i.back() == "still here"; }));
    j2.stop(), j1.stop(), h.stop();
}

static void test_voice_tcp(const fs::path& tmp) {  // two players by IP address, as local co-op and "Join by IP" do it
    Engine a, b;
    Config ca, cb;
    ca.data_dir = tmp / "vta", cb.data_dir = tmp / "vtb";
    ca.mode = cb.mode = Mode::Network;
    ca.transport = Transport::TcpHost, cb.transport = Transport::TcpJoin;
    ca.listen_port = 29471, cb.listen_port = 29472;
    cb.peer_host = "127.0.0.1", cb.peer_port = 29471;
    std::string err;
    CHECK(a.start(ca, err) && b.start(cb, err));
    a.voice_listen(true), b.voice_listen(true);
    std::vector<Engine::VoiceIn> in;
    CHECK(wait_for([&] { b.send_voice({1, 2, 3}); for (auto& v : a.drain_voice()) in.push_back(v); return !in.empty(); }));
    CHECK(!in.empty() && in[0].who == 2 && in[0].sound == std::vector<uint8_t>({1, 2, 3}));
    b.stop(), a.stop();
}
