// (13.66) The host's seed for the others (src/seed_share.hpp). Part of core_tests.cpp (it uses its mocks and the made-up seed there); no file of BioRand is used.
#pragma once

static std::string big_text(size_t n, uint32_t seed) {
    const auto v = random_bytes(n, seed);
    return std::string(v.begin(), v.end());
}
// The made-up seed with bigger PAKs.
static std::vector<std::pair<std::string, std::string>> big_seed(const std::string& number, size_t kb) {
    auto z = fake_seed(number, "someone real");
    for (auto& f : z) if (f.first.find("patch_001") != std::string::npos) f.second += big_text(kb * 1024, 5 + static_cast<uint32_t>(kb));
    return z;
}
static fs::path seed_game_folder(const fs::path& g) {
    fs::remove_all(g);
    fs::create_directories(g / "reframework" / "autorun");
    fs::create_directories(g / "reframework" / "data");
    std::ofstream(g / "re7.exe", std::ios::binary) << "MZ";
    std::ofstream(g / "re_chunk_000.pak", std::ios::binary) << "the game";
    for (int n = 2; n <= 8; ++n) std::ofstream(g / pak_patch_name(n), std::ios::binary) << "";
    return g;
}
static SeedHooks seed_quiet() {
    SeedHooks h;
    h.game_running = [] { return false; };
    return h;
}
static bool seed_put_in(const fs::path& g, const std::vector<std::pair<std::string, std::string>>& z) {
    SeedPack p = read_seed_zip(make_stored_zip(z));
    return p.ok && install_seed(g, p, seed_quiet()).ok;
}
static std::shared_ptr<const SeedOffer> seed_offer_of(const fs::path& g) {
    auto o = std::make_shared<SeedOffer>();
    std::string why;
    if (!offer_of_installed(g, *o, why)) {
        std::printf("  no offer: %s\n", why.c_str());
        return nullptr;
    }
    return o;
}

// A host and one joiner, without a network: packets go straight across, or through `meddle` (false = lost). Time is ours.
struct SeedPair {
    SeedSender host;
    SeedGetter get;
    SeedClock::time_point now = SeedClock::now();
    bool up = true, playing = false;
    int offers = 0, data = 0;
    std::function<bool(std::vector<uint8_t>&, bool to_host)> meddle;
    std::deque<std::pair<bool, std::vector<uint8_t>>> air;
    SeedSend from_host = [this](uint64_t, const std::vector<uint8_t>& p) { air.emplace_back(false, p); return true; };
    SeedSend from_joiner = [this](uint64_t, const std::vector<uint8_t>& p) { air.emplace_back(true, p); return true; };
    void hello() {
        seed_wire::Packet h;
        h.op = seed_wire::Hello;
        air.emplace_back(true, seed_wire::encode(1, h));
    }
    void step(int ms = 5) {
        now += std::chrono::milliseconds(ms);
        host.pump(now, 1, playing, 8, [](uint64_t) { return true; }, from_host);
        get.pump(now, 1, up, 1, from_joiner);
        auto q = std::move(air);
        air.clear();
        for (auto& e : q) {
            if (!up || (meddle && !meddle(e.second, e.first))) continue;
            seed_wire::Packet p;
            if (!seed_wire::decode(e.second.data(), e.second.size(), p)) continue;
            if (p.op == seed_wire::Data) ++data;
            if (p.op == seed_wire::Offer) ++offers;
            if (!e.first) get.on_packet(p, 1, now, from_joiner, 1);
            else if (p.op == seed_wire::Hello) host.hello(2, 1, now, from_host);
            else host.on_packet(2, p, now);
        }
    }
    void ready(int n = 4) { for (int i = 0; i < n; ++i) step(); }
    void until_percent(int pc) { for (int i = 0; i < 20000 && get.view().percent < pc; ++i) step(); }
    SeedDoing run(SeedDoing want, int steps = 20000) {
        for (int i = 0; i < steps && get.view().doing != want; ++i) step();
        return get.view().doing;
    }
    bool click(const fs::path& to, uint32_t run_no = 77) { return get.start(to, run_no, {}, now); }
};

