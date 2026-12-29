// (13.129) The rank card (src/rank_card.hpp): each badge's condition, the file, the line for the others, and three launchers in a lobby, one of them without a card (as an older one is).
static CardFacts::Run card_run(int rank, int diff, int with = 8, bool together = true) { CardFacts::Run r; r.rank = rank, r.diff = diff, r.with = with, r.together = together; return r; }
static std::string card_won(RankCard& c, const CardFacts& f) { std::string s; for (const auto& k : c.take(f, "2026-12-29")) s += k + " "; return s; }

static void test_rank_card(const fs::path& tmp) {
    // the badges
    const auto won = [](CardFacts::Run r) { RankCard c; CardFacts f; f.runs = {r}; return card_won(c, f); };
    CHECK(won(card_run(0, 0)) == "fin " && won(card_run(1, 0)) == "fin two " && won(card_run(2, 2)) == "fin two ");
    CHECK(won(card_run(3, 0)) == "fin two " && won(card_run(3, 1)) == "fin two nig " && won(card_run(3, 2)) == "fin two nig mad ");
    CHECK(won(card_run(3, 2, 5)).empty() && won(card_run(3, 2, 8, false)).empty() && won(card_run(0, 0, 6)) == "fin ");  // too little of it together; alone at the end
    {
        RankCard c;
        CardFacts f;
        f.round = 6;
        CHECK(card_won(c, f).empty());  // her round, but she is not beaten yet
        f.round = 7;
        CHECK(card_won(c, f) == "e6 " && card_won(c, f).empty());
        f.round = 3;
        CHECK(card_won(c, f).empty() && c.round == 7);
        f.round = 27;
        CHECK(card_won(c, f) == "e11 e16 e21 e26 ");
        f.round = 30;
        CHECK(card_won(c, f) == "e30 " && c.points() == 1 + 1 + 2 + 2 + 4 + 4);
        c.together_s = 3599;
        CHECK(card_won(c, f).empty());
        c.together_s = 50 * 3600;
        CHECK(card_won(c, f) == "h1 h10 h50 ");
        f.speedrun_s = 5 * 3600;
        CHECK(card_won(c, f) == "sr ");
        f.speedrun_s = 4 * 3600 - 1;
        CHECK(card_won(c, f) == "sr4 ");
        f.runs = {card_run(3, 2)};
        c.together_s = 100 * 3600;
        card_won(c, f);
        CHECK(c.earned.size() == badges().size() && c.points() == 39 && rank_of(c.points()) == 4);
    }
    CHECK(rank_of(0) == 0 && rank_of(2) == 0 && rank_of(3) == 1 && rank_of(8) == 2 && rank_of(15) == 2 && rank_of(16) == 3 && rank_of(28) == 4);
    // what the script and the speedrun file say, also when it makes no sense
    {
        CardFacts f;
        read_script_facts("{\"about\":\"x\",\"round\":17,\"runs\":[{\"id\":\"1-2\",\"rank\":3,\"diff\":2,\"with\":7,\"together\":true,\"at\":1},{\"rank\":99,\"diff\":-4,\"with\":\"8\"}]}", f);
        CHECK(f.round == 17 && f.runs.size() == 2 && f.runs[0].rank == 3 && f.runs[0].with == 7 && f.runs[0].together && f.runs[1].rank == 0 && f.runs[1].with == 0 && !f.runs[1].together);
        read_script_facts("{\"round\":-5,\"runs\":{}}", f);
        read_script_facts("{\"round\":1e30", f);
        read_script_facts("", f);
        CHECK(f.round == 17 && f.runs.size() == 2);
        read_speedruns("{\"best\":{\"2 players, Normal\":{\"splits\":[1,2,3,4,5,6,7,15000.5],\"date\":\"x\"},\"b\":{\"splits\":[1,2,3]},\"c\":{\"splits\":[1,2,3,4,5,6,7,20000]}},\"run\":{\"splits\":[1]}}", f);
        CHECK(std::fabs(f.speedrun_s - 15000.5) < 0.01);
        read_speedruns("{\"best\":[]}", f);
        read_speedruns("nonsense", f);
        CHECK(std::fabs(f.speedrun_s - 15000.5) < 0.01);
    }
    // wearing them
    RankCard c;
    c.earned = {{"fin", "a"}, {"e6", "b"}, {"h1", "c"}, {"sr", "d"}};
    CHECK(!c.toggle("mad") && !c.toggle("nothing") && c.toggle("fin") && c.toggle("e6") && c.toggle("h1") && !c.toggle("sr") && c.toggle("e6") && c.toggle("sr"));
    CHECK((c.worn == std::vector<std::string>{"fin", "h1", "sr"}));
    // a label's line
    CHECK(clean_tape_line("do | not\trewind") == "do | notrewind" && clean_tape_line(std::string(60, 'a')).size() == kTapeLineMax && clean_tape_line("\xff\xfe").empty());
    CHECK(clean_tape_line("a\xE2\x80\xAE" "b\xE2\x80\x8B" "c") == "abc");  // (right-to-left override, zero width space)
    std::string wide;
    for (int i = 0; i < 30; ++i) wide += "\xF0\x9F\x93\xBC";
    CHECK(clean_tape_line(wide).size() == 4 * kTapeLineMax);
    // the line for the others: the longest there can be still fits into a message
    c.together_s = 9.0e9, c.round = 100000, c.worn = {"h100", "h50", "e26"}, c.earned["h100"] = c.earned["h50"] = c.earned["e26"] = "x";
    c.tape = {0x1B2A24, 0xE4EFD8, 0x3E9B63, 0x8B3A2E, clean_tape_line(wide)};
    const std::string text = card_text(18446744073709551615ull, c.shown());
    CHECK(text.size() <= kMaxPayloadBytes && valid_payload(text));
    uint64_t id = 0;
    ShownCard s;
    CHECK(parse_card(text, id, s) && id == 18446744073709551615ull && s == c.shown() && s.have);
    CHECK(parse_card("card|1|7|2|90|12|e6,zz9,e6,h1|0A0A0CEFE7D0F0982E5A3F2C|a|b", id, s) && id == 7 && s.rank == 2 && s.minutes == 90 && (s.worn == std::vector<std::string>{"e6", "h1"}) && s.tape.line == "a|b");
    CHECK(parse_card("card|1|7|0|0|0||0A0A0CEFE7D0F0982E5A3F2C|", id, s) && s.worn.empty() && s.tape == Tape{});
    for (const char* bad : {"", "card|1|", "card|2|7|0|0|0||0A0A0CEFE7D0F0982E5A3F2C|", "card|1|0|0|0|0||0A0A0CEFE7D0F0982E5A3F2C|", "card|1|7|5|0|0||0A0A0CEFE7D0F0982E5A3F2C|", "card|1|7|0|-1|0||0A0A0CEFE7D0F0982E5A3F2C|",
                            "card|1|7|0|0|0||0A0A0CEFE7D0F0982E5A3F2|", "card|1|7|0|0|0||0A0A0CEFE7D0F0982E5A3FXX|", "card|1|7|0|0|0|", "hours|1|7|90"})
        CHECK(!parse_card(bad, id, s));
    // the file: kept, damaged, edited
    const fs::path file = tmp / "card" / "re7mp_card.json";
    fs::create_directories(file.parent_path());
    RankCard r;
    CHECK(load_card(file, r) == CardLoad::New);
    c.saved = {c.tape, {1, 2, 3, 4, "quote \" and \\ back"}, Tape{}};
    c.speedrun_s = 15000.5;
    CHECK(save_card(file, c) && load_card(file, r) == CardLoad::Good);
    CHECK(r.earned == c.earned && r.together_s == c.together_s && r.round == c.round && r.worn == c.worn && r.tape == c.tape && r.saved == c.saved && std::fabs(r.speedrun_s - c.speedrun_s) < 0.01);
    c.together_s = 7200;
    CHECK(save_card(file, c) && load_card(file, r) == CardLoad::Good && r.together_s == 7200);
    std::string t = card_read(file);
    t.replace(t.find("\"together_s\":7200"), 17, "\"together_s\":9999");
    write_text(file, t);
    CHECK(load_card(file, r) == CardLoad::FromBackup && r.together_s > 1.0e9);  // edited by hand: the last good copy
    write_text(file, card_file_text(c).substr(0, 200));
    CHECK(load_card(file, r) == CardLoad::FromBackup);
    CHECK(save_card(file, r) && load_card(file, r) == CardLoad::Good && parse_card_file(card_read(card_bak(file)), r));  // (the damaged one did not become the copy)
    write_text(file, "x");
    write_text(card_bak(file), "y");
    CHECK(load_card(file, r) == CardLoad::Lost);
}

