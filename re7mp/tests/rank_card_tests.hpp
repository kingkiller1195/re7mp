#include "../src/steam_trophies.hpp"  // (13.185)
#include "../src/title_tape.hpp"  // (13.185)
// (13.129) The rank card (src/rank_card.hpp): each badge's condition, the file, the line for the others, and three launchers in a lobby, one of them without a card (as an older one is).
// (13.130) A game played in front of the launcher, one look a second (`go`), as the window's timer does it.
struct CardPlay {
    RankCard c;
    CardFacts f;
    RankCard::Now n;
    std::vector<std::string> why;
    std::string got;
    CardPlay() { n.game = n.together = true, f.folder = true; }
    void go(double seconds = 1, double step = 1) { for (double s = 0; s < seconds; s += step) { n.t += step; for (const auto& k : c.watch(f, n, "2026-12-29", &why)) got += k + " "; } }
    void rounds(int from, int to, double each = 60) { for (int r = from; r <= to; ++r) f.live.round = r, go(each); }
    std::string id = "100-1";  // (13.157) a run taken up later is "L<part>-..."
    void run(int from, int to, int rank, int diff, double each = 600) {  // parts from+1 to `to` go by; at 8 the script says how the run counts
        f.live.id = id, f.live.k = from, go(5);
        for (int k = from + 1; k <= to; ++k) {
            go(each, 5);
            f.live.k = k;
            if (k == 8) { CardFacts::Run r; r.id = id, r.rank = rank, r.diff = diff, r.with = 8, r.together = true; f.runs.push_back(r); }
            go(5);
        }
    }
    void restart() { std::string t = card_file_text(c); c = RankCard{}; parse_card_file(t, c); }  // the launcher closed and opened
};

// (13.142) Resident Evil 8 played in front of the launcher: the file of croissant's mod as it writes it, every 10 s, and one look a second
struct VillagePlay {
    RankCard c;
    std::map<std::string, double> together;
    std::string events, got, chapter;
    std::vector<std::string> why;
    double t = 1000, run = 77, beat = 1, difficulty = 1948795948.0;
    int n = 0;
    bool game = true, open = true;
    std::string file() const {
        std::string s = "{\"format\":1,\"mod\":\"0.8.4\",\"run\":" + std::to_string((long long)run) + ",\"beat\":" + std::to_string((long long)beat) + ",\"t\":5,\"friends\":1,\"playing\":true,\"chapter\":\"" + chapter + "\",\"difficulty\":" + std::to_string((long long)difficulty) + ",\"together\":{";
        for (const auto& x : together) s += (s.back() == '{' ? "\"" : ",\"") + x.first + "\":" + std::to_string((long long)x.second);
        return s + "},\"alone\":{},\"events\":[" + events + "]}";
    }
    void look() {
        if (!open) return;
        Re8Facts f;
        read_re8_facts(file(), f);
        bool news = false;
        for (const auto& k : c.watch_re8(f, t, game, "2026-12-30", news, &why)) got += k + " ";
    }
    void play(const std::string& ch, double seconds, bool with = true) { chapter = ch; for (double s = 0; s < seconds; s += 10) { t += 10, beat += 1; if (with) together[ch] += 10; look(); } }
    void story(int chapters, double each) { static const char* k[] = {"Chapter2_1", "Chapter2_2", "Chapter2_3", "Chapter2_5", "Chapter2_7", "Chapter3_1", "Chapter3_2"}; for (int i = 7 - chapters; i < 7; ++i) play(k[i], each); }
    void done(const std::string& what, int friends = 1, int seen = 0, const std::string& more = "", double with_s = 600) {
        events += (events.empty() ? "" : ",") + ("{\"n\":" + std::to_string(++n)) + ",\"t\":" + std::to_string((long long)t) + ",\"what\":\"" + what + "\",\"seen\":" + std::to_string(seen) + ",\"friends\":" + std::to_string(friends) + ",\"together_s\":" + std::to_string((long long)with_s) + more + "}";
        t += 1, beat += 1, look();
    }
    void over() { done("story", 1, 0, ",\"difficulty\":" + std::to_string((long long)difficulty)); }
};
static void test_village_badges() {
    const double hard = 4054003385.0, vos = 3214231311.0;
    const auto won = [](double d) { VillagePlay p; p.difficulty = d; p.look(); p.story(7, 600); p.over(); return p.got; };
    CHECK(won(1948795948.0) == "vfin " && won(0) == "vfin " && won(hard) == "vfin vhard " && won(vos) == "vfin vhard vos ");
    { VillagePlay p; p.look(); p.story(2, 3000); p.over(); CHECK(p.got.empty() && p.why.size() == 1); }             // joined for the last two chapters
    { VillagePlay p; p.look(); p.story(7, 100); p.over(); CHECK(p.got.empty()); }                                    // seven chapters in twelve minutes
    { VillagePlay p; p.look(); p.story(7, 600); p.done("story", 0); CHECK(p.got.empty() && p.why.size() == 1); }     // the friend had left
    { VillagePlay p; p.story(7, 600); p.over(); p.c = RankCard{}; for (int i = 0; i < 50; ++i) p.t += 1, p.beat += 1, p.look(); CHECK(p.got == "vfin " && p.c.earned.empty()); }  // opened after the end: nothing
    { VillagePlay p; p.game = false; p.story(7, 600); p.over(); CHECK(p.got.empty() && p.c.re8.empty()); }           // RE8 does not run: an old file
    { VillagePlay p; p.look(); for (const char* k : {"Chapter2_1", "Chapter2_2", "Chapter2_3", "Chapter3_1", "Chapter3_2"}) p.together[k] = 90000; p.beat += 1, p.t += 1, p.look(); p.over(); CHECK(p.got.empty()); }  // numbers typed into the file
    {   // easy until the last chapters, then Hardcore
        VillagePlay p;
        p.look(), p.story(7, 600), p.difficulty = hard, p.play("Chapter3_2", 600), p.over();
        CHECK(p.got == "vfin ");
    }
    {   // over days: the launcher and RE8 started again; what was played without the launcher does not count
        VillagePlay p;
        p.difficulty = hard, p.look(), p.play("Chapter2_1", 900), p.play("Chapter2_2", 900);
        std::string text = card_file_text(p.c);
        p.c = RankCard{};
        CHECK(parse_card_file(text, p.c) && p.c.re8.size() == 2 && p.c.re8["Chapter2_1"][1] > 800 && p.c.re8["Chapter2_1"][0] == 0);
        p.run = 78, p.beat = 1, p.together.clear(), p.look();
        p.open = false, p.play("Chapter2_3", 900), p.open = true, p.look();
        p.play("Chapter2_5", 600), p.play("Chapter3_1", 600), p.play("Chapter3_2", 600), p.over();
        CHECK(p.got == "vfin vhard ");
    }
    { VillagePlay p; p.look(); p.play("Chapter10_1", 800); p.play("Chapter10_2", 800); p.play("Chapter10_5", 800); p.done("rose"); CHECK(p.got == "vrose "); }
    { VillagePlay p; p.look(); p.play("Chapter10_5", 3000); p.done("rose"); p.done("story"); CHECK(p.got.empty()); }
    const std::string lost = ",\"stage\":3,\"rank\":\"C\",\"game_over\":true", fine = ",\"stage\":3,\"rank\":\"S\",\"game_over\":false";
    { VillagePlay p; p.look(); p.done("mercenaries", 1, 0, lost); p.done("mercenaries", 0, 0, fine); p.done("mercenaries", 1, 0, fine, 20); p.done("mercenaries"); CHECK(p.got.empty()); p.done("mercenaries", 1, 0, fine); CHECK(p.got == "vmerc "); }
    {   // the witness comes later; and not from a word that was meant for a finish shortly before
        VillagePlay p;
        p.look(), p.done("mercenaries", 1, 0, fine);
        CHECK(p.c.confirmed.empty());
        p.events.replace(p.events.find("\"seen\":0"), 8, "\"seen\":1"), p.beat += 1, p.look();
        CHECK(p.c.confirmed.count("vmerc") == 1);
        VillagePlay q;
        q.look(), q.done("mercenaries", 0, 1, fine), q.done("mercenaries", 1, 1, fine);
        CHECK(q.got == "vmerc " && q.c.confirmed.empty());
    }
    {   // half a file, a strange file: the watch goes on afterwards
        VillagePlay p;
        p.look(), p.story(7, 600);
        Re8Facts f;
        bool news = false;
        CHECK(!read_re8_facts(p.file().substr(0, 90), f) && !read_re8_facts("", f) && !read_re8_facts("[]", f) && !read_re8_facts("{\"format\":2,\"run\":1,\"beat\":1}", f) && !f.ok);
        CHECK(read_re8_facts("{\"format\":1,\"run\":1,\"beat\":1,\"together\":[],\"events\":{},\"difficulty\":\"x\"}", f) && f.events.empty());
        CHECK(p.c.watch_re8(Re8Facts{}, p.t, true, "x", news).empty() && !news);
        p.over();
        CHECK(p.got == "vfin ");
    }
}