static void test_seed_share(const fs::path& tmp) {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    const fs::path hg = seed_game_folder(tmp / "shh");
    CHECK(seed_put_in(hg, big_seed("4711", 900)));
    const auto offer = seed_offer_of(hg);
    CHECK(offer && offer->files.size() == 6 && offer->seed == "4711" && offer->fingerprint == installed_seed(hg, false).fingerprint && offer->has_scripts());
    if (!offer) return;
    const std::string text = seed_offer_text(*offer);
    // nobody's name: not in the list, and not in the settings that are sent
    CHECK(!has(text, "someone"));
    for (const auto& f : offer->files) CHECK(!has(std::string(f.data.begin(), f.data.end()), "someone") && !has(std::string(f.data.begin(), f.data.end()), "username"));
    CHECK(has(text, "patch_001.pak") && has(text, "patch_002.pak") && !has(text, "patch_000"));

    // ---- what a joiner takes as an offer: as strict as a ZIP
    const auto refused = [&](const std::string& t, const std::string& why) {
        SeedOffer o;
        std::string w;
        const bool ok = !parse_seed_offer(t, o, w) && has(w, why);
        if (!ok) std::printf("  offer not refused as wanted: '%s' (wanted '%s')\n", w.c_str(), why.c_str());
        return ok;
    };
    const std::string sha(64, 'a');
    SeedOffer back;
    std::string why;
    CHECK(parse_seed_offer(text, back, why) && back.id == offer->id && back.bytes == offer->bytes && seed_offer_text(back) == text);
    for (const char* bad : {"reframework/autorun/re7mp.lua", "../re7.exe", "re7.exe", "dinput8.dll", "C:/x.lua", "reframework/autorun/BioRand7/../re7mp.lua", "reframework/autorun/BioRand7/nul.lua", "reframework/plugins/x.dll",
                            "reframework\\autorun\\BioRand7\\x.lua", "natives/stm/x.scn.20", "reframework/data/re7mp_biorand.json"})
        CHECK(refused(text + "5|" + sha + "|" + bad + "\n", "may not have"));
    CHECK(refused(text + "5|" + sha + "|REFRAMEWORK/autorun/BioRand7.lua\n", "may not have") && refused(text + "5|" + sha + "|reframework/autorun/BioRand7.lua\n", "may not have"));
    CHECK(refused(text + "2000000000|" + sha + "|re_chunk_000.pak.patch_003.pak\n", "far bigger") && refused(text + "1000000000|" + sha + "|re_chunk_000.pak.patch_003.pak\n1000000000|" + sha + "|re_chunk_000.pak.patch_004.pak\n", "far bigger"));
    CHECK(refused(text + "0|" + sha + "|re_chunk_000.pak.patch_003.pak\n", "far bigger") && refused(text + "40000000|" + sha + "|reframework/autorun/BioRand7/x.lua\n", "does not understand"));
    CHECK(refused("", "understand") && refused("seedoffer|1|1|zz\n", "understand") && refused(text.substr(0, text.size() - 1), "understand") && refused("seedoffer|1|1|00112233aabbccdd\n", "understand") &&
          refused(text + "5|short|re_chunk_000.pak.patch_003.pak\n", "understand") && refused(std::string(20000, 'x'), "understand"));

    // ---- the scripts: ours are made up, so none is BioRand's
    int scripts = 0;
    CHECK(unknown_seed_scripts(offer->files, scripts).size() == 2 && scripts == 2 && !seed_scripts_known(*offer));
    {
        const std::string q = seed_get_question(*offer, "Hosty", true, false);
        CHECK(has(q, "SCRIPTS THAT RUN IN YOUR GAME") && has(q, "trust") && has(q, "NOT ones this launcher knows") && has(q, "taken out first") && has(q, "not taken a seed from Hosty before") && has(q, "1 MB"));
        CHECK(!has(seed_get_question(*offer, "Hosty", false, true), "before.") && has(q, "4711"));
    }

    const fs::path jg = seed_game_folder(tmp / "shj"), stage = jg / "reframework" / "data" / "re7mp_seedget";
    {   // ---- the whole way: offer, nothing before the click, everything after it, installed, the same check code
        SeedPair s;
        s.host.set_offer(offer, 1, s.from_host);
        s.ready(50);
        CHECK(!s.get.view().offer && s.offers == 0);  // no hello, no offer
        s.hello();
        s.ready(200);
        CHECK(s.get.view().offer && s.offers == 1 && s.data == 0 && !fs::exists(stage));  // offered; not a byte, not a folder without the click
        CHECK(s.click(stage) && s.run(SeedDoing::Arrived) == SeedDoing::Arrived && s.get.view().percent == 100);
        SeedPack p = read_seed_folder(s.get.view().folder, *s.get.view().offer);
        CHECK(p.ok && p.fingerprint == offer->fingerprint && p.paks_apart && p.files[0].data.empty() && !p.files[0].from.empty());
        SeedHooks h = seed_quiet();
        h.fail_after = 3;  // an install that fails: undone, and what came is still there
        const auto before = files_under(jg);
        CHECK(!install_seed(jg, p, h).ok && files_under(jg) == before && read_seed_folder(s.get.view().folder, *offer).ok);
        p = read_seed_folder(s.get.view().folder, *offer);
        CHECK(install_seed(jg, p, seed_quiet()).ok);
        fs::remove_all(stage);
        const InstalledSeed in = installed_seed(jg, true);
        CHECK(in.state == SeedState::Ours && in.fingerprint == offer->fingerprint && compare_seeds(note_of(in), note_of(installed_seed(hg, false))) == SeedMatch::Same);
        CHECK(text_of_file(jg / pak_patch_name(1)) == text_of_file(hg / pak_patch_name(1)) && text_of_file(jg / pak_patch_name(0)) == text_of_file(hg / pak_patch_name(0)));
        CHECK(!has(text_of_file(jg / "reframework" / "data" / "BioRand7" / "config.json"), "someone") && seed_offer_of(jg) && seed_offer_of(jg)->id == offer->id);  // it can host the same one now
        CHECK(remove_seed(jg, seed_quiet()).ok);
    }
    {   // ---- a damaged piece, a lost one, and bytes nobody asked for
        SeedPair s;
        int n = 0;
        s.meddle = [&](std::vector<uint8_t>& p, bool to_host) {
            if (to_host || p[12] != seed_wire::Data) return true;
            ++n;
            if (n % 17 == 0) p[p.size() / 2] ^= 0x40;
            return n % 41 != 0;
        };
        s.host.set_offer(offer, 1, s.from_host);
        s.hello();
        s.ready();
        CHECK(s.click(stage));
        s.ready();
        const uint64_t have = s.get.view().have;
        seed_wire::Packet x;  // from the host, right run, but not where we are; and one for a run that is not ours
        const std::string junk(100, 'x');
        x.op = seed_wire::Data;
        x.offer = offer->id;
        x.run = 77;
        x.pos = have + 50000;
        x.bytes = reinterpret_cast<const uint8_t*>(junk.data());
        x.n = junk.size();
        x.len = crc32(junk.data(), junk.size());
        s.get.on_packet(x, 1, s.now, s.from_joiner, 1);
        x.pos = have;
        x.run = 78;
        s.get.on_packet(x, 1, s.now, s.from_joiner, 1);
        CHECK(s.get.view().have == have);
        CHECK(s.run(SeedDoing::Arrived) == SeedDoing::Arrived && read_seed_folder(s.get.view().folder, *offer).ok);
        fs::remove_all(stage);
    }
    {   // ---- a host that sends other contents than it offered (checksums right, SHA-256 wrong): asked for once more, then the end; nothing to install
        SeedPair s;
        s.meddle = [&](std::vector<uint8_t>& p, bool to_host) {
            seed_wire::Packet d;
            if (to_host || !seed_wire::decode(p.data(), p.size(), d) || d.op != seed_wire::Data || d.pos != 0) return true;
            std::vector<uint8_t> b(d.bytes, d.bytes + d.n);
            b[b.size() - 1] ^= 1;
            d.bytes = b.data();
            d.len = crc32(b.data(), b.size());
            p = seed_wire::encode(1, d);
            return true;
        };
        s.host.set_offer(offer, 1, s.from_host);
        s.hello();
        s.ready();
        CHECK(s.click(stage) && s.run(SeedDoing::Failed) == SeedDoing::Failed && has(s.get.view().why, "did not arrive as the host offered it") && s.get.view().folder.empty());
        fs::remove_all(stage);
    }
    {   // ---- a PAK that is none, with a right SHA-256: stopped by the checks of a ZIP before the install
        auto liar = std::make_shared<SeedOffer>(*offer);
        for (auto& f : liar->files) {
            if (f.path.find("patch_001") == std::string::npos) continue;
            f.data = bytes_of("MZ this is no pak at all, whatever it says");
            f.from.clear();
            f.size = f.data.size();
            f.sha = sha256_hex(f.data.data(), f.data.size());
        }
        SeedOffer o2;
        std::string w;
        CHECK(parse_seed_offer(seed_offer_text(*liar), o2, w));
        liar->id = o2.id;
        liar->bytes = o2.bytes;
        SeedPair s;
        s.host.set_offer(liar, 1, s.from_host);
        s.hello();
        s.ready();
        CHECK(s.click(stage) && s.run(SeedDoing::Arrived) == SeedDoing::Arrived);
        const SeedPack p = read_seed_folder(s.get.view().folder, *s.get.view().offer);
        CHECK(!p.ok && p.files.empty() && has(p.err, "RT version"));
        auto wrong = std::make_shared<SeedOffer>(*offer);  // ... and other files under the check code of a real seed
        wrong->fingerprint = "00112233aabbccdd";
        CHECK(!read_seed_folder(s.get.view().folder, *wrong).ok);
        fs::remove_all(stage);
    }
    {   // ---- no space (hook)
        SeedPair s;
        s.host.set_offer(offer, 1, s.from_host);
        s.hello();
        s.ready();
        SeedGetHooks full;
        full.free_space = [](const fs::path&) { return uint64_t{1024} * 1024; };
        CHECK(!s.get.start(stage, 5, full, s.now) && s.get.view().doing == SeedDoing::Failed && has(s.get.view().why, "not enough free space"));
        s.ready(100);
        CHECK(s.data == 0);
    }
    {   // ---- cancel here, the link down, go on, the launcher closed and opened: always from where it was
        SeedPair s;
        s.host.set_offer(offer, 1, s.from_host);
        s.hello();
        s.ready();
        CHECK(s.click(stage));
        s.until_percent(30);
        s.up = false;
        for (int i = 0; i < 400; ++i) s.step(50);
        const int at = s.get.view().percent;
        CHECK(s.get.view().waiting && has(seed_get_text(s.get.view(), "Hosty", {}), "goes on by itself") && at >= 30 && at < 100);
        s.up = true;
        s.until_percent(60);
        s.get.cancel();
        s.ready(50);
        const int sent = s.data;
        s.ready(200);
        CHECK(s.get.view().doing == SeedDoing::Cancelled && s.data == sent && s.host.view(s.now)[0].doing == SeedDoing::Cancelled && !s.host.busy());
        SeedPair t;  // another day
        t.host.set_offer(offer, 1, t.from_host);
        t.hello();
        t.ready();
        CHECK(t.click(stage, 99) && t.run(SeedDoing::Arrived) == SeedDoing::Arrived && read_seed_folder(t.get.view().folder, *offer).ok);
        const int rest = t.data, whole = static_cast<int>(offer->bytes / seed_wire::kPiece);
        std::printf("  seeds: gone on with after 60%%: %d of about %d pieces were sent again\n", rest, whole);
        CHECK(rest < whole * 45 / 100);
    }
    {   // ---- the host stops it; the host changes the seed in the middle
        fs::remove_all(stage);
        SeedPair s;
        s.host.set_offer(offer, 1, s.from_host);
        s.hello();
        s.ready();
        CHECK(s.click(stage));
        s.until_percent(30);
        s.host.stop_all(1, s.from_host);
        s.ready(1000);
        CHECK(s.get.view().doing == SeedDoing::Stopped && has(seed_get_text(s.get.view(), "Hosty", {}), "stopped by Hosty") && s.host.view(s.now)[0].doing == SeedDoing::Stopped);
        CHECK(s.click(stage, 78));  // only a new click there starts it again
        s.until_percent(60);
        const fs::path hg2 = seed_game_folder(tmp / "shh2");
        CHECK(seed_put_in(hg2, big_seed("4712", 300)));
        const auto other = seed_offer_of(hg2);
        CHECK(other && other->id != offer->id);
        s.host.set_offer(other, 1, s.from_host);
        s.ready(300);
        CHECK(s.get.view().doing == SeedDoing::Nothing && s.get.view().offer && s.get.view().offer->seed == "4712");  // offered, not fetched
        CHECK(s.click(stage, 79) && s.run(SeedDoing::Arrived) == SeedDoing::Arrived && read_seed_folder(s.get.view().folder, *other).ok);
        CHECK(std::distance(fs::directory_iterator(stage), fs::directory_iterator()) == 1);  // the half of the old one is gone
        s.host.set_offer(nullptr, 1, s.from_host);  // the host took the seed out
        s.ready(20);
        CHECK(!s.get.view().offer && s.get.view().doing == SeedDoing::Nothing);
        SeedPair u;  // the host's file is written to while it is being sent
        u.host.set_offer(other, 1, u.from_host);
        u.hello();
        u.ready();
        fs::remove_all(stage);
        CHECK(u.click(stage, 80));
        u.until_percent(20);
        std::ofstream(hg2 / pak_patch_name(1), std::ios::binary | std::ios::app) << "x";
        CHECK(u.run(SeedDoing::Stopped, 3000) == SeedDoing::Stopped);
        std::string w;
        SeedOffer again;
        CHECK(!offer_of_installed(hg2, again, w) && has(w, "not what was put in"));
        fs::remove_all(stage);
    }
    {   // ---- somebody is in the game: the slow lane
        SeedPair s;
        s.playing = true;
        s.host.set_offer(offer, 1, s.from_host);
        s.hello();
        s.ready();
        CHECK(s.click(stage));
        const auto t0 = s.now;
        while (s.now - t0 < std::chrono::seconds(5)) s.step();
        const double rate = static_cast<double>(s.host.bytes_sent()) / 5.0;
        std::printf("  seeds: while somebody plays: %.0f KB/s\n", rate / 1024);
        CHECK(rate > 50 * 1024 && rate < 68 * 1024);
        s.get.cancel();
        fs::remove_all(stage);
    }
    {   // ---- the ZIP in Downloads
        const fs::path d = tmp / "downloads";
        fs::create_directories(d);
        const auto put = [&](const std::string& name, const std::vector<uint8_t>& b) { std::ofstream(d / name, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size())); };
        const auto zip = make_stored_zip(big_seed("11", 4));
        put("holiday.zip", zip);                                      // another name: not even looked at
        put("biorand-re7-12-mod.zip", zip);                           // Fluffy's
        put("biorand-re7-13.zip", bytes_of(std::string(5000, 'x')));  // no ZIP
        CHECK(find_seed_zip(d, "").empty() && find_seed_zip(tmp / "nowhere", "").empty());
        put("biorand-re7-11.zip", zip);
        CHECK(find_seed_zip(d, "").filename() == "biorand-re7-11.zip" && find_seed_zip(d, "11").empty());
        put("BioRand-RE7-14 (1).zip", zip);
        fs::last_write_time(d / "BioRand-RE7-14 (1).zip", fs::last_write_time(d / "biorand-re7-11.zip") + std::chrono::seconds(5));
        CHECK(find_seed_zip(d, "11").filename() == "BioRand-RE7-14 (1).zip" && find_seed_zip(d, "").filename() == "BioRand-RE7-14 (1).zip");
    }
}