static void test_card_lobby(const fs::path& tmp) {
    const uint64_t H = 76561198000000101ULL, J1 = 76561198000000102ULL, J2 = 76561198000000103ULL;
    auto hub = std::make_shared<MockSteamHub>();
    Engine h, j1, j2;
    Config ch, c1, c2;
    ch.data_dir = tmp / "cardh", c1.data_dir = tmp / "cardj1", c2.data_dir = tmp / "cardj2";
    ch.mode = c1.mode = c2.mode = Mode::Network;
    ch.transport = Transport::SteamHost, ch.lobby4 = true;
    c1.transport = c2.transport = Transport::SteamJoin;
    c1.peer_steam_id = c2.peer_steam_id = H;
    ch.steam_api = [hub, H] { return std::make_unique<MockSteamApi>(hub, H, "Hosty"); };
    c1.steam_api = [hub, J1] { return std::make_unique<MockSteamApi>(hub, J1, "Joy"); };
    c2.steam_api = [hub, J2] { return std::make_unique<MockSteamApi>(hub, J2, "Kai"); };
    ch.name = "Hosty", c1.name = "Joy", c2.name = "Kai";
    {
        std::lock_guard<std::mutex> g(hub->mu);
        hub->names[J1] = "Joy";
        hub->names[J2] = "Kai";
    }
    const auto card = [](int rank, const char* line) { ShownCard c; c.have = true, c.rank = rank, c.worn = {"e6"}, c.tape.line = line, c.tape.body = 0x5A1D1D; return c; };
    h.set_card(card(1, "the host's"));
    j2.set_card(card(3, "Kai's"));  // Joy has none, as an older launcher
    std::string err;
    CHECK(h.start(ch, err) && j1.start(c1, err));
    std::this_thread::sleep_for(milliseconds(300));
    CHECK(j2.start(c2, err));
    std::thread g1([&] { fake_game(ch.data_dir, 10.0, 10.0, 12000); });
    std::thread g2([&] { fake_game(c1.data_dir, -50.0, 70.0, 12000); });
    std::thread g3([&] { fake_game(c2.data_dir, 200.0, -30.0, 12000); });
    const auto line = [](const Engine& e, const char* name) {  // what this launcher shows on that player's tape; "-" = the plain one
        const Status st = e.status();
        for (size_t i = 0; i < st.lobby_rows.size(); ++i)
            if (st.lobby_rows[i].compare(0, std::string(name).size(), name) == 0) return st.lobby_cards.size() == st.lobby_rows.size() && st.lobby_cards[i].have ? st.lobby_cards[i].tape.line : std::string("-");
        return std::string("nobody");
    };
    const auto all_see = [&](const char* kai) {
        for (const Engine* e : {&h, &j1, &j2}) if (line(*e, "Hosty") != "the host's" || line(*e, "Kai") != kai || line(*e, "Joy") != "-") return false;
        return true;
    };
    const auto until = [&](const std::function<bool()>& f) { for (int i = 0; i < 100; ++i) { if (f()) return true; std::this_thread::sleep_for(milliseconds(100)); } return false; };
    CHECK(until([&] { return all_see("Kai's"); }));  // player 3's reaches player 2 through the host
    j2.set_card(card(3, "a new one"));
    CHECK(until([&] { return all_see("a new one"); }));
    g1.join(), g2.join(), g3.join();
    h.stop(), j1.stop(), j2.stop();
}