// (13.143) the whole profile: days, the line for the others, and what must not be believed
static void test_profile() {
    CHECK(day_number("2020-01-01") == 0 && day_number("2020-01-02") == 1 && day_number("2020-03-01") == 60 && day_number("2026-12-30") == 2555 && day_number("x") == 0 && day_number("2026-13-01") == 0 && day_number("2019-12-31") == 0);
    CHECK(day_words(0).empty() && day_words(1) == "2 Jan 2020" && day_words(59) == "29 Feb 2020" && day_words(60) == "1 Mar 2020" && day_words(2555) == "30 Dec 2026" && day_words(2556) == "31 Dec 2026" && day_words(2557) == "1 Jan 2027");
    std::set<char> codes;
    for (const auto& b : badges()) CHECK(codes.insert(b.code).second);
    RankCard c;
    for (int i = 0; i < kTeamBadges; ++i) c.earned[badges()[static_cast<size_t>(i)].key] = "2026-12-30", c.confirmed.insert(badges()[static_cast<size_t>(i)].key);  // (13.149: the others have their own message)
    c.speedrun_s = 999999;
    const ShownProfile p = c.profile("jack_unmasked_and_mo");  // the longest there can be
    const std::string text = profile_text(18446744073709551615ull, p);
    CHECK(text.size() <= kMaxPayloadBytes && valid_payload(text));
    uint64_t id = 0;
    ShownProfile q;
    CHECK(p.have_sticks && parse_profile(text, id, q) && !q.have_sticks);
    q.have_sticks = true;  // (13.147: in a message of their own)
    CHECK(id == 18446744073709551615ull && q == p && q.got.size() == static_cast<size_t>(kTeamBadges) && q.points() == c.points() && q.find("fin")->day == 2555 && q.find("fin")->seen);
    RankCard few;
    few.earned = {{"vos", "2026-12-29"}, {"fin", "nonsense"}};
    CHECK(parse_profile(profile_text(7, few.profile("mia")), id, q) && id == 7 && q.got.size() == 2 && q.got[0].key == "fin" && q.got[0].day == 0 && q.got[1].key == "vos" && !q.got[1].seen && q.points() == 5 && q.speedrun_s == 0 && q.character == "mia" && !q.find("nig"));
    CHECK(parse_profile("prof|1|7|0||", id, q) && q.have && q.got.empty() && parse_profile("prof|1|7|0||~001a001a002*", id, q) && q.got.size() == 1 && q.got[0].day == 1);  // a badge of a newer launcher; the same one twice
    for (const char* bad : {"", "prof|1|", "prof|2|7|0||", "prof|1|0|0||", "prof|1|7|9999999||", "prof|1|7|0|../x|", "prof|1|7|0||a00", "prof|1|7|0||a0-1", "prof|1|7|0"}) CHECK(!parse_profile(bad, id, q));
}