// A pretend Steam line: so many bytes a second for each sender, a delay, Steam's own limit of 512 KB waiting for one player, and a cable that can be pulled.
struct SlowLine {
    std::atomic<double> bytes_per_s{4e6};
    std::atomic<int> delay_ms{30};
    std::atomic<bool> cut{false};
    std::mutex mu;
    std::vector<double> pose_ms;              // how long the host's positions were under way
    std::map<uint64_t, std::set<int>> types;  // what each player was sent
    std::atomic<uint64_t> seed_bytes{0};
    std::atomic<int> full{0};
};
class SlowSteamApi : public MockSteamApi {
public:
    using Clock = std::chrono::steady_clock;
    SlowSteamApi(std::shared_ptr<MockSteamHub> hub, uint64_t id, std::string name, std::shared_ptr<SlowLine> line) : MockSteamApi(std::move(hub), id, std::move(name)), line_(std::move(line)) {}
    int send(uint64_t peer, const void* data, size_t len, bool) override {
        const int type = peek_type(data, len);
        {
            std::lock_guard<std::mutex> g(line_->mu);
            line_->types[peer].insert(type);
        }
        if (line_->cut) return 1;
        const auto now = Clock::now();
        size_t waits = 0;
        for (const auto& m : lane_) if (m.to == peer && m.leaves > now) waits += m.data.size();
        if (waits + len > 512 * 1024) { ++line_->full; return 25; }
        free_ = std::max(free_, now) + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(static_cast<double>(len + 40) / line_->bytes_per_s));
        lane_.push_back({peer, now, free_, std::vector<uint8_t>(static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + len), type});
        if (type == static_cast<int>(PacketType::Seed)) line_->seed_bytes += len;
        return 1;
    }
    void run_callbacks() override {
        const auto now = Clock::now();
        while (!lane_.empty() && lane_.front().leaves + milliseconds(line_->delay_ms) <= now) {
            auto m = std::move(lane_.front());
            lane_.pop_front();
            if (line_->cut) continue;
            if (m.type == static_cast<int>(PacketType::Position)) {
                std::lock_guard<std::mutex> g(line_->mu);
                line_->pose_ms.push_back(std::chrono::duration<double, std::milli>(now - m.at).count());
            }
            MockSteamApi::send(m.to, m.data.data(), m.data.size(), true);
        }
    }

private:
    struct Msg { uint64_t to; Clock::time_point at, leaves; std::vector<uint8_t> data; int type; };
    std::shared_ptr<SlowLine> line_;
    std::deque<Msg> lane_;
    Clock::time_point free_{};
};

static double seed_worst(std::vector<double> v, double part) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[std::min(v.size() - 1, static_cast<size_t>(part * static_cast<double>(v.size())))];
}
static bool seed_until(const std::function<bool()>& ok, int tenths = 250) {
    for (int i = 0; i < tenths && !ok(); ++i) std::this_thread::sleep_for(milliseconds(100));
    return ok();
}

// A host and three joiners with launchers of this version, over the pretend line.
static void test_seed_share_lobby(const fs::path& tmp) {
    const uint64_t H = 76561198000000301ULL;
    auto hub = std::make_shared<MockSteamHub>();
    auto up = std::make_shared<SlowLine>(), down = std::make_shared<SlowLine>();  // the host's line, the joiners' lines
    up->bytes_per_s = 6e6;
    const fs::path hg = seed_game_folder(tmp / "lbh");
    CHECK(seed_put_in(hg, big_seed("900", 6 * 1024)));
    const auto offer = seed_offer_of(hg);
    if (!offer) return;
    const SeedNote mine = note_of(installed_seed(hg, false)), none{"none", "", ""};
    Engine h, j[3];
    fs::path game[3];
    Config ch;
    ch.data_dir = tmp / "lbhd";
    ch.mode = Mode::Network;
    ch.transport = Transport::SteamHost;
    ch.lobby4 = true;
    ch.name = "Hosty";
    ch.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, H, "Hosty", up); };
    const char* names[3] = {"Joy", "Kai", "Lou"};
    {
        std::lock_guard<std::mutex> g(hub->mu);
        for (int i = 0; i < 3; ++i) hub->names[H + 1 + static_cast<uint64_t>(i)] = names[i];
    }
    h.set_seed(mine);
    h.set_seed_offer(offer);
    std::string err;
    CHECK(h.start(ch, err));
    for (int i = 0; i < 3; ++i) {
        game[i] = seed_game_folder(tmp / ("lbj" + std::to_string(i)));
        Config c;
        c.data_dir = tmp / ("lbjd" + std::to_string(i));
        c.mode = Mode::Network;
        c.transport = Transport::SteamJoin;
        c.peer_steam_id = H;
        c.name = names[i];
        const uint64_t id = H + 1 + static_cast<uint64_t>(i);
        const std::string nm = names[i];
        c.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, id, nm, down); };
        j[i].set_seed(none);
        CHECK(j[i].start(c, err));
        std::this_thread::sleep_for(milliseconds(200));
    }
    const auto doing = [&](int i) { return j[i].status().seed_get.doing; };
    const auto host_says = [&](const std::string& t) { return h.status().seed_send_text.find(t) != std::string::npos; };
    for (int i = 0; i < 3; ++i) CHECK(seed_until([&] { return j[i].status().seed_get.offer != nullptr && j[i].status().seed_host == "Hosty"; }));
    CHECK(host_says("Joy was asked and has not answered yet") && up->seed_bytes < 40000);  // three lists, no contents
    const auto stage = [&](int i) { return game[i] / "reframework" / "data" / "re7mp_seedget"; };
    j[0].seed_get(*offer, stage(0));  // one of them
    CHECK(seed_until([&] { return j[0].status().seed_get.percent > 5; }) && seed_until([&] { return host_says("Joy is getting it: "); }, 20));
    const auto t0 = std::chrono::steady_clock::now();
    const uint64_t b0 = j[0].status().seed_get.have;
    CHECK(seed_until([&] { return doing(0) == SeedDoing::Arrived; }));
    const double s1 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("  seeds: one joiner on a 6 MB/s line with 30 ms delay: %.1f MB/s\n", static_cast<double>(offer->bytes - b0) / s1 / 1e6);
    const auto put_in = [&](int i) {  // installed as the window does it, and said to everybody
        const SeedGetView v = j[i].status().seed_get;
        j[i].seed_get_doing(SeedDoing::Installing);
        SeedPack p = read_seed_folder(v.folder, *v.offer);
        const bool ok = p.ok && install_seed(game[i], p, seed_quiet()).ok;
        j[i].set_seed(note_of(installed_seed(game[i], false)));
        j[i].seed_get_doing(SeedDoing::Installed);
        return ok;
    };
    j[0].seed_get_doing(SeedDoing::WaitGame);
    CHECK(seed_until([&] { return host_says("Joy has it and must close RE7"); }));
    CHECK(put_in(0) && seed_until([&] { return host_says("Joy has your seed"); }) && seed_until([&] { return seed_get_text(j[0].status().seed_get, "Hosty", mine).find("Ready, you have the same seed") == 0; }));
    // the two others at once; the cable is pulled in the middle; one cancels and asks again
    j[1].seed_get(*offer, stage(1));
    j[2].seed_get(*offer, stage(2));
    CHECK(seed_until([&] { return j[1].status().seed_get.percent > 25 && j[2].status().seed_get.percent > 25; }));
    up->cut = down->cut = true;
    std::this_thread::sleep_for(milliseconds(7500));
    CHECK(j[1].status().seed_get.waiting && doing(1) == SeedDoing::Getting);
    const uint64_t had = j[2].status().seed_get.have, sent = up->seed_bytes;
    up->cut = down->cut = false;
    CHECK(seed_until([&] { return j[2].status().seed_get.have > had && !j[2].status().seed_get.waiting; }));
    j[2].seed_get_doing(SeedDoing::Cancelled);
    CHECK(seed_until([&] { return doing(2) == SeedDoing::Cancelled && (host_says("Lou cancelled it")); }));
    j[2].seed_get(*offer, stage(2));
    CHECK(seed_until([&] { return doing(1) == SeedDoing::Arrived && doing(2) == SeedDoing::Arrived; }));
    std::printf("  seeds: after the break: %.1f MB for the rest of two times %.1f MB; Steam's queue was full %d times\n", static_cast<double>(up->seed_bytes - sent) / 1e6, static_cast<double>(offer->bytes) / 1e6, up->full.load());
    CHECK(put_in(1) && put_in(2) && seed_until([&] { return host_says("Kai has your seed") && host_says("Lou has your seed") && !h.status().seed_clash; }) && up->full == 0);
    // the host takes the seed out: they are told, and nothing happens by itself
    h.set_seed_offer(nullptr);
    h.set_seed(none);
    CHECK(seed_until([&] { return j[0].status().seed_host_none && j[2].status().seed_host_none && !j[1].status().seed_get.offer; }));
    for (int i = 0; i < 3; ++i) CHECK(installed_seed(game[i], true).state == SeedState::Ours);
    h.stop();
    for (auto& e : j) e.stop();
}