// (13.147) stickers with their places: who may wear them, the line for the others, the file, and files and launchers from before
static void test_creators() {  // (13.148) both have everything; what was earned keeps its day; without the pass it is gone again
    CHECK(pass_is_creator(1) && pass_is_creator(2) && !pass_is_creator(kPassTester) && !pass_is_creator(0) && std::string(pass_title(kPassTester)) == "Tester");  // (13.152)
    { RankCard t; t.creator = kPassTester, t.tape.finish = kFinishMaster; CHECK(t.shown().tape.finish == 0); t.tape.finish = 6; CHECK(t.shown().tape.finish == 6); }  // every finish but the Master tape
    for (const int kind : {1, 2, 3}) {
        RankCard c;
        c.earned["fin"] = "2026-12-30", c.creator = kind;
        CHECK(c.points() == 1 && c.shown_points() == 88 && rank_of(c.shown_points()) == kRanks - 1 && c.toggle("mad") && c.toggle("vos") && c.toggle("fin") && !c.toggle("e6"));
        const ShownProfile p = c.profile("mia");
        CHECK(static_cast<int>(p.got.size()) == badges_there_are() && p.points() == 88 && p.find("fin")->day == 2555 && p.find("mad")->day == 0 && !p.find("mad")->seen);
        for (int i = 1; i < static_cast<int>(stickers().size()); ++i) CHECK(c.may_wear(i));
        RankCard r;
        CHECK(parse_card_file(card_file_text(c), r) && r.worn == c.worn && r.earned.size() == 1 && r.shown().worn == std::vector<std::string>{"fin"} && r.profile("mia").got.size() == 1 && r.shown_points() == 1);
        r.creator = kind;
        CHECK(r.shown().worn == c.worn);
    }
}
static void test_trophies() {  // (13.185) RE7's achievements on Steam: Steam's own file, the line for the others
    const std::string map = R"("[[418370,[[\"ACHIEVEMENT_01\",{\"strName\":\"One\"}],[\"ACHIEVEMENT_02\",{\"strName\":\"Two\"}],[\"ACHIEVEMENT_58\",{\"strName\":\"Last\"}]]]]")";
    const auto file = [&](int got, int total, const char* open) {
        return std::string(R"([["achievements",{"data":{"vecHighlight":[{"strID":"ACHIEVEMENT_02","strName":"Two","bAchieved":true}],"vecUnachieved":[)") + open + R"(],"vecAchievedHidden":[],"nTotal":)" + std::to_string(total) +
               R"(,"nAchieved":)" + std::to_string(got) + R"(}}],["achievementmap",{"data":)" + map + R"(}],["other",{"x":1}]])";
    };
    std::map<int, std::string> names;
    Trophies t = read_trophies(file(2, 3, R"({"strID":"ACHIEVEMENT_01","strName":"One","bAchieved":false})"), &names);
    CHECK(t.got == 2 && t.total == 3 && t.mask == 6 && names.size() == 3 && names[58] == "Last");  // the open ones are all there: the rest is done
    t = read_trophies(file(1, 3, R"({"strID":"ACHIEVEMENT_01","bAchieved":false})"));
    CHECK(t.got == 1 && t.mask == 2);  // not all: only what is said
    const std::string schema("x\1name\0ACHIEVEMENT_07\0\0display\0\0name\0\1english\0Seven\0\1german\0Sieben\0\1name\0ACHIEVEMENT_08\0\0display\0\0name\0\1english\0Eight\0", 118);
    {   // (13.187) every achievement that is done, from Steam's two files
        const auto k = [](char type, const char* name) { return std::string(1, type) + name + std::string(1, '\0'); };
        const std::string e(1, '\x08'), num("\1\2\3\4", 4);
        const auto bit = [&](const char* no, const char* id) { return k(0, no) + k(1, "name") + id + std::string(1, '\0') + k(2, "bit") + num + e; };
        const std::string sch = k(0, "418370") + k(0, "stats") + k(0, "3") + k(0, "bits") + bit("8", "ACHIEVEMENT_02") + bit("9", "ACHIEVEMENT_58") + e + e + k(0, "4") + k(0, "bits") + bit("8", "ACHIEVEMENT_07") + e + e + e + e + e;
        const std::string st = k(0, "cache") + k(2, "crc") + num + k(0, "3") + k(2, "data") + num + k(0, "AchievementTimes") + k(2, "9") + num + e + e + k(0, "4") + k(0, "AchievementTimes") + k(2, "8") + num + k(2, "11") + num + e + e + e + e;
        CHECK(read_trophy_times(sch, st) == ((1ull << 57) | (1ull << 6)) && read_trophy_times(sch, "") == 0 && read_trophy_times("", st) == 0);
        for (size_t n = 0; n < st.size(); ++n) read_trophy_times(sch.substr(0, n), st.substr(0, n));  // cut anywhere: no crash
    }
    read_trophy_names(schema, names);
    CHECK(names.size() == 5 && names[7] == "Seven" && names[8] == "Eight");
    CHECK(read_trophies("").got == -1 && read_trophies("[1,2]").got == -1 && read_trophies(file(9, 3, "")).got == -1);
    uint64_t id = 0;
    Trophies q;
    t = {53, 58, 0x3FFFFFFFFFFFFFFull};
    CHECK(parse_trophies(trophies_text(18446744073709551615ull, t), id, q) && id == 18446744073709551615ull && q == t);
    for (const char* bad : {"", "ach|1|", "ach|1|7|5|3|f", "ach|1|0|1|3|f", "ach|1|7|1|3|", "ach|1|7|1|3|xyz", "ach|2|7|1|3|f", "ach|1|7|1|3|11111111111111111"}) CHECK(!parse_trophies(bad, id, q));
}
static void test_title_tape() {  // (13.185) a picture as rectangles: whole, in its colours, never more than allowed
    std::vector<uint32_t> px(40 * 20, 0xFF102030u);
    for (int y = 5; y < 10; ++y) for (int x = 10; x < 20; ++x) px[static_cast<size_t>(y) * 40 + x] = 0xFFF0E0D0u;
    px[0] = 0;  // seen through: left out
    const PackedPicture p = pack_picture_at(px, 40, 20, 4);
    CHECK(p.w == 40 && p.h == 20 && p.data.size() == static_cast<size_t>(p.rects) * 13 && p.rects <= 7);
    const auto num = [&](size_t at, int n) { int v = 0; for (int i = 0; i < n; ++i) v = v << 6 | static_cast<int>(std::string(pack_letters()).find(p.data[at + static_cast<size_t>(i)])); return v; };
    std::vector<int> back(px.size(), -1);
    for (size_t at = 0; at < p.data.size(); at += 13) for (int y = num(at + 2, 2), y1 = y + num(at + 6, 2); y < y1; ++y) for (int x = num(at, 2), x1 = x + num(at + 4, 2); x < x1; ++x) { int& b = back[static_cast<size_t>(y) * 40 + x]; CHECK(b == -1); b = num(at + 8, 4); }
    for (size_t i = 0; i < px.size(); ++i) CHECK(back[i] == (px[i] >> 24 ? static_cast<int>(px[i] & 0xFFFFFFu) : -1));
    for (size_t i = 0; i < px.size(); ++i) px[i] = 0xFF000000u | static_cast<uint32_t>((i * 2654435761u) & 0xFFFFFFu);
    CHECK(pack_picture(px, 40, 20, 300).rects <= 800 && pack_picture(px, 40, 20, 300).data.size() % 13 == 0);
}
static void test_more_badges() {  // (13.149) together, the DLCs, 21
    std::set<char> codes;
    for (const auto& b : badges()) codes.insert(b.code);
    CHECK(codes.size() == badges().size() && badges().size() == 43 && badges_there_are() == 38 && badge_at("rev") == kTeamBadges && badge_at("t21w") == kVersusBadges);
    struct Play {
        RankCard c;
        CardFacts f;
        RankCard::Now n;
        std::string got;
        std::vector<std::string> why;
        Play() { n.game = n.together = true, n.t = 100; }
        void go(int s) { for (int i = 0; i < s; ++i) { n.t += 1; for (const auto& k : c.watch(f, n, "2026-12-30", &why)) got += k + " "; } }
        void in(const char* ep, bool both, int s) { f.live.ep = ep, f.live.both = both, go(s), f.live.ep.clear(), f.live.both = false; }
        void end(const char* ep, bool both = true) { f.eps.push_back({f.eps.empty() ? 1 : f.eps.back().n + 1, ep, both}), go(2); }
    };
    { Play p; p.f.eps = {{4, "nah", true}}, p.f.helped = 9, p.f.won21 = p.f.exact21 = 3; p.go(5); CHECK(p.got.empty() && p.why.empty() && p.c.helped == 0); }  // what was there before
    { Play p; p.go(1), p.in("bed", true, 400), p.end("bed"); CHECK(p.got == "dbed " && p.c.can_confirm() == std::vector<std::string>{"dbed"}); }
    { Play p; p.go(1), p.in("bed", true, 100), p.in("", false, 20), p.in("bed", true, 250), p.end("bed"); CHECK(p.got == "dbed "); }                                     // a load in between
    { Play p; p.go(1), p.in("bed", true, 100), p.end("bed"); CHECK(p.got.empty() && p.why.size() == 1); }                                                                  // too short
    { Play p; p.go(1), p.in("bed", false, 400), p.end("bed", false); CHECK(p.got.empty() && p.why.size() == 1); }                                                          // alone
    { Play p; p.go(1), p.in("nma", true, 400), p.end("nma"); CHECK(p.got == "dnma "); p.in("nte", true, 400), p.end("nte"); CHECK(p.got == "dnma dnte "); }  // (13.185)
    { Play p; p.go(1), p.in("nma", true, 400), p.end("nte"); CHECK(p.got.empty()); }
    { Play p; p.go(1), p.in("bed", true, 400), p.end("dau"); CHECK(p.got.empty()); }                                                                                      // another one ended
    { Play p; p.n.together = false; p.go(1), p.in("bed", true, 400), p.end("bed"); CHECK(p.got.empty()); }                                                                 // the launcher saw no second player
    { Play p; p.go(1), p.in("bir", true, 90), p.end("bir"); for (const char* e : {"bed", "dau", "emd", "nah"}) p.in(e, true, 400), p.end(e); CHECK(p.got == "dbir dbed ddau demd dnah "); p.in("eoz", true, 400), p.end("eoz"); CHECK(p.got.find("deoz dall ") != std::string::npos); }
    { Play p; p.go(1), p.f.helped = 1, p.go(1); CHECK(p.got == "rev " && p.c.helped == 1); for (int i = 0; i < 24; ++i) ++p.f.helped, p.go(1); CHECK(p.got == "rev rev25 " && p.c.helped == 25);
        RankCard r; CHECK(parse_card_file(card_file_text(p.c), r) && r.helped == 25 && r.earned == p.c.earned); }
    { Play p; p.go(1), p.f.won21 = 1, p.go(1); CHECK(p.got == "t21w "); p.f.exact21 = p.f.clean21 = 1, p.f.won21 = 2, p.go(1); CHECK(p.got == "t21w t21c t21x "); }
    {   // (13.187) RE7's achievements on Steam, worn like badges
        CHECK(steam_badge("s1") == 1 && steam_badge("s58") == 58 && steam_badge("s64") == 64 && steam_badge("a1") == 101 && steam_badge("a56") == 156 && steam_badge("a65") == 0 && steam_key(156) == "a56" && steam_key(7) == "s7");
        for (const auto& b : badges()) CHECK(steam_badge(b.key) == 0);
        for (const char* k : {"s0", "s65", "s", "sr", "s1x", "s100", "S1", "x1", "", "s01"}) CHECK(steam_badge(k) == 0);
        RankCard c; c.steam = 1ull << 11; c.earned["fin"] = "x";
        CHECK(c.toggle("s12") && !c.toggle("s13") && c.toggle("fin") && c.points() == 1 && c.shown().worn == (std::vector<std::string>{"s12", "fin"}));
        uint64_t id = 0; ShownCard s; CHECK(parse_card(card_text(7, c.shown()), id, s) && s.worn == c.shown().worn);
        RankCard r; CHECK(parse_card_file(card_file_text(c), r) && r.wears("s12") && r.shown().worn == std::vector<std::string>{"fin"});  // (not known yet who has what: kept, not shown)
        r.steam = c.steam; CHECK(r.shown().worn.size() == 2);
    }
    {   // (13.187) the characters
        int locked = 0;
        for (const auto& c : character_choices()) { bool found = false; for (const auto& u : character_unlocks()) found = found || std::string(u.character) == c.key; CHECK(found == (c.locked != nullptr)); locked += found; }
        CHECK(locked == 13);
        const auto dlc = [](const char* ep, int rank, int diff, int s, bool both = true) {
            Play p; p.go(1), p.in(ep, true, 400);
            p.f.eps.push_back({1, ep, both, rank, diff, s}), p.go(2);
            RankCard r; CHECK(parse_card_file(card_file_text(p.c), r) && r.opened == p.c.opened && r.open_characters(false) == p.c.open_characters(false));
            return p.c.open_characters(false);
        };
        CHECK(dlc("dau", 0, 0, 0) == "jack_before marguerite_before lucas_before");
        CHECK(dlc("nah", 0, 0, 4000) == "lucas_nah" && dlc("nah", 1, 1, 4000) == "lucas_nah");
        CHECK(dlc("nah", 1, 2, 4000) == "lucas_nah molded_white_fat" && dlc("nah", 2, 1, 4000) == "lucas_nah molded_white");
        CHECK(dlc("nah", 2, 2, 4000) == "lucas_nah molded_white molded_white_fat" && dlc("nah", 3, 1, 4000) == "lucas_nah molded_white");
        CHECK(dlc("nah", 3, 2, 4000) == "lucas_nah molded_white molded_white_fat lucas_mutated");
        CHECK(dlc("nah", 3, 2, 300) == "lucas_nah");  // a save just before the end
        CHECK(dlc("eoz", 1, 2, 4000) == "molded_swamp" && dlc("eoz", 2, 0, 4000) == "molded_swamp swamp_man" && dlc("eoz", 3, 2, 4000, false).empty());
        Play p; p.f.rounds21 = 4, p.go(3); CHECK(p.c.opened.empty()); ++p.f.rounds21, p.go(1); CHECK(p.c.opens("hoffman") && p.got.empty() && !p.c.opens("mia") && !p.c.opens("molded"));
        Play q; q.n.together = false, q.go(2), ++q.f.rounds21, q.go(1); CHECK(q.c.opened.empty());
        RankCard old; old.earned["mad"] = old.earned["t21w"] = "x"; CHECK(old.open_characters(false) == "molded_fat hoffman" && old.open_characters(true).size() > 100);
    }
    {   // the file of the script
        CardFacts f;
        read_script_facts(R"({"round":0,"runs":[{"id":"1-2","rank":3,"diff":2,"with":8,"together":true,"players":4,"seed":true,"falls":0},{"id":"1-3","falls":-1}],"live":{"ep":"bed","both":true},"eps":[{"n":1,"key":"bir","both":true},{"n":"x"},{"n":2,"key":"zzz"}],"helped":3,"duel":{"won":2,"clean":1,"exact":4}})", f);
        CHECK(f.runs.size() == 2 && f.runs[0].players == 4 && f.runs[0].seed && f.runs[0].falls == 0 && f.runs[1].falls == -1 && !f.runs[1].seed && f.runs[1].players == 2);
        CHECK(f.live.ep == "bed" && f.live.both && f.eps.size() == 2 && f.eps[0].key == "bir" && f.eps[0].both && !f.eps[1].both && f.helped == 3 && f.won21 == 2 && f.clean21 == 1 && f.exact21 == 4);
    }
    {   // both halves of a full profile fit, come by themselves and in any order; nobody can send one that is still to come
        RankCard c;
        for (const auto& b : badges()) if (!b.later) c.earned[b.key] = "2026-12-30", c.confirmed.insert(b.key);
        const ShownProfile p = c.profile("zoe_infected");
        const uint64_t me = 18446744073709551615ull;
        uint64_t id = 0;
        ShownProfile q, late;
        std::vector<ShownProfile::Got> more;
        CHECK(parse_profile(profile_text(me, p), id, q) && id == me && q.got.size() == 21 && parse_profile_more(profile_more_text(me, p), id, more) && id == me && more.size() == 17);
        take_half(late.got, more, true), take_half(late.got, q.got, false), take_half(q.got, more, true);
        CHECK(q.got == p.got && late.got == p.got && q.points() == p.points());
        CHECK(parse_profile_more("pro2|1|7|", id, more) && more.empty() && parse_profile_more("pro2|1|7|K001a001v001*", id, more) && more.size() == 1 && more[0].key == "rev" && more[0].seen);
        for (const char* bad : {"pro2|1|", "pro2|1|0|", "pro2|1|7|v00", "pro2|1|7|v0!1", "prof|1|7|v001"}) CHECK(!parse_profile_more(bad, id, more));
        RankCard k;
        k.creator = 1;
        CHECK(!k.has("vs1") && !k.toggle("vs1") && k.has("t21c") && k.toggle("t21c"));
    }
}
static void test_sticks() {
    test_creators();
    test_trophies();
    test_title_tape();
    test_more_badges();
    CHECK(stickers().size() == 33 && stickers()[9].badge == nullptr);
    for (size_t i = 1; i < stickers().size(); ++i) CHECK((i >= 21) == (stickers()[i].badge != nullptr) && (i < 21 || badge_at(stickers()[i].badge) >= kRe7Badges) && std::string(stickers()[i].name).size() <= 14);
    RankCard c;
    c.tape.sticks = {{17, 100, 200, 350}, {21, 500, 500, 0}, {9, 900, 800, 10}, {1, 1, 1, 1}};
    CHECK(c.shown().tape.sticks.empty() && c.shown().tape.sticker == 0);  // nothing earned
    c.earned["vfin"] = "2026-12-30";
    CHECK((c.shown().tape.sticks == std::vector<Stick>{{17, 100, 200, 350}, {21, 500, 500, 0}, {1, 1, 1, 1}}) && c.shown().tape.sticker == 1);  // the crown needs 28 points; an older launcher sees the key
    c.creator = 2;
    CHECK(c.shown().tape.sticks.size() == kSticksMax && c.shown().tape.sticker == 9);
    // the line
    uint64_t id = 0;
    std::vector<Stick> v;
    const std::string text = sticks_text(18446744073709551615ull, c.shown().tape.sticks);
    CHECK(text.size() <= kMaxPayloadBytes && valid_payload(text) && parse_sticks(text, id, v) && id == 18446744073709551615ull && v == c.shown().tape.sticks);
    CHECK(parse_sticks("stk|1|7|", id, v) && v.empty() && parse_sticks("stk|1|7|zz" "0a0a0a" "01" "zzzzzz", id, v) && v.size() == 1 && v[0].x == 960 && v[0].y == 940 && v[0].turn == 1295 % 360);  // one of a newer launcher; places outside
    for (const char* bad : {"", "stk|1|", "stk|2|7|", "stk|1|0|", "stk|1|7|0", "stk|1|7|0a0a0a0", "stk|1|7|0a0a0a0-", "stk|1|7|0a0a0a0a0a0a0a0a0a0a0a0a0a0a0a0a"}) CHECK(!parse_sticks(bad, id, v));
    // what the others may believe
    c.creator = 0;
    ShownProfile p = c.profile("mia");
    p.sticks = {{9, 500, 500, 0}, {21, 500, 500, 0}, {22, 500, 500, 0}, {25, 500, 500, 0}};
    CHECK(worn_sticks(p, false).size() == 2 && worn_sticks(p, true).size() == 4);
    // the file
    RankCard r;
    c.creator = 0, c.tape.sticks = {{17, 100, 200, 350}, {3, 500, 500, 0}}, c.saved = {Tape{}, c.tape, Tape{}};
    c.saved[1].sticks = {{21, 300, 300, 90}};
    CHECK(parse_card_file(card_file_text(c), r) && r.tape == c.tape && r.saved == c.saved);
    // from before: one sticker, no places
    const std::string body = "{\"v\":1,\"earned\":{},\"tape\":[\"0A0A0CEFE7D0F0982E5A3F2C\",\"old\",0,3,\"\"],\"saved\":[[\"0A0A0CEFE7D0F0982E5A3F2C\",\"two\",0,0,\"\"]]}";
    CHECK(parse_card_file("{\"sum\":\"" + card_sum(body) + "\",\n\"card\":" + body + "}", r) && r.tape.sticks == std::vector<Stick>{old_stick(3)} && r.tape.sticker == 0 && r.saved.size() == 1 && r.saved[0].sticks.empty());
    CHECK(card_file_text(r).find("\"old\",0,3,") != std::string::npos);  // and an older launcher still finds its one
}

static void test_rank_card(const fs::path& tmp) {
    test_sticks();
    test_profile();
    test_village_badges();
    // the badges, earned in front of the launcher
    const auto won = [](int rank, int diff) { CardPlay p; p.run(0, 8, rank, diff); return p.got.substr(p.got.find("fin")); };
    CHECK(won(0, 0) == "fin " && won(1, 0) == "fin two " && won(2, 2) == "fin two ");
    CHECK(won(3, 0) == "fin two " && won(3, 1) == "fin two nig " && won(3, 2) == "fin two nig mad ");
    { CardPlay p; p.rounds(1, 6); CHECK(p.got.empty()); p.rounds(7, 7, 1); CHECK(p.got == "e6 " && p.c.round == 7); p.rounds(8, 30); CHECK(p.got == "e6 e11 e16 e21 e26 e30 " && p.c.round == 30 && p.why.empty() && p.c.to_confirm().empty()); }
    { CardPlay p; for (int r = 1; r <= 7; ++r) { p.rounds(r, r); p.f.live.round = 0; p.go(3); } CHECK(p.got == "e6 " && p.why.empty()); }  // (no number between two waves)
    { CardPlay p; p.rounds(1, 4); p.rounds(1, 7); CHECK(p.got == "e6 "); }                        // died, and from the start again
    { CardPlay p; p.rounds(9, 12); CHECK(p.got == "e11 " && p.c.round == 12); }                  // opened two rounds before
    // nobody gets it for a number in a file
    { CardPlay p; p.f.round = 27, p.f.live.round = 27; p.go(100); CHECK(p.got.empty() && p.c.round == 0); }
    { CardPlay p; p.rounds(1, 1); p.rounds(27, 27); CHECK(p.got.empty() && p.why.size() == 1); }
    { CardPlay p; p.rounds(1, 30, 2); CHECK(p.got.empty()); }                                      // a round every two seconds
    { CardPlay p; p.n.game = false; p.rounds(1, 30); CHECK(p.got.empty() && p.c.round == 0); }     // RE7 is not running
    { CardPlay p; CardFacts::Run r; r.id = "7-7", r.rank = 3, r.diff = 2, r.with = 8, r.together = true; p.f.runs = {r}; p.f.live.id = "7-7", p.f.live.k = 8; p.go(100); CHECK(p.got.empty()); }
    { CardPlay p; p.run(0, 8, 3, 2, 20); CHECK(p.got.empty() && p.why.size() == 1); }              // eight parts in three minutes
    { CardPlay p; p.n.together = false; p.run(0, 8, 3, 2); CHECK(p.got.empty()); }                 // alone, whatever the script says
    { CardPlay p; p.n.game = false; p.run(0, 8, 3, 2); CHECK(p.got.find("fin") == std::string::npos); }
    // (13.157) taken up from a save without a record: the rest of the game together, and nothing but "finished" for it
    CHECK(late_from("L4-1798-12") == 4 && late_from("100-1") == -1 && late_from("L9-1") == -1 && late_from("L4") == -1 && late_from("") == -1);
    CHECK(parts_needed("100-1") == 6 && parts_needed("L0-1") == 6 && parts_needed("L2-1") == 6 && parts_needed("L3-1") == 5 && parts_needed("L7-1") == 1);
    { CardPlay p; p.id = "L4-1798-12"; p.run(4, 8, 3, 2); CHECK(p.got.substr(p.got.find("fin")) == "fin " && p.why.empty()); }  // (no "Nightmare" for half a game)
    { CardPlay p; p.id = "L7-1798-12"; p.run(7, 8, 0, 0); CHECK(p.got.find("fin ") != std::string::npos); }
    { CardPlay p; p.id = "L7-1798-12"; p.run(7, 8, 0, 0, 60); CHECK(p.got.empty() && p.why.size() == 1); }  // a minute of it
    { CardPlay p; p.id = "L4-1798-12"; p.n.together = false; p.run(4, 8, 0, 0); CHECK(p.got.empty()); }     // alone
    { CardPlay p; p.run(4, 8, 0, 0); CHECK(p.got.find("fin") == std::string::npos); }                       // a run from its beginning still needs six
    {   // over days: the launcher and RE7 closed in between, two parts played without the launcher, a save loaded again
        CardPlay p;
        p.run(0, 3, 0, 0);
        p.restart();
        p.run(2, 5, 0, 0);
        p.restart();
        p.run(7, 8, 1, 1);
        CHECK(p.got.find("fin two ") != std::string::npos && p.why.empty());
        CardPlay q;
        q.run(0, 4, 0, 0);
        q.restart();
        q.run(7, 8, 1, 1);
        CHECK(q.got.find("fin") == std::string::npos && q.why.size() == 1);  // five of eight
    }
    {   // the link gone for half a minute as a part ends
        CardPlay p;
        p.run(0, 7, 1, 1);
        p.n.together = false;
        p.go(30);
        p.run(7, 8, 1, 1, 5);
        CHECK(p.got.find("fin two ") != std::string::npos);
    }
    {   // speedruns: the old ones once, new ones only when their clock went by here
        CardPlay p;
        p.f.speedrun_s = 5 * 3600;
        p.go(3);
        CHECK(p.got == "sr " && p.c.speedrun_s == 5 * 3600 && p.c.can_confirm().empty());
        p.f.speedrun_s = 3 * 3600;
        p.go(3);
        CHECK(p.got == "sr " && p.c.speedrun_s == 5 * 3600 && p.why.size() == 1);
        p.f.speedrun_s = 5 * 3600, p.f.clock_id = "77";
        for (int s = 0; s <= 13000; s += 10) p.f.clock_s = s, p.go(10, 5);
        p.f.clock_id.clear(), p.f.speedrun_s = 13004;
        p.go(3);
        CHECK(p.got.find("sr4 ") != std::string::npos && p.c.speedrun_s == 13004 && p.c.to_confirm() == (std::vector<std::string>{"sr", "sr4"}));
    }
    {   // hours
        CardPlay p;
        p.c.together_s = 3599;
        p.go();
        CHECK(p.got.empty());
        p.c.together_s = 100 * 3600;
        p.go();
        CHECK(p.got == "h1 h10 h50 h100 ");
        for (const auto& b : badges()) if (!b.later) p.c.earned[b.key] = "x";
        CHECK(p.c.points() == 88 && rank_of(p.c.points()) == kRanks - 1);
    }
    {   // the witness: only what ended in front of this launcher, and only for half an hour
        CardPlay p;
        p.run(0, 8, 1, 1);
        CHECK((p.c.can_confirm() == std::vector<std::string>{"fin", "two"}) && p.c.to_confirm() == p.c.can_confirm());
        p.c.confirmed.insert("fin");
        CHECK((p.c.to_confirm() == std::vector<std::string>{"two"}));
        p.restart();
        p.go(5);
        CHECK(p.c.can_confirm().empty() && p.c.confirmed.count("fin") == 1 && p.c.runs["100-1"].parts == 255);
        CardPlay q;
        q.run(0, 8, 1, 1);
        q.go(2000, 5);
        CHECK(q.c.can_confirm().empty());
        bool ask = false;
        std::vector<std::string> keys;
        CHECK(parse_witness(witness_text(true, {"fin", "two"}), ask, keys) && ask && (keys == std::vector<std::string>{"fin", "two"}));
        CHECK(parse_witness("wit|1|yes|fin,zz9,fin", ask, keys) && !ask && (keys == std::vector<std::string>{"fin"}));
        CHECK(!parse_witness("wit|1|yes|", ask, keys) && !parse_witness("wit|1|nay|fin", ask, keys) && !parse_witness("wit|2|yes|fin", ask, keys) && !parse_witness("", ask, keys));
    }
    CHECK(rank_of(0) == 0 && rank_of(2) == 0 && rank_of(3) == 1 && rank_of(8) == 2 && rank_of(15) == 2 && rank_of(16) == 3 && rank_of(28) == 4 && rank_of(41) == 4 && rank_of(42) == 5 && rank_of(points_there_are() - 1) == kRanks - 2 && rank_of(points_there_are()) == kRanks - 1);
    for (int i = 1; i < kRanks; ++i) CHECK(rank_from(i) > rank_from(i - 1) && std::string(rank_name(i)) != rank_name(i - 1));
    {   // (13.187) an older launcher is told the fifth rank at the most; who reached one keeps it
        ShownCard c; c.have = true; c.rank = kRanks - 1; uint64_t id = 0; ShownCard s; CHECK(parse_card(card_text(7, c), id, s) && s.rank == 4);
        RankCard k; k.best_rank = 6; RankCard q; CHECK(parse_card_file(card_file_text(k), q) && q.best_rank == 6 && q.rank() == 6 && q.shown().rank == 6);
    }
    // what the script and the speedrun file say, also when it makes no sense
    {
        CardFacts f;
        read_script_facts("{\"about\":\"x\",\"round\":17,\"runs\":[{\"id\":\"1-2\",\"rank\":3,\"diff\":2,\"with\":7,\"together\":true,\"at\":1},{\"rank\":99,\"diff\":-4,\"with\":\"8\"}]}", f);
        CHECK(f.runs[0].id == "1-2" && f.round == 17 && f.runs.size() == 2 && f.runs[0].rank == 3 && f.runs[0].with == 7 && f.runs[0].together && f.runs[1].rank == 0 && f.runs[1].with == 0 && !f.runs[1].together);
        read_script_facts("{\"round\":1,\"live\":{\"round\":12,\"id\":\"9-9\",\"k\":4}}", f);
        CHECK(f.live.round == 12 && f.live.id == "9-9" && f.live.k == 4);
        read_speedruns("{\"best\":{},\"run\":{\"id\":123456,\"t\":61.5}}", f);
        CHECK(f.clock_id == "123456" && std::fabs(f.clock_s - 61.5) < 0.01);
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
    CHECK(clean_tape_line(wide).size() == kTapeLineBytes);
    // the line for the others: the longest there can be still fits into a message
    c.together_s = 9.0e9, c.round = 100000, c.worn = {"vrose", "vhard", "vmerc"}, c.confirmed = {"vrose", "vhard", "vmerc"};  // (13.142: the longest keys)
    for (const auto& b : badges()) c.earned[b.key] = "x";
    c.tape = {0x1B2A24, 0xE4EFD8, 0x3E9B63, 0x8B3A2E, clean_tape_line(wide), 6, 9, "zoe_infected"};
    const std::string text = card_text(18446744073709551615ull, c.shown());
    CHECK(text.size() <= kMaxPayloadBytes && valid_payload(text));
    uint64_t id = 0;
    ShownCard s;
    const auto told = [](ShownCard k) { k.rank = std::min(k.rank, kRanksTold - 1); return k; };  // (13.187) no launcher is told a rank an older one does not know
    CHECK(parse_card(text, id, s) && id == 18446744073709551615ull && s == told(c.shown()) && s.have && s.tape.finish == 6 && s.tape.sticker == 9 && s.tape.pic == "zoe_infected");
    CHECK(parse_card("card|1|7|2|90|12|e6*,zz9*,e6,h1|0A0A0CEFE7D0F0982E5A3F2C|a|b", id, s) && id == 7 && s.rank == 2 && s.minutes == 90 && (s.worn == std::vector<std::string>{"e6", "h1"}) && s.tape.line == "a|b" && s.marked("e6") && !s.marked("h1"));
    CHECK(parse_card("card|1|7|0|0|0||0A0A0CEFE7D0F0982E5A3F2C|", id, s) && s.worn.empty() && s.tape == Tape{});
    for (const char* bad : {"", "card|1|", "card|2|7|0|0|0||0A0A0CEFE7D0F0982E5A3F2C|", "card|1|0|0|0|0||0A0A0CEFE7D0F0982E5A3F2C|", "card|1|7|5|0|0||0A0A0CEFE7D0F0982E5A3F2C|", "card|1|7|0|-1|0||0A0A0CEFE7D0F0982E5A3F2C|",
                            "card|1|7|0|0|0||0A0A0CEFE7D0F0982E5A3F2|", "card|1|7|0|0|0||0A0A0CEFE7D0F0982E5A3FXX|", "card|1|7|0|0|0|", "hours|1|7|90"})
        CHECK(!parse_card(bad, id, s));
    // (13.131) finishes, stickers, the figure
    CHECK(parse_card("card|1|7|4|0|0||0A0A0CEFE7D0F0982E5A3F2C.6.9.jack|x", id, s) && s.tape.finish == 6 && s.tape.sticker == 9 && s.tape.pic == "jack" && s.tape.line == "x");
    CHECK(parse_card("card|1|7|1|0|0||0A0A0CEFE7D0F0982E5A3F2C.6.3.jack|x", id, s) && s.tape.finish == 0 && s.tape.sticker == 3 && s.tape.pic.empty());  // a Guest has no gold
    CHECK(parse_card("card|1|7|4|0|0||0A0A0CEFE7D0F0982E5A3F2C.99.99.nobody|x", id, s) && s.tape.finish == 0 && s.tape.sticker == 0 && s.tape.pic.empty());
    for (const char* bad : {"card|1|7|4|0|0||0A0A0CEFE7D0F0982E5A3F2C.6.9|x", "card|1|7|4|0|0||0A0A0CEFE7D0F0982E5A3F2C.a.9.jack|x", "card|1|7|4|0|0||0A0A0CEFE7D0F0982E5A3F2C6.9.jack|x", "card|1|7|4|0|0||0A0A0CEFE7D0F0982E5A3F2C.|x"}) CHECK(!parse_card(bad, id, s));
    {
        RankCard k;
        k.tape.finish = 6, k.tape.sticker = 1, k.tape.pic = "mia";
        CHECK(k.shown().tape.finish == 0 && k.shown().tape.sticker == 0 && k.shown().tape.pic.empty());  // no points: whatever the file says
        k.earned["fin"] = "x";
        CHECK(k.shown().tape.finish == 0 && k.shown().tape.sticker == 1 && k.shown().tape.pic == "mia");
        for (const auto& c : character_choices()) CHECK(std::string(c.key) == "auto" || picture_at(c.key) >= 0);  // every character has a picture
        for (const auto& p : pictures()) CHECK(character_valid(p.key) && p.points <= 39);
        CHECK(pictures().size() + 1 == character_choices().size() && !picture_open("nobody", 99) && picture_open("", 0));
        for (const auto* list : {&finishes(), &stickers()}) for (size_t i = 0; i < list->size(); ++i) CHECK(((*list)[i].points <= 39 || (list == &finishes() && i == kFinishMaster)) && (i == 0 ? (*list)[i].points == 0 : i > 9 || (*list)[i].points > (*list)[i - 1].points));
    }
    // (13.133) the creator's pass
    {
        const std::string good = "277463a16d809a78989af3746a4b497d5d24f1a778dbe289f238c30bf4d1c97ea2664edf2fe9eb9dcc67a823130f6b8c19f265a1e9894d1f9d751b554c102d94";  // for the account 99, which nobody has
        uint64_t whose = 0;
        std::string p;
        CHECK(pass_text(18446744073709551615ull, good).size() <= kMaxPayloadBytes && parse_pass(pass_text(99, good), whose, p) && whose == 99 && p == good);
        CHECK(!parse_pass("own|1|99|" + good.substr(1), whose, p) && !parse_pass("own|1|0|" + good, whose, p) && !parse_pass("own|1|99", whose, p) && !parse_pass("own|2|99|" + good, whose, p) && !parse_pass("own|1|99|" + std::string(128, 'G'), whose, p));
#ifdef _WIN32
        std::string other = good;
        other[5] = other[5] == '0' ? '1' : '0';
        CHECK(pass_good(99, good) && !pass_good(98, good) && !pass_good(0, good) && !pass_good(99, other) && !pass_good(99, "") && !pass_good(99, std::string(128, '0')));  // copied to another account: worth nothing
#endif
        RankCard k;
        k.tape.finish = kFinishMaster, k.tape.sticker = 9, k.tape.pic = "molded_fat";
        CHECK(k.shown().tape.finish == 0 && k.shown().tape.pic.empty());
        k.creator = true;
        CHECK(k.shown().tape.finish == kFinishMaster && k.shown().tape.sticker == 9 && k.shown().tape.pic == "molded_fat" && parse_card(card_text(7, k.shown()), id, s) && s == told(k.shown()));
    }
    // (13.134) the creator's name and what is made to look like it; and names that are free
    for (const char* n : {"kingkiller1195", "KingKiller1195", "K1ngk1ll3r1195", "king_killer_1195", "x kingkiller1195 x", "kingkiller1194", "kingkiler1195", "kingkiller11955", "\xD0\xBAingkiller1195", "k\xC3\xADngkiller1195", "KlNGKlLLER1195", "k.i.n.g.k.i.l.l.e.r.1.1.9.5"}) CHECK(creators_name(n));
    for (const char* n : {"", "Player", "kingkiller", "KingKiller99", "killer1195", "king", "1195", "croissant", "Kingkong1195", "Hosty", "\xF0\x9F\x91\x91"}) CHECK(!creators_name(n));
    // the file: kept, damaged, edited
    const fs::path file = tmp / "card" / "re7mp_card.json";
    fs::create_directories(file.parent_path());
    RankCard r;
    CHECK(load_card(file, r) == CardLoad::New);
    c.tape.sticks = {old_stick(9), {22, 200, 300, 40}}, c.tape.sticker = 0;  // (13.147)
    c.saved = {c.tape, {1, 2, 3, 4, "quote \" and \\ back", 2, 0, "jack"}, Tape{}};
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
    {   // a file of 13.129: tapes with two entries
        const std::string body = "{\"v\":1,\"earned\":{\"fin\":\"d\"},\"together_s\":5,\"round\":0,\"speedrun_s\":-1,\"worn\":[],\"tape\":[\"0A0A0CEFE7D0F0982E5A3F2C\",\"old\"],\"saved\":[[\"0A0A0CEFE7D0F0982E5A3F2C\",\"two\"]]}";
        CHECK(parse_card_file("{\"sum\":\"" + card_sum(body) + "\",\n\"card\":" + body + "}", r) && r.tape.line == "old" && r.saved.size() == 1 && r.saved[0].line == "two" && r.tape.finish == 0);
    }
    write_text(file, "x");
    write_text(card_bak(file), "y");
    CHECK(load_card(file, r) == CardLoad::Lost);
}

// (13.134) three launchers: a host and a joiner who call themselves as the creator, without a good pass
static void test_fair_names(const fs::path& tmp) {
    const uint64_t H = 76561198000000101ULL, J1 = 76561198000000102ULL, J2 = 76561198000000103ULL;
    auto hub = std::make_shared<MockSteamHub>();
    Engine e[3];
    Config c[3];
    const uint64_t ids[3] = {H, J1, J2};
    const char* names[3] = {"KingKiller1195", "Joy", "k1ngkiller1195"};
    std::string err;
    { std::lock_guard<std::mutex> g(hub->mu); hub->names[J1] = "Joy", hub->names[J2] = "Kai"; }
    std::vector<std::thread> games;
    for (int i = 0; i < 3; ++i) {
        const uint64_t me = ids[i];
        const std::string name = names[i];
        c[i].data_dir = tmp / ("fair" + std::to_string(i)), c[i].mode = Mode::Network, c[i].transport = i ? Transport::SteamJoin : Transport::SteamHost, c[i].peer_steam_id = i ? H : 0, c[i].lobby4 = i == 0, c[i].name = name;
        c[i].steam_api = [hub, me, name] { return std::make_unique<MockSteamApi>(hub, me, name); };
        const char* real = std::getenv("RE7MP_TEST_PASS");  // (a good pass for J2, made with the private key: then the name has to come through)
        if (i == 2) e[i].set_pass(real ? std::string(real) : std::string(128, 'a'));  // else a made-up one
        CHECK(e[i].start(c[i], err));
        std::this_thread::sleep_for(milliseconds(300));
        games.emplace_back([&c, i] { fake_game(c[i].data_dir, 10.0 * i, 10.0, 9000); });
    }
    const auto rows = [&](int i) { std::string all; for (const auto& r : e[i].status().lobby_rows) all += r.substr(0, r.find('\t')) + ";"; return all; };
    const auto wait_for = [&](const std::function<bool()>& f) { for (int i = 0; i < 65; ++i) { if (f()) return true; std::this_thread::sleep_for(milliseconds(100)); } return false; };
    if (std::getenv("RE7MP_TEST_PASS")) {
        CHECK(wait_for([&] { return rows(0).find("k1ngkiller1195;") != std::string::npos && rows(1).find("k1ngkiller1195;") != std::string::npos && rows(1).find("Player;") == 0; }));
        std::printf("  with a good pass: host sees %s joy sees %s\n", rows(0).c_str(), rows(1).c_str());
        for (auto& t : games) t.join();
        for (auto& x : e) x.stop();
        return;
    }
    const auto until = [&](const std::function<bool()>& f) { for (int i = 0; i < 60; ++i) { if (f()) return true; std::this_thread::sleep_for(milliseconds(100)); } return false; };
    const bool ok = until([&] { return rows(1) == "Player;Joy (you);Player;" || rows(1) == "Player;Player;Joy (you);"; });
    if (!ok) std::printf("  joy sees: %s\n", rows(1).c_str());
    CHECK(ok);
    CHECK(until([&] { return rows(0) == "KingKiller1195 (you);Joy;Player;" || rows(0) == "KingKiller1195 (you);Player;Joy;"; }));
    const auto clean = [&](int i) { const std::string all = read_text(c[i].data_dir / "re7mp_in.json") + read_text(c[i].data_dir / "re7mp_peers_in.json") + read_text(c[i].data_dir / "re7mp_team_in.json"); return all.find("Player") != std::string::npos && all.find("1195") == std::string::npos; };
    CHECK(until([&] { return clean(1); }));  // what the game is told: the tags
    CHECK(until([&] { return clean(0); }));
    for (auto& t : games) t.join();
    for (auto& x : e) x.stop();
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
    ShownProfile prof;  // (13.143) Kai's; the others have none
    prof.have = true, prof.speedrun_s = 4000, prof.character = "mia", prof.got = {{"e6", 2555, true}, {"vfin", 2554, false}}, prof.have_sticks = true, prof.sticks = {{21, 300, 400, 20}, {10, 700, 100, 0}};
    j2.set_profile(prof);
    j2.set_pass(std::string(128, 'a'));  // (13.133) it is passed on as it is; the window checks it
    j2.set_card(card(3, "Kai's"));  // Joy has none, as an older launcher
    std::string err;
    CHECK(h.start(ch, err) && j1.start(c1, err));
    CHECK(::wait_for([&] { return h.status().lobby_rows.size() == 2; }));  // (13.138: Joy first)
    CHECK(j2.start(c2, err));
    FakeGames games;  // (13.138)
    games.add(ch.data_dir, 10.0, 10.0);
    games.add(c1.data_dir, -50.0, 70.0);
    games.add(c2.data_dir, 200.0, -30.0);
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
    const auto until = [&](const std::function<bool()>& f) { for (int i = 0; i < 250; ++i) { if (f()) return true; std::this_thread::sleep_for(milliseconds(100)); } return false; };
    CHECK(until([&] { return all_see("Kai's"); }));  // player 3's reaches player 2 through the host
    CHECK(until([&] { const Status st = j1.status(); int n = 0; for (size_t i = 0; i < st.lobby_passes.size(); ++i) n += st.lobby_passes[i] == std::string(128, 'a') && st.lobby_who[i] == J2; return n == 1 && st.lobby_passes.size() == 3; }));
    CHECK(until([&] {  // (13.143) player 3's profile reaches player 2 through the host, and only his
        for (const Engine* e : {&h, &j1}) {
            const Status st = e->status();
            if (st.lobby_profiles.size() != 3 || st.lobby_minutes.size() != 3) return false;
            int n = 0;
            for (size_t i = 0; i < 3; ++i) n += st.lobby_profiles[i].have ? (st.lobby_who[i] == J2 && st.lobby_profiles[i] == prof ? 1 : 100) : 0;
            if (n != 1) return false;
        }
        return true;
    }));
    j2.set_card(card(3, "a new one"));
    CHECK(until([&] { return all_see("a new one"); }));
    // (13.130) the witness: the host saw "fin" and "nig" end too, Kai only "fin"; Joy did not. Kai asks for three, the host for one that nobody saw
    h.set_witness({"sr"}, {"fin", "nig"});
    j2.set_witness({"fin", "two", "nig"}, {"fin"});
    std::vector<std::string> got;
    CHECK(until([&] { for (const auto& k : j2.drain_witnessed()) got.push_back(k); return got.size() >= 2; }));
    std::sort(got.begin(), got.end());
    CHECK((got == std::vector<std::string>{"fin", "nig"}) && h.drain_witnessed().empty() && j1.drain_witnessed().empty());
    games.stop();
    h.stop(), j1.stop(), j2.stop();
}