// The game's own packets while a seed goes across: how late are the host's positions (written 20 times a second here) at the other end of a slow line?
static void test_seed_share_pace(const fs::path& tmp) {
    const uint64_t H = 76561198000000401ULL, J = H + 1;
    auto hub = std::make_shared<MockSteamHub>();
    auto up = std::make_shared<SlowLine>(), down = std::make_shared<SlowLine>();
    up->bytes_per_s = 256 * 1024;  // Steam's usual limit
    up->delay_ms = down->delay_ms = 40;
    const fs::path hg = seed_game_folder(tmp / "pch"), jg = seed_game_folder(tmp / "pcj");
    CHECK(seed_put_in(hg, big_seed("901", 20 * 1024)));
    const auto offer = seed_offer_of(hg);
    if (!offer) return;
    Engine h, j;
    Config a, b;
    a.data_dir = tmp / "pchd";
    b.data_dir = tmp / "pcjd";
    a.mode = b.mode = Mode::Network;
    a.transport = Transport::SteamHost;
    b.transport = Transport::SteamJoin;
    a.peer_steam_id = J;
    b.peer_steam_id = H;
    a.name = "Hosty";
    b.name = "Joy";
    a.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, H, "Hosty", up); };
    b.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, J, "Joy", down); };
    h.set_seed(note_of(installed_seed(hg, false)));
    h.set_seed_offer(offer);
    j.set_seed({"none", "", ""});
    std::string err;
    CHECK(h.start(a, err) && j.start(b, err) && seed_until([&] { return j.status().seed_get.offer != nullptr; }));
    const auto poses = [&](int ms) {
        {
            std::lock_guard<std::mutex> g(up->mu);
            up->pose_ms.clear();
        }
        const uint64_t b0 = j.status().seed_get.have;
        fake_game(a.data_dir, 1.0, 1.0, ms);
        std::lock_guard<std::mutex> g(up->mu);
        std::printf(" %zu positions in %.0f s, late by %.0f ms (half), %.0f ms (99%%), %.0f ms (worst); seed %.0f KB/s\n", up->pose_ms.size(), ms / 1000.0, seed_worst(up->pose_ms, 0.5), seed_worst(up->pose_ms, 0.99),
                    seed_worst(up->pose_ms, 1.0), static_cast<double>(j.status().seed_get.have - b0) / ms);
        return std::make_pair(up->pose_ms.size(), seed_worst(up->pose_ms, 0.99));
    };
    std::printf("  pace, nothing sent:   ");
    const auto before = poses(3000);
    std::this_thread::sleep_for(milliseconds(3200));
    j.seed_get(*offer, jg / "reframework" / "data" / "re7mp_seedget");
    CHECK(seed_until([&] { return j.status().seed_get.have > 1500 * 1024; }));  // nobody plays: full speed, the queue is as long as it gets
    const uint64_t b0 = j.status().seed_get.have;
    std::this_thread::sleep_for(milliseconds(3000));
    std::printf("  pace, nobody plays: seed %.0f KB/s of a 256 KB/s line\n", static_cast<double>(j.status().seed_get.have - b0) / 3 / 1024);
    std::printf("  pace, the game begins:");
    const auto first = poses(1000);
    std::printf("  pace, in the game:    ");
    const auto during = poses(4000);
    CHECK(first.second < before.second + 250);  // what was under way when the first position came
    CHECK(during.second < before.second + 40 && during.first * 3 > before.first * 4 * 85 / 100);
    j.seed_get_doing(SeedDoing::Cancelled);
    h.stop();
    j.stop();
}

// An older launcher on either side hears nothing it does not know, and the host is told in words.
static void test_seed_share_old(const fs::path& tmp) {
    const uint64_t H = 76561198000000501ULL, J = H + 1;
    auto hub = std::make_shared<MockSteamHub>();
    auto line = std::make_shared<SlowLine>();
    const fs::path hg = seed_game_folder(tmp / "olh");
    CHECK(seed_put_in(hg, fake_seed("902", "x")));
    Engine h;
    Config a;
    a.data_dir = tmp / "olhd";
    a.mode = Mode::Network;
    a.transport = Transport::SteamHost;
    a.peer_steam_id = J;
    a.name = "Hosty";
    a.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, H, "Hosty", line); };
    h.set_seed(note_of(installed_seed(hg, false)));
    h.set_seed_offer(seed_offer_of(hg));
    std::string err;
    CHECK(h.start(a, err));
    MockSteamApi old(hub, J, "Joy");  // a launcher of 13.55 to 13.65, played by hand: it is there, says its lobby record and its seed, and never a hello
    old.accept_session(H);
    uint32_t id = 0;
    const auto say = [&](uint16_t kind, const std::string& t) {
        uint8_t buf[sizeof(MessageFixed) + kMaxPayloadBytes];
        old.send(H, buf, encode_message(buf, 99, ++id, kind, t), true);
    };
    std::vector<SteamMessage> got;
    bool told = false;
    for (int i = 0; i < 350 && !told; ++i) {
        if (i % 20 == 0) {
            say(kMsgLobby, lobby_text(0, H, J, "Joy"));
            say(kMsgSeed, seed_msg_text(J, {"none", "", ""}));
        }
        old.receive(got, 64);
        std::this_thread::sleep_for(milliseconds(100));
        told = h.status().seed_send_text.find("too old to get the seed from you") != std::string::npos;
    }
    CHECK(told);
    {
        std::lock_guard<std::mutex> g(line->mu);
        CHECK(!line->types[J].empty() && line->types[J].count(static_cast<int>(PacketType::Seed)) == 0);
    }
    h.stop();
    // an older host (it never says a seed): a joiner of this version sends it no hello
    auto hub2 = std::make_shared<MockSteamHub>();
    auto line2 = std::make_shared<SlowLine>();
    MockSteamApi older(hub2, H, "Hosty");
    older.accept_session(J);
    Engine j;
    Config b;
    b.data_dir = tmp / "oljd";
    b.mode = Mode::Network;
    b.transport = Transport::SteamJoin;
    b.peer_steam_id = H;
    b.name = "Joy";
    b.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub2, J, "Joy", line2); };
    j.set_seed({"none", "", ""});
    CHECK(j.start(b, err));
    for (int i = 0; i < 40; ++i) {
        if (i % 20 == 0) {
            uint8_t buf[sizeof(MessageFixed) + kMaxPayloadBytes];
            older.send(J, buf, encode_message(buf, 98, 500 + static_cast<uint32_t>(i), kMsgLobby, lobby_text(0, H, H, "Hosty")), true);
        }
        older.receive(got, 64);
        std::this_thread::sleep_for(milliseconds(100));
    }
    {
        std::lock_guard<std::mutex> g(line2->mu);
        CHECK(!line2->types[H].empty() && line2->types[H].count(static_cast<int>(PacketType::Seed)) == 0);
    }
    j.stop();
}

// Over TCP, two launchers on this PC.
static void test_seed_share_tcp(const fs::path& tmp) {
    const fs::path hg = seed_game_folder(tmp / "tch"), jg = seed_game_folder(tmp / "tcj");
    CHECK(seed_put_in(hg, big_seed("903", 40 * 1024)));
    const auto offer = seed_offer_of(hg);
    if (!offer) return;
    Engine h, j;
    Config a, b;
    a.data_dir = tmp / "tchd";
    b.data_dir = tmp / "tcjd";
    a.mode = b.mode = Mode::Network;
    a.transport = Transport::TcpHost;
    b.transport = Transport::TcpJoin;
    a.listen_port = b.peer_port = 28967;
    b.peer_host = "127.0.0.1";
    a.name = "Hosty";
    b.name = "Joy";
    h.set_seed(note_of(installed_seed(hg, false)));
    h.set_seed_offer(offer);
    j.set_seed({"none", "", ""});
    std::string err;
    CHECK(h.start(a, err) && j.start(b, err) && seed_until([&] { return j.status().seed_get.offer != nullptr; }));
    const auto t0 = std::chrono::steady_clock::now();
    j.seed_get(*offer, jg / "reframework" / "data" / "re7mp_seedget");
    CHECK(seed_until([&] { return j.status().seed_get.doing == SeedDoing::Arrived; }, 600));
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("  seeds: TCP on one PC: %.0f MB in %.1f s, %.0f MB/s\n", static_cast<double>(offer->bytes) / 1e6, s, static_cast<double>(offer->bytes) / 1e6 / s);
    CHECK(read_seed_folder(j.status().seed_get.folder, *offer).ok);
    h.stop();
    j.stop();
}

// (13.66) The bar: its words and its filled stretch.
static void test_progress_bar() {
    CHECK(bar_of("Downloading", 12u << 20, 29u << 20, "about 1 min").text == "Downloading: 41%, 12 of 29 MB, about 1 min left" && bar_of("Downloading", 12u << 20, 29u << 20).percent == 41);
    CHECK(bar_of("X", 400 * 1024, 3 * 1024 * 1024 / 2).text == "X: 26%, 0.4 MB of 1.5 MB" && bar_of("X", 9, 5).percent == 100 && bar_of("X", 12u << 20, 0).percent == -1 && bar_of("X", 12u << 20, 0).text == "X: 12 MB so far" && bar_of("X", 0, 0).text == "X...");
    CHECK(bar_fill(0, 200, 5).to == 0 && bar_fill(50, 200, 5).to == 100 && bar_fill(100, 200, 5).to == 200 && bar_fill(250, 200, 5).to == 200);
    for (uint64_t ms = 0; ms < 5000; ms += 7) { const BarFill f = bar_fill(-1, 203, ms); CHECK(f.from >= 0 && f.to <= 203 && f.to > f.from); }
    CHECK(seed_time_left(-1).empty() && seed_time_left(3) == "about 5 s" && seed_time_left(130) == "about 2 min" && seed_time_left(9000) == "about 3 h");
}

// (13.66) The bar of a download, from a pretend server that hands out a local file: with its size, without it, cut off. Nothing is fetched from the internet.
class LocalFileHttp : public HttpClient {
public:
    LocalFileHttp(fs::path f, bool size, size_t cut) : file_(std::move(f)), size_(size), cut_(cut) {}
    bool get(const std::string&, std::vector<uint8_t>& body, std::string& err, const Progress& progress) override {
        const auto all = read_bytes(file_);
        body.clear();
        for (size_t at = 0; at < all.size(); at += 65536) {
            const size_t n = std::min<size_t>(65536, all.size() - at);
            if (cut_ && at + n > cut_) { err = "the connection was lost"; return false; }
            body.insert(body.end(), all.begin() + static_cast<std::ptrdiff_t>(at), all.begin() + static_cast<std::ptrdiff_t>(at + n));
            if (progress) progress(body.size(), size_ ? all.size() : 0);
        }
        return true;
    }

private:
    fs::path file_;
    bool size_;
    size_t cut_;
};
static void test_download_bar(const fs::path& tmp) {
    const fs::path f = tmp / "download.bin";
    const std::string content = big_text(6 * 1024 * 1024, 9);
    std::ofstream(f, std::ios::binary) << content;
    for (int kind = 0; kind < 3; ++kind) {
        LocalFileHttp http(f, kind != 1, kind == 2 ? 3 * 1024 * 1024 : 0);
        DownloadBar bar("Downloading v9");
        auto now = std::chrono::steady_clock::now();
        std::vector<BarView> seen;
        int calls = 0;
        std::vector<uint8_t> body;
        std::string err;
        const bool ok = http.get("x", body, err, [&](uint64_t got, uint64_t total) {
            now += milliseconds(50);
            ++calls;
            if (bar.step(got, total, now)) seen.push_back(bar.view());
        });
        CHECK(ok == (kind != 2) && !seen.empty() && static_cast<int>(seen.size()) <= calls / 4 + 2);  // at most five times a second
        int last = -1;
        for (const auto& v : seen) { CHECK(v.bar && (v.percent >= last || v.percent == -1)); last = std::max(last, v.percent); }
        if (kind == 0) CHECK(seen.back().text == "Checking the file..." && seen[seen.size() - 2].percent > 90 && seen[seen.size() / 2].text.find(" MB of 6.0 MB, about ") != std::string::npos && body.size() == content.size());
        if (kind == 1) CHECK(seen.back().percent == -1 && seen.back().text.find("MB so far") != std::string::npos);
        if (kind == 2) CHECK(err == "the connection was lost" && last < 55 && last > 30);
    }
}

// (13.66) The files of a bug report: the numbers for the bar, on both sides.
static void test_bug_progress(const fs::path& tmp) {
    using C = BugProgress::Clock;
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    bool end = false;
    std::string id;
    int n = 0;
    uint64_t b = 0;
    CHECK(parse_bug_count(bug_files_message("20261223-1", 7, 123456), end, id, n, b) && !end && id == "20261223-1" && n == 7 && b == 123456);
    CHECK(parse_bug_count(bug_end_message("20261223-1", 6), end, id, n, b) && end && n == 6);
    for (const char* bad : {"bug|1|20261223-1|note", "bugfiles|1|x|1|2", "bugfiles|1|1|1", "bugfiles|1|1|-1|2", "bugfiles|1|1|1|99999999999999999999", "bugend|1|1", ""}) CHECK(!parse_bug_count(bad, end, id, n, b));
    std::string note;
    CHECK(!parse_bug_message(bug_files_message("1", 1, 1), id, note) && !parse_bug_message(bug_end_message("1", 1), id, note));  // what a launcher from before 13.66 makes of them: nothing
    const auto t0 = C::now();
    const auto at = [&](int s) { return t0 + std::chrono::seconds(s); };
    {   // an old launcher sends: nothing says how much; counted, and over when it is quiet
        BugProgress p;
        p.ask("", t0);
        CHECK(p.view().state == BugView::Waiting && bug_bar(p.view(), false, "Sam").percent == -1);
        p.part(0, at(1));
        p.part(1u << 20, at(2));
        CHECK(p.view().total == 0 && bug_bar(p.view(), false, "Sam").percent == -1 && bug_bar(p.view(), false, "Sam").text == "Getting Sam's files: file 1, 1.0 MB so far");
        p.file_over(2u << 20, true, at(3));
        p.tick(at(9), true);
        CHECK(p.view().state == BugView::Moving && p.view().file == 1);
        p.part(5, at(10));
        p.tick(at(25), true);
        CHECK(p.view().state == BugView::Moving);  // (in the middle of a file it is not over)
        p.file_over(10, true, at(26));
        p.tick(at(37), true);
        CHECK(p.view().state == BugView::Done && has(bug_bar(p.view(), false, "Sam").text, "ready to send on"));
    }
    {   // nobody answers; the player leaves; comes back after all
        BugProgress p;
        p.ask("", t0);
        p.tick(at(44), true);
        CHECK(p.view().state == BugView::Waiting);
        p.tick(at(46), true);
        CHECK(p.view().state == BugView::Failed && has(bug_bar(p.view(), false, "Sam").text, "ONLY YOUR OWN FILES") && has(p.view().why, "did not answer"));
        p.ask("1", t0);
        p.begin("1", 3, 1000, at(1));
        p.part(100, at(2));
        p.tick(at(60), false);
        CHECK(p.view().state == BugView::Moving && has(bug_bar(p.view(), false, "Sam").text, "goes on by itself"));
        p.tick(at(95), false);
        CHECK(p.view().state == BugView::Failed && has(p.view().why, "is gone"));
        p.part(100, at(200));
        CHECK(p.view().state == BugView::Moving && p.view().why.empty());
        p.file_over(500, true, at(201));
        p.file_over(200, false, at(202));
        p.ended();
        CHECK(p.view().state == BugView::Done && p.view().file == 1 && p.view().missing == 2 && has(bug_bar(p.view(), false, "Sam").text, "2 of their files did not arrive"));
    }
    // two launchers; the cable is pulled in the middle
    const uint64_t H = 76561198000000601ULL, J = H + 1;
    auto hub = std::make_shared<MockSteamHub>();
    auto line = std::make_shared<SlowLine>();
    Engine h, j;
    Config a, c;
    a.data_dir = tmp / "bgh";
    c.data_dir = tmp / "bgj";
    a.mode = c.mode = Mode::Network;
    a.transport = Transport::SteamHost;
    c.transport = Transport::SteamJoin;
    a.peer_steam_id = J;
    c.peer_steam_id = H;
    a.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, H, "Hosty", line); };
    c.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, J, "Joy", line); };
    std::string err;
    CHECK(h.start(a, err) && j.start(c, err) && seed_until([&] { return h.status().can_give_host && !j.status().lobby_rows.empty(); }));
    CHECK(h.status().bug_in.state == BugView::None && j.status().bug_out.state == BugView::None);
    h.send_bug_note(bug_message("20261223-2", "it broke", kMaxPayloadBytes));
    CHECK(seed_until([&] { return h.status().bug_in.state == BugView::Waiting; }));
    bool heard = false;
    CHECK(seed_until([&] { heard = heard || !j.drain_bug_notes().empty(); return heard; }));
    const std::vector<std::pair<std::string, std::string>> files = {{"note.txt", "it broke"}, {"debug.json", big_text(1200 * 1024, 3)}, {"launcher_log.txt", big_text(60 * 1024, 4)}};
    const uint64_t all = 8 + 1260 * 1024;
    j.send_bug_files("20261223-2", files);
    CHECK(seed_until([&] { const BugView v = h.status().bug_in; return v.state == BugView::Moving && v.files == 3 && v.total == all && v.done > 60000 && v.done < all; }));
    CHECK(j.status().bug_out.state == BugView::Moving && j.status().bug_out.total == all && j.status().bug_out.done > 60000);
    line->cut = true;
    CHECK(seed_until([&] { return h.status().bug_in.link_down && j.status().bug_out.link_down; }));
    line->cut = false;
    CHECK(seed_until([&] { return h.status().bug_in.state == BugView::Done && j.status().bug_out.state == BugView::Done; }));
    const BugView v = h.status().bug_in;
    CHECK(v.done == all && v.file == 3 && v.missing == 0);
    const auto got = h.drain_bug_files();
    CHECK(got.size() == 3 && got[1].data == files[1].second && h.drain_bug_notes().empty() && j.drain_bug_notes().empty());  // (the two new words are not taken for a report)
    h.stop();
    j.stop();
}

// (13.66) What the safety review found: each of these failed before.
static void test_seed_review(const fs::path& tmp) {
    const auto has = [](const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; };
    const fs::path hg = seed_game_folder(tmp / "rvh"), jg = seed_game_folder(tmp / "rvj"), stage = jg / "reframework" / "data" / "re7mp_seedget";
    CHECK(seed_put_in(hg, big_seed("4711", 900)));
    const auto offer = seed_offer_of(hg);
    if (!offer) return;
    const auto closed = [] { return false; };
    const auto arrive = [&](SeedPair& s) {
        s.host.set_offer(offer, 1, s.from_host);
        s.hello();
        s.ready();
        return s.click(stage) && s.run(SeedDoing::Arrived) == SeedDoing::Arrived;
    };
    {   // 1. two lists with the same short id: only the text counts. (The id is forged here; the review found a real pair in 0.43 s.)
        auto other = std::make_shared<SeedOffer>(*offer);
        other->files[0].sha = std::string(64, 'b');
        other->id = offer->id;
        SeedInstallGate g;
        SeedGetView v;
        v.offer = other;
        v.doing = SeedDoing::Arrived;
        CHECK(g.next(v, false, closed) == SeedInstallGate::Drop);  // nothing was agreed to
        g.agree(*offer);
        CHECK(g.next(v, false, closed) == SeedInstallGate::Drop);
        v.offer = offer;
        CHECK(g.next(v, false, closed) == SeedInstallGate::AskInstall);
        v.offer = other;
        v.doing = SeedDoing::Installing;
        CHECK(g.next(v, false, closed) == SeedInstallGate::Nothing);
    }
    {   // 2, 9. once for each yes, after the engine confirmed it; not on a PC that hosts; a Cancel that came first wins
        SeedPair s;
        CHECK(arrive(s));
        SeedInstallGate g;
        g.agree(*s.get.view().offer);
        CHECK(g.next(s.get.view(), true, closed) == SeedInstallGate::Nothing);
        CHECK(g.next(s.get.view(), false, [] { return true; }) == SeedInstallGate::SayWait);
        s.get.say(SeedDoing::WaitGame);
        CHECK(g.next(s.get.view(), false, [] { return true; }) == SeedInstallGate::Nothing && g.next(s.get.view(), false, closed) == SeedInstallGate::AskInstall);
        CHECK(g.next(s.get.view(), false, closed) == SeedInstallGate::Nothing);  // asked, not confirmed
        s.get.say(SeedDoing::Cancelled);  // the click was a moment earlier
        s.get.say(SeedDoing::Installing);
        CHECK(s.get.view().doing == SeedDoing::Cancelled && g.next(s.get.view(), false, closed) == SeedInstallGate::Nothing);
        s.get.say(SeedDoing::Installed);  // words that do not follow are dropped
        CHECK(s.get.view().doing == SeedDoing::Cancelled);
        CHECK(s.click(stage, 78) && s.run(SeedDoing::Arrived) == SeedDoing::Arrived);
        g.agree(*s.get.view().offer);
        CHECK(g.next(s.get.view(), false, closed) == SeedInstallGate::AskInstall);
        s.get.say(SeedDoing::Installing);
        CHECK(g.next(s.get.view(), false, closed) == SeedInstallGate::Start && g.next(s.get.view(), false, closed) == SeedInstallGate::Nothing);
        CHECK(!s.get.host_gone() && s.get.view().doing == SeedDoing::Installing);  // begun: let finish, then nothing is left of it
        s.get.say(SeedDoing::Installed);
        CHECK(s.get.view().doing == SeedDoing::Nothing && !s.get.view().offer);
    }
    {   // 2. the host leaves while it waits for RE7 to close: over at once. What came stays, and is not sent twice
        SeedPair s;
        CHECK(arrive(s));
        s.get.say(SeedDoing::WaitGame);
        CHECK(s.get.host_gone() && s.get.view().doing == SeedDoing::Nothing && !s.get.view().offer && fs::exists(stage));
        SeedPair t;
        CHECK(arrive(t) && t.data == 0);
        // 10. a list that is not taken ends the waiting, and none is looked at during an install
        t.get.say(SeedDoing::WaitGame);
        t.get.on_offer("nonsense");
        CHECK(t.get.view().doing == SeedDoing::Stopped && !t.get.view().offer && !t.get.view().refused.empty());
        SeedPair u;
        CHECK(arrive(u));
        u.get.say(SeedDoing::Installing);
        u.get.on_offer("nonsense");
        CHECK(u.get.view().doing == SeedDoing::Installing && u.get.view().offer);
    }
    {   // 5. hellos and tiny requests cost the host little
        SeedPair s;
        s.host.set_offer(offer, 1, s.from_host);
        for (int i = 0; i < 1000; ++i) s.host.hello(2, 1, s.now, s.from_host);
        CHECK(s.air.size() == 1);
        s.host.hello(2, 1, s.now + std::chrono::seconds(2), s.from_host);
        CHECK(s.air.size() == 2);
        s.air.clear();
        const auto get = [&](uint64_t pos, uint32_t len) {
            seed_wire::Packet p;
            p.op = seed_wire::Get;
            p.offer = offer->id;
            p.run = 5;
            p.pos = pos;
            p.len = len;
            s.host.on_packet(2, p, s.now);
        };
        const auto all = [&] {
            for (int i = 0; i < 400; ++i) s.host.pump(s.now, 1, false, 8, [](uint64_t) { return true; }, s.from_host);
            const size_t n = s.air.size();
            s.air.clear();
            return n;
        };
        for (int i = 0; i < 1000; ++i) get(i % 2 ? 0 : 600000, 1);
        CHECK(all() == 0);
        get(offer->bytes - 1, 1);  // the end of the row may be short
        CHECK(all() == 1);
        for (int i = 0; i < 1000; ++i) get(0, 4096);
        CHECK(all() == 64);
    }
    {   // 3. a seed that does not fit leaves the old one in; one that came from the host needs no second place
        const fs::path g = seed_game_folder(tmp / "rvs");
        CHECK(seed_put_in(g, big_seed("1", 100)));
        const auto before = files_under(g);
        SeedPair s;
        CHECK(arrive(s));
        const auto pack = [&] { return read_seed_folder(s.get.view().folder, *offer); };
        SeedHooks h = seed_quiet();
        h.free_space = [](const fs::path&) { return 64ull * 1024 * 1024 + 1000; };
        h.no_links = true;
        SeedPack p = pack();
        SeedResult r = replace_seed(g, p, h);
        CHECK(!r.ok && has(r.message, "not enough free space") && has(r.message, "still in") && files_under(g) == before && installed_seed(g, true).seed == "1");
        h.no_links = false;
        p = pack();
        r = replace_seed(g, p, h);
        CHECK(r.ok && installed_seed(g, true).seed == "4711" && installed_seed(g, true).state == SeedState::Ours);
        // a file in the way, and an install that fails after all: said plainly
        CHECK(remove_seed(g, seed_quiet()).ok && seed_put_in(g, big_seed("1", 100)));
        h = seed_quiet();
        h.fail_after = 2;
        p = pack();
        r = replace_seed(g, p, h);
        CHECK(!r.ok && has(r.message, "IS OUT NOW") && installed_seed(g, true).state == SeedState::None);
        CHECK(seed_put_in(g, big_seed("1", 100)));
        std::ofstream(g / pak_patch_name(9), std::ios::binary) << "another mod";
        p = pack();
        r = replace_seed(g, p, seed_quiet());
        CHECK(!r.ok && has(r.message, "still in") && installed_seed(g, false).seed == "1");
        fs::remove(g / pak_patch_name(9));
        // 13. the look remembers what it read, and still sees a file that was changed without changing its size
        const fs::path lua = g / "reframework" / "autorun" / "BioRand7.lua";
        CHECK(installed_seed(g, true).state == SeedState::Ours);
        std::string t = text_of_file(lua);
        t[0] ^= 1;
        std::this_thread::sleep_for(milliseconds(20));
        std::ofstream(lua, std::ios::binary) << t;
        CHECK(installed_seed(g, true).state == SeedState::Broken);
    }
    {   // 11. what is left of a download: only when it is old (or asked for), and only what is ours
        const fs::path st = tmp / "rvc" / "re7mp_seedget", d = st / "0123abcd";
        fs::create_directories(d);
        std::ofstream(d / "0") << "x";
        std::ofstream(d / "offer.txt") << "x";
        clear_seed_stage(st, std::chrono::hours(72));
        CHECK(fs::exists(d / "0"));
        for (const char* n : {"0", "offer.txt"}) fs::last_write_time(d / n, fs::file_time_type::clock::now() - std::chrono::hours(100));
        clear_seed_stage(st, std::chrono::hours(72));
        CHECK(!fs::exists(st));
        fs::create_directories(d);
        fs::create_directories(st / "holiday");
        std::ofstream(d / "0") << "x";
        std::ofstream(d / "photo.jpg") << "x";
        std::ofstream(st / "holiday" / "0") << "x";
        clear_seed_stage(st, std::chrono::hours(0));
        CHECK(!fs::exists(d / "0") && fs::exists(d / "photo.jpg") && fs::exists(st / "holiday" / "0"));
    }
    {   // 6, 7. a bug report's words: only for ours, never again after its end; and Stop in the middle is an end
        const auto t0 = BugProgress::Clock::now();
        BugProgress p;
        p.begin("1", 1, 1, t0);
        CHECK(p.view().state == BugView::None);
        p.ask("1", t0);
        p.begin("2", 1, 1, t0);
        CHECK(p.view().state == BugView::Waiting);
        p.begin("1", 1, 10, t0);
        CHECK(p.view().state == BugView::Moving);
        CHECK(bug_view_now(p.view(), true, true).state == BugView::Moving && bug_view_now(p.view(), false, false).state == BugView::Failed && has(bug_view_now(p.view(), false, false).why, "stopped"));
        CHECK(bug_view_now(BugView{}, false, true).state == BugView::Failed && bug_view_now(BugView{}, false, false).state == BugView::None);
        p.file_over(10, true, t0);
        CHECK(p.view().state == BugView::Done);
        p.begin("1", 1, 10, t0);
        p.ended();
        CHECK(p.view().state == BugView::Done);
    }
}

// 2. again with real engines: the joiner waits for RE7 to close, and gets the host role.
static void test_seed_review_host(const fs::path& tmp) {
    const uint64_t H = 76561198000000701ULL, J = H + 1;
    auto hub = std::make_shared<MockSteamHub>();
    auto line = std::make_shared<SlowLine>();
    const fs::path hg = seed_game_folder(tmp / "rhh"), jg = seed_game_folder(tmp / "rhj");
    CHECK(seed_put_in(hg, big_seed("902", 200)));
    const auto offer = seed_offer_of(hg);
    if (!offer) return;
    Engine h, j;
    Config a, c;
    a.data_dir = tmp / "rhhd";
    c.data_dir = tmp / "rhjd";
    a.mode = c.mode = Mode::Network;
    a.transport = Transport::SteamHost;
    c.transport = Transport::SteamJoin;
    a.peer_steam_id = J;
    c.peer_steam_id = H;
    a.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, H, "Hosty", line); };
    c.steam_api = [=] { return std::make_unique<SlowSteamApi>(hub, J, "Joy", line); };
    h.set_seed(note_of(installed_seed(hg, false)));
    h.set_seed_offer(offer);
    j.set_seed({"none", "", ""});
    std::string err;
    CHECK(h.start(a, err) && j.start(c, err) && seed_until([&] { return j.status().seed_get.offer != nullptr && h.status().can_give_host; }));
    SeedOffer other = *offer;  // the same id, another list: the click for it starts nothing
    other.files[0].sha = std::string(64, 'b');
    j.seed_get(other, jg / "reframework" / "data" / "re7mp_seedget");
    std::this_thread::sleep_for(milliseconds(500));
    CHECK(j.status().seed_get.doing == SeedDoing::Nothing);
    j.seed_get(*offer, jg / "reframework" / "data" / "re7mp_seedget");
    CHECK(seed_until([&] { return j.status().seed_get.doing == SeedDoing::Arrived; }));
    j.seed_get_doing(SeedDoing::WaitGame);
    CHECK(seed_until([&] { return j.status().seed_get.doing == SeedDoing::WaitGame; }));
    h.give_host();
    CHECK(seed_until([&] { return j.status().i_am_host && j.status().seed_get.doing == SeedDoing::Nothing && !j.status().seed_get.offer; }));
    h.stop();
    j.stop();
}

static void test_seed_share_all(const fs::path& tmp) {
    test_seed_review(tmp);
    test_seed_review_host(tmp);
    test_progress_bar();
    test_download_bar(tmp);
    test_seed_share(tmp);
    std::thread old([&] { test_seed_share_old(tmp); });  // (it mostly waits)
    test_seed_share_lobby(tmp);
    test_seed_share_pace(tmp);
    test_seed_share_tcp(tmp);
    test_bug_progress(tmp);
    old.join();
}
