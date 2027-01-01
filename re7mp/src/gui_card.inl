// (13.129, docs/BADGES.md) THE RANK CARD AND THE CASSETTES: included by gui_look.inl. What a badge is earned for, the file and the line for the others: rank_card.hpp. Here is how it looks and what the
// buttons do. Pages: 14 the badges, 15 the cassette, 16 another player's card (a click on their tape in the lobby).
constexpr int kPageExtras = 17, kPagePics = 18;  // (13.131, 13.132)
constexpr int kPageCard8 = 19, kPageBadgesBoth = 58;  // (13.142) the badges of Resident Evil 8, and what both badge tabs show
constexpr int kPageTeam = 20, kPageVersus = 21;  // (13.149)
constexpr int kPageSteam = 22, kSteamButtons = 58;  // (13.187)
constexpr bool badge_page(int p) { return p == 14 || p == kPageCard8 || p == kPageTeam || p == kPageVersus || p == kPageSteam; }
constexpr int kPageCard = 14, kPageTape = 15, kPageTheir = 16, kPageCardBoth = 57;

RankCard g_card;
Tape g_draft;                         // the cassette in the editor; the others see it only after "Use this tape"
int g_tape_sel = -1;                  // which saved one is in the editor, -1 = none
std::vector<ShownCard> g_slot_cards;  // the lobby's cards, in the order of its rows
int g_slot_mine = 0;                  // which row is this player
bool g_other_tapes = true;            // re7mp.ini, other_tapes: show the others' cassettes
bool g_card_news = false;             // something is not written yet
int g_re7_minutes = -2;               // -2: not asked yet
ShownCard g_their;
std::wstring g_their_name;
std::vector<ShownProfile> g_slot_profiles;  // (13.143) the lobby's, in the order of its rows, and the minutes on RE7
std::vector<int> g_slot_minutes;
std::vector<Trophies> g_slot_trophies;  // (13.185)
void trophies8_known() {  // (13.187)
    static Trophies t;
    static ULONGLONG at = 0;
    if (const ULONGLONG now = GetTickCount64(); t.got < 0 && (!at || now - at > 5000)) at = now, t = my_trophies(true), g_card.steam8 = t.got >= 0 ? t.mask : 0;
}
bool g_steam8 = false;  // the tab shows RE8's
const Trophies& trophies_known() {  // (13.187) mine; asked again every 5 s until Steam has answered (it may be started after the launcher)
    static Trophies t;
    static ULONGLONG at = 0;
    if (const ULONGLONG now = GetTickCount64(); t.got < 0 && (!at || now - at > 5000)) {
        at = now, t = my_trophies();
        if (t.got >= 0) g_card.steam = t.mask, g.engine.set_trophies(t);
    }
    return t;
}
std::wstring trophies_words(const Trophies& t) { return t.got < 0 ? std::wstring() : std::to_wstring(t.got) + L" of " + std::to_wstring(t.total); }
ShownProfile g_their_all;             // the profile that is shown
int g_their_minutes = -1;
size_t g_their_row = 0;
std::string own_character() { return g.playas_friend ? g.play_as_own : selected_character(); }  // what the others see me as ("auto": the story's)
void tell_card() { g.engine.set_card(g_card.shown()), g.engine.set_profile(g_card.profile(own_character())); }

const BannerArt& portrait(const std::string& key);
std::string g_pass;                    // (13.133) the creator's pass, once it is good for the account that is signed in
std::vector<char> g_slot_creator;      // which of the lobby's rows hold a good one, and which (13.140: pass_kind)
int g_their_creator = 0;
// Whose words these are is known from Steam's link (lobby_who), never from the message. Checked once for each player and pass.
int creator_seen(uint64_t steam_id, const std::string& pass) {
    static std::map<std::pair<uint64_t, std::string>, int> known;
    if (steam_id == 0 || pass.empty()) return 0;
    if (known.size() > 64) known.clear();
    const auto key = std::make_pair(steam_id, pass);
    const auto it = known.find(key);
    return it != known.end() ? it->second : known[key] = pass_kind(steam_id, pass);
}
void creator_look() {  // now and then until Steam says who is signed in
    static ULONGLONG at = 0;
    static bool none = false;
    if (g_demo && !none) {  // (13.148) only to look at: re7mp.ini, demo_creator=1 (or 2, RE8; 3, a tester). The preview has no network: nobody else sees it
        none = true;
        g_card.creator = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"re7mp", L"demo_creator", 0, (exe_dir() / L"re7mp.ini").c_str())), 0, 3);
        return;
    }
    const ULONGLONG now = GetTickCount64();
    if (none || !g_pass.empty() || (at && now - at < 5000)) return;
    at = now;
    std::string p = card_read(exe_dir() / L"re7mp_creator.txt");
    while (!p.empty() && (p.back() == '\n' || p.back() == '\r' || p.back() == ' ')) p.pop_back();
    if (p.empty()) p = card_read(exe_dir() / L"re7mp_tester.txt");  // (13.152) either name will do
    while (!p.empty() && (p.back() == '\n' || p.back() == '\r' || p.back() == ' ')) p.pop_back();
    if (p.empty()) { none = true; return; }
    const int kind = creator_seen(my_steam_id(), p);
    if (!kind) return;
    g_pass = p, g_card.creator = kind;
    g.engine.set_pass(p);
    log_line(std::string("Welcome back, ") + (kind == kPassRe8 ? "creator of RE8 co-op" : kind == kPassTester ? "tester" : "creator") + ". Your pass is good: " + (kind == kPassTester ? "every badge is yours to wear" : "everything is unlocked") + ", and the lobby sees it.");
}
bool creator_here() { return pass_is_creator(g_card.creator); }  // (13.152: a tester is none: the locked characters stay locked)
bool pass_file_here() { std::error_code ec; return fs::exists(exe_dir() / L"re7mp_creator.txt", ec); }
fs::path card_path() { return exe_dir() / L"re7mp_card.json"; }
// (13.187) The locked characters: open for who earned them. Asked for the first time while re7mp.ini is read, before card_start: then the file is looked at.
void redraw_photo();  // (gui_look.inl)
bool g_card_started = false;
bool character_earned(const std::string& key) {
    if (g_card_started) return g_card.opens(key);
    RankCard c;
    load_card(card_path(), c);
    return c.opens(key);
}
bool character_open_here(const std::string& key) { return !character_locked(key) || creator_here() || character_earned(key); }
std::string characters_open_here() { return g_card.open_characters(creator_here()); }
void card_save() {
    if (save_card(card_path(), g_card)) g_card_news = false;
}
void card_start() {  // after re7mp.ini was read
    const CardLoad how = load_card(card_path(), g_card);
    g_card_started = true;
    trophies_known(), trophies8_known();  // (13.187)
    if (how == CardLoad::FromBackup) log_line("Your rank card's file was damaged or edited. The last good copy is used.");
    if (how == CardLoad::Lost) {
        std::error_code ec;
        fs::copy_file(card_path(), exe_dir() / L"re7mp_card.damaged.json", fs::copy_options::overwrite_existing, ec);
        log_line("Your rank card's file cannot be read, and there is no good copy. A new card is started; the old file is kept as re7mp_card.damaged.json.");
    }
    if (g_demo && how == CardLoad::New) {  // only to look at
        g_card.round = 17, g_card.speedrun_s = 5 * 3600 + 760, g_card.together_s = 23 * 3600, g_card.old_speedruns = true;
        for (const char* k : {"fin", "two", "nig", "e6", "e11", "e16", "h1", "h10", "sr", "vhard", "rev", "dbed", "dbir", "t21w"}) g_card.earned[k] = "2026-12-29";
        g_card.confirmed = {"fin", "two", "nig"};
        for (const char* k : {"nig", "e16", "h10"}) g_card.toggle(k);
        g_card.tape = {0x1B2A24, 0xE4EFD8, 0x3E9B63, 0x8B3A2E, "do not rewind", 0, 0, "", {{16, 120, 790, 335}, {3, 885, 600, 12}, {25, 880, 130, 10}}};
        g_card.saved = {g_card.tape, {0x5A1D1D, 0xF3E3C4, 0xD61F26, 0x20201F, "red one"}, {0xE8E2D0, 0x2C3350, 0xF2C230, 0x6B7FC4, "Lucas"}, Tape{}};
    }
    g_draft = g_card.tape;
    for (size_t i = 0; i < g_card.saved.size(); ++i) if (g_card.saved[i] == g_draft) g_tape_sel = static_cast<int>(i);
    tell_card();
}

// ---- drawing
struct SizedFont {  // a font for one drawing
    HFONT f;
    SizedFont(const wchar_t* face, double px, int weight) : f(CreateFontW(-std::max(1, static_cast<int>(std::lround(px))), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face)) {}
    ~SizedFont() { if (f) DeleteObject(f); }
    SizedFont(const SizedFont&) = delete;
    SizedFont& operator=(const SizedFont&) = delete;
};
// One badge, size x size pixels (13.141, the owner on the drawn ones: "they look too cartoony", and "the molded look the best"): a molded medallion from the sheet of tools/make_badges.py.
// Every pixel is the middle of all the sheet's pixels under it, so 20 pixels on a tape stay clean (Windows' own shrinking knows no see-through edge). Made once for each size and ground, then kept.
void draw_worn(HDC dc, int x, int y, int size, const std::string& key, bool witnessed);  // (13.187) a badge, or one of RE7's achievements on Steam
void draw_medal(HDC dc, int x, int y, int size, int which, bool on, uint32_t behind, bool witnessed = false) {  // on = earned (else grey); witnessed: a green tick in its corner
    if (which < 0 || which >= static_cast<int>(badges().size()) || size < 4 || size > 1024) return;
    const auto open = [](int id) { const std::string png = load_resource(id); return png.empty() ? BannerArt{} : load_banner_art(png.data(), png.size(), true); };
    static const BannerArt re7 = open(kBadgesResourceId), re8 = open(kBadgesRe8ResourceId), more = open(kBadgesMoreResourceId);  // (13.142, 13.149)
    const BannerArt& sheet = which < kRe7Badges ? re7 : which < kTeamBadges ? re8 : more;
    const int place = which < kRe7Badges ? which : which < kTeamBadges ? which - kRe7Badges : which - kTeamBadges;
    static std::map<std::tuple<int, int, uint32_t, int>, std::vector<uint32_t>> made;
    if (made.size() > 300) made.clear();
    std::vector<uint32_t>& px = made[{which, size, behind, (on ? 1 : 0) + (witnessed ? 2 : 0)}];
    if (px.empty()) {
        const bool through = behind == kSeeThrough;  // (13.143) then the colours stay multiplied, and how much is covered is kept in the top byte
        px.assign(static_cast<size_t>(size) * size, through ? 0 : behind);
        const int cell = sheet.w / 4, sx = place % 4 * cell, sy = place / 4 * cell;
        const bool have = sheet.ok() && sy + cell <= sheet.h;
        const double k = static_cast<double>(cell) / size, ground[3] = {static_cast<double>(behind & 255), static_cast<double>((behind >> 8) & 255), static_cast<double>((behind >> 16) & 255)};
        for (int py = 0; py < size; ++py) for (int qx = 0; qx < size; ++qx) {
            double sum[4] = {}, all = 0, cover = 0, out[3] = {ground[0], ground[1], ground[2]};
            if (have) {
                const double l = qx * k, t = py * k, r = l + k, b = t + k;
                for (int v = static_cast<int>(t); v < std::min(cell, static_cast<int>(std::ceil(b))); ++v) for (int u = static_cast<int>(l); u < std::min(cell, static_cast<int>(std::ceil(r))); ++u) {
                    const double w = (std::min(r, u + 1.0) - std::max(l, static_cast<double>(u))) * (std::min(b, v + 1.0) - std::max(t, static_cast<double>(v)));
                    const uint32_t p = sheet.px[static_cast<size_t>(sy + v) * sheet.w + sx + u];
                    for (int n = 0; n < 4; ++n) sum[n] += w * ((p >> (8 * n)) & 255);
                    all += w;
                }
                if (all > 0) for (double& n : sum) n /= all;
                if (!on) { const double grey = (sum[0] * 0.11 + sum[1] * 0.59 + sum[2] * 0.30) * 0.62; sum[0] = grey * 1.06, sum[1] = grey, sum[2] = grey * 0.96; }
                else for (int n = 0; n < 3; ++n) sum[n] = std::min(sum[3], sum[n] * (size < S(30) ? 1.45 : 1.22));  // small, the light spots melt into the dark ones; and silver must not look like a grey one
                for (int n = 0; n < 3; ++n) out[n] = sum[n] + ground[n] * (1 - sum[3] / 255);
                cover = sum[3];
            }
            if (witnessed) {  // in hundredths of the badge; an edge is one pixel soft
                const double cx = (qx + 0.5) * 100 / size, cy = (py + 0.5) * 100 / size, one = 100.0 / size;
                const auto lay = [&](double inside, uint32_t c) { const double a = std::clamp(inside / one + 0.5, 0.0, 1.0); for (int n = 0; n < 3; ++n) out[n] += (static_cast<double>((c >> (8 * n)) & 255) - out[n]) * a; cover += (255 - cover) * a; };
                const auto far_from = [&](double x1, double y1, double x2, double y2) {
                    const double dx = x2 - x1, dy = y2 - y1, t = std::clamp(((cx - x1) * dx + (cy - y1) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
                    return std::hypot(cx - x1 - t * dx, cy - y1 - t * dy);
                };
                const double d = std::hypot(cx - 81, cy - 81);
                lay(18.5 - d, through ? 0x11100F : behind), lay(15.5 - d, 0x2F8F4E), lay(2.8 - std::min(far_from(73, 81, 79, 87), far_from(79, 87, 89, 75)), 0xFFFFFF);
            }
            const auto byte = [&](int n) { return static_cast<uint32_t>(std::clamp(std::lround(out[n]), 0L, 255L)); };
            px[static_cast<size_t>(py) * size + qx] = byte(0) | byte(1) << 8 | byte(2) << 16 | (through ? static_cast<uint32_t>(std::clamp(std::lround(cover), 0L, 255L)) << 24 : 0u);
        }
    }
    if (behind == kSeeThrough) {
        Pixels at(dc, x, y, size, size);
        for (size_t i = 0; at.px && i < px.size(); ++i) {
            const uint32_t c = px[i], a = 255 - (c >> 24);
            uint32_t to = 0;
            for (int n = 0; n < 24; n += 8) to |= std::min(255u, ((c >> n) & 255u) + (((at.px[i] >> n) & 255u) * a + 127) / 255) << n;
            at.px[i] = to;
        }
        return;
    }
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER), bi.bmiHeader.biWidth = size, bi.bmiHeader.biHeight = -size, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(dc, x, y, static_cast<DWORD>(size), static_cast<DWORD>(size), 0, 0, 0, static_cast<UINT>(size), px.data(), &bi, DIB_RGB_COLORS);
}

#include "gui_extras.inl"

void draw_star(HDC dc, int x, int y, int size, uint32_t behind, bool silver = false) {  // (13.133) (13.152: a tester's is silver on blue)
    draw_smooth(dc, x, y, size, size, behind, [&](HDC big, int k) {
        const Pen100 p{big, 0, 0, size * k / 100.0};
        p.disc(50, 50, 49, 49, silver ? 0x3E5A73 : 0xA3121C), p.disc(50, 50, 44, 44, 0x17110F);
        std::vector<std::pair<double, double>> v;
        for (int i = 0; i < 10; ++i) { const double a = -1.5708 + i * 0.62832, r = i % 2 ? 15 : 38; v.push_back({50 + r * std::cos(a), 51 + r * std::sin(a)}); }
        for (int i = 0; i < 10; ++i) p.shape({{50, 51}, v[static_cast<size_t>(i)], v[static_cast<size_t>((i + 1) % 10)]}, silver ? 0xC9D3DC : 0xE9BA3C, 0.8);
    });
}

struct TapeLook {
    Tape t;
    bool empty = false, kick = false;
    std::wstring name, line, state, hours;  // on the label from top to bottom; beside the reels
    std::wstring title;              // (13.140) "Creator" in the lobby: a line of its own under the state (the owner: "should be a line down from ready to start since you cant see it")
    std::vector<std::string> worn;
    int creator = 0;                 // (13.133) a gold star before the name
    std::vector<std::string> marks;  // (13.130) which of them were witnessed
    const SteamFriendInfo* pic = nullptr;
};
#include "gui_mold.inl"
std::wstring hours_words(int minutes) { return minutes < 0 ? L"not known" : minutes < 60 ? std::to_wstring(minutes) + L" min" : std::to_wstring(minutes / 60) + L" h"; }
std::wstring my_name_shown() { std::wstring n = widen(my_name());  // (13.134: over Steam the Steam name)
    return n.empty() ? L"You" : n; }
void redraw_card();
#include "gui_tape.inl"

// (13.147) Another player's cassette as it may be shown: their stickers with the places, or the one an older launcher sends
Tape their_tape(const ShownCard& c, const ShownProfile& p, int creator) {
    Tape t = c.tape;
    if (creator != kPassCreator && t.finish == kFinishMaster) t.finish = 0;
    t.sticks = p.have_sticks ? worn_sticks(p, creator != 0) : t.sticker ? std::vector<Stick>{old_stick(t.sticker)} : std::vector<Stick>{};
    t.sticker = 0;
    return t;
}
CassetteLook my_cassette(const Tape& t) {
    CassetteLook f;
    f.t = t, f.name = my_name_shown(), f.line = widen(t.line), f.creator = g_card.creator, f.rank = widen(g_card.creator ? pass_title(g_card.creator) : rank_name(rank_of(g_card.points())));
    f.character = own_character(), f.worn = g_card.shown().worn, f.marks = g_card.shown().seen;
    return f;
}

// (13.147) my card: the cassette as the others see it, the rank, the numbers
void draw_card_top(const DRAWITEMSTRUCT* d) {
    if (g_re7_minutes == -2) g_re7_minutes = g_demo ? 313 * 60 : my_re7_minutes();
    const Trophies mine = trophies_known();  // (13.185)
    draw_buffered(d, [&](HDC dc, int w, int) {
        const ShownCard my = g_card.shown();
        const int points = g_card.shown_points(), rank = g_card.rank(), pw = S(272);
        draw_cassette(dc, S(4), 0, S(264), my_cassette(my.tape));
        const int x = pw + S(20);
        put_ink(dc, g_mf.rank, g_card.creator ? title_ink(g_card.creator) : 0xF1ECE2, g_card.creator ? widen(pass_title(g_card.creator)) : widen(rank_name(rank)), RECT{x, 0, w, S(34)}, DT_LEFT | DT_VCENTER, S(2));
        put_ink(dc, g.font, kMoldSoft, points_words(points, rank), RECT{x, S(35), w, S(53)});
        draw_rank_bar(dc, x, S(57), std::min(w - x, S(300)), points, rank);
        const std::pair<std::wstring, std::wstring> rows[] = {{L"Played together", hours_words(static_cast<int>(g_card.together_s / 60))}, {L"On RE7", hours_words(g_re7_minutes) + (mine.got < 0 ? L"" : L", " + trophies_words(mine) + L" done")},
            {L"Endless Nightmare", g_card.round ? L"round " + std::to_wstring(g_card.round) : L"not yet"}, {L"Best speedrun", clock_words(g_card.speedrun_s)}};
        for (int i = 0; i < 4; ++i) {
            const int rx = x + (i % 2) * S(160), ry = S(76) + (i / 2) * S(38);
            put_ink(dc, g_mf.tiny, 0xA39D91, rows[i].first, RECT{rx, ry, rx + S(156), ry + S(16)});
            put_ink(dc, g_mf.bold, 0xEDE8DE, rows[i].second, RECT{rx, ry + S(16), rx + S(156), ry + S(34)});
        }
    });
}
void draw_badge_button(const DRAWITEMSTRUCT* d, int i) {  // (13.143) earned: on a plate; worn: a strip of red paint; not earned: grey, with a little mold on it
    const Badge& b = badges()[static_cast<size_t>(i)];
    const bool have = g_card.has(b.key), worn = g_card.wears(b.key), hot = g_hot == d->hwndItem && have, seen = have && g_card.confirmed.count(b.key) != 0;
    draw_buffered(d, [&](HDC dc, int w, int h) {
        if (have) lay_plate(dc, 0, 0, w, h, i, hot ? 1.7 : 1.0);
        else lay_shade(dc, 0, 0, w, h, 0x050404, 140);
        if (worn) lay_red(dc, 0, 0, S(5), h);
        draw_badge_mold(dc, S(8), (h - S(48)) / 2, S(48), i, have, seen);
        RECT rc{S(63), 0, w - S(3), h};
        const std::wstring name = widen(b.name), how = widen(std::string(worn ? "Worn" : g_card.earned.count(b.key) ? "Earned" : have ? (g_card.creator == kPassTester ? "Yours as a tester" : "Yours as a creator") : b.later ? std::string("Coming later. ") + b.how : std::string(b.how)) + (seen ? ", witnessed" : "") + (b.later ? "" : badge_points(b) == 1 ? ". +1\xC2\xA0point" : ". +" + std::to_string(badge_points(b)) + "\xC2\xA0points"));  // (13.187)
        const auto tall = [&](HFONT f, const std::wstring& t) { HGDIOBJ of = SelectObject(dc, f); RECT m = rc; DrawTextW(dc, t.c_str(), -1, &m, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT); SelectObject(dc, of); return static_cast<int>(m.bottom - m.top); };
        rc.top = std::max(0, (h - tall(g_mf.row, name) - tall(g_mf.tiny, how)) / 2);
        rc.top += put_lines(dc, g_mf.row, have ? 0xF1ECE2 : 0xA09A8E, name, rc);
        put_lines(dc, g_mf.tiny, worn ? kMoldInk : have ? 0xB9B2A5 : 0x969084, how, rc);
        focus_ring(dc, d, S(3), w, h);
    });
}

constexpr uint32_t kSwatches[4][6] = {{0x0A0A0C, 0x1B2A24, 0x5A1D1D, 0x2C3350, 0xE8E2D0, 0x7A4B22}, {0xEFE7D0, 0xE4EFD8, 0xF3E3C4, 0x2C3350, 0xF2B5B5, 0xFFFFFF}, {0xF0982E, 0x3E9B63, 0xD61F26, 0xF2C230, 0x6B7FC4, 0x1C1A17}, {0x5A3F2C, 0x20201F, 0x8B3A2E, 0x6B7FC4, 0xE8E2D0, 0x3E9B63}};
uint32_t& draft_part(int row) { return row == 0 ? g_draft.body : row == 1 ? g_draft.label : row == 2 ? g_draft.stripe : g_draft.reel; }
void draw_swatch(const DRAWITEMSTRUCT* d, int i) {
    const ui_theme::Palette pal = pal_now();
    const uint32_t c = kSwatches[i / 6][i % 6];
    const bool here = draft_part(i / 6) == c, hot = g_hot == d->hwndItem || (d->itemState & ODS_FOCUS);
    draw_buffered(d, [&](HDC dc, int w, int h) {
        draw_smooth(dc, 0, 0, w, h, kSeeThrough, [&](HDC big, int k) {
            fill_ellipse(big, 0, 0, w * k, h * k, here ? pal.accent_re7 : hot ? pal.text : pal.border);
            const int e = here ? S(3) : std::max(1, S(1));
            fill_ellipse(big, e * k, e * k, (w - e) * k, (h - e) * k, c);
        });
    });
}
void draw_big_tape(const DRAWITEMSTRUCT* d) {
    draw_buffered(d, [&](HDC dc, int, int) {
        const RECT r = big_tape_rect(d->hwndItem);
        CassetteLook f = my_cassette(g_draft);
        if (d->CtlID == IDC_TAPE_BIG2 && g_stick.over) f.t.sticks.push_back(g_stick.ghost);  // (13.147) one that comes from the list
        draw_cassette(dc, r.left, r.top, r.right - r.left, f);
    });
}
void draw_saved_tape(const DRAWITEMSTRUCT* d, int i) {
    const ui_theme::Palette pal = pal_now();
    draw_buffered(d, [&](HDC dc, int w, int h) {
        const bool empty = i >= static_cast<int>(g_card.saved.size()), sel = i == g_tape_sel && !empty;
        const int tw = w - S(12), tx = S(6), ty = S(5);
        if (sel || (g_hot == d->hwndItem && !empty)) draw_smooth(dc, 0, 0, w, h, kSeeThrough, [&](HDC big, int k) { fill_round(big, 0, 0, w * k, h * k, S(8) * k, sel ? pal.accent_re7 : pal.border), fill_round(big, S(2) * k, S(2) * k, (w - S(2)) * k, (h - S(2)) * k, S(7) * k, pal.window); });
        if (empty) return lay(dc, tx, ty, tape_body(Tape{}, tw), 60);  // a place for one more
        const Tape& t = g_card.saved[static_cast<size_t>(i)];
        lay(dc, tx, ty, tape_body(t, tw));
        for (const auto& k : t.sticks) draw_sticker(dc, tx + k.x * tw / 1000.0, ty + k.y * tape_high(tw) / 1000.0, static_cast<int>(kStickSize * tw / kTapeW), k.id, k.turn);
        put_ink(dc, g_mf.tiny, sel ? kMoldInk : 0xCBC4B6, t == g_card.tape ? L"in use" : t.line.empty() ? L"no line" : widen(t.line), RECT{S(4), h - S(19), w - S(4), h - S(2)}, DT_CENTER | DT_VCENTER);
    });
}
// (13.143, the owner: "being able to see all of someones profile details like how many hours on re7, rank and what achievements they have") ANOTHER PLAYER: the photo, the numbers, the rank and every achievement
bool g_their_more = false;  // (13.149)
bool g_their_steam = false;  // (13.185) the third page: RE7's achievements on Steam
Trophies g_their_trophies;
// (13.185, the owner: "dont forget the achievement icons too") THE PICTURES OF RE7'S ACHIEVEMENTS. They are not on the PC (Steam fetches them when it shows its own page), so this does the same the first time the page is
// opened: 58 small files from Steam's picture server, kept in "steam icons" beside the launcher. Nothing about the player is sent. Without the net there are names only.
std::string user_agent();
std::atomic<int> g_icon_fetch{0};  // 0 not begun, 1 under way, 2 over
std::atomic<bool> g_icon_news{false};
fs::path trophy_icon_file(int n) { const auto it = g_trophy_icons.find(n); return it == g_trophy_icons.end() ? fs::path() : fs::path(ini_path()).parent_path() / L"steam icons" / fs::u8path(it->second); }
void fetch_trophy_icons() {
    if (g_trophy_icons.empty() || g_icon_fetch.exchange(1) != 0) return;
    std::vector<std::pair<fs::path, std::string>> todo;
    std::error_code ec;
    for (const auto& k : g_trophy_icons) if (const fs::path f = trophy_icon_file(k.first); !fs::exists(f, ec)) todo.emplace_back(f, "https://shared.steamstatic.com/community_assets/images/apps/" + std::to_string(k.first > 100 ? 1196590u : kSteamAppIdRe7) + "/" + k.second);
    std::thread([todo = std::move(todo), agent = user_agent()] {
        std::error_code e;
        auto http = make_winhttp_client(agent);
        int failed = 0;
        for (const auto& t : todo) {
            std::vector<uint8_t> body;
            std::string err;
            if (failed >= 3) break;
            if (!http || !http->get(t.second, body, err, {}) || body.size() < 200 || body.size() > 300000 || body[0] != 0xFF || body[1] != 0xD8) { ++failed; continue; }  // (a JPEG begins with FF D8)
            fs::create_directories(t.first.parent_path(), e);
            fs::path part = t.first;
            part += L".part";
            { std::ofstream f(part, std::ios::binary | std::ios::trunc); f.write(reinterpret_cast<const char*>(body.data()), static_cast<std::streamsize>(body.size())); }
            fs::rename(part, t.first, e);
            g_icon_news = true;
        }
        g_icon_fetch = 2, g_icon_news = true;
    }).detach();
}
const Layer* trophy_icon(int n, int side, bool have) {
    static std::map<std::tuple<int, int, bool>, Layer> made;
    const auto id = std::make_tuple(n, side, have);
    if (const auto it = made.find(id); it != made.end()) return &it->second;
    const fs::path f = trophy_icon_file(n);
    std::error_code ec;
    if (f.empty() || !fs::exists(f, ec)) return nullptr;
    const BannerArt a = load_banner_art(f);
    if (!a.ok()) return nullptr;
    Layer l = scaled(a, 0, a.h, side, side);
    for (uint32_t& p : l.px) {
        p |= 0xFF000000u;
        if (have) continue;
        const uint32_t g = ((p >> 16 & 255u) * 30 + (p >> 8 & 255u) * 59 + (p & 255u) * 11) / 100 * 45 / 100;
        p = 0xFF000000u | g << 16 | g << 8 | g;
    }
    return &(made[id] = std::move(l));
}
// (13.187) One of them as a medal on a cassette: its picture, round, in a brass ring. What is not on this PC yet is fetched once (fetch_trophy_icons); until then the ring alone.
const Layer& steam_medal(int n, int size) {
    static std::map<std::tuple<int, int, bool>, Layer> made;
    const Layer* pic = trophy_icon(n, size, true);
    Layer& l = made[{n, size, pic != nullptr}];
    if (!l.px.empty()) return l;
    l.w = l.h = size, l.px.assign(static_cast<size_t>(size) * size, 0);
    const double r = size / 2.0, ring = std::max(1.5, size * 0.07);
    for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) {
        const double dx = x + 0.5 - r, dy = y + 0.5 - r, far_ = std::sqrt(dx * dx + dy * dy), a = std::clamp(r - far_, 0.0, 1.0), in = std::clamp(r - ring - far_ + 0.5, 0.0, 1.0);
        if (a <= 0) continue;
        const double light = 0.72 + 0.38 * (-(dx + dy) / (far_ * 1.42 + 0.01));
        const uint32_t p = pic ? pic->at(x, y) : 0xFF2A2622u;
        uint32_t out = static_cast<uint32_t>(a * 255 + 0.5) << 24;
        for (const int s : {16, 8, 0}) {
            const double brass = std::min(255.0, ((0xD2A955u >> s) & 255u) * light);
            out |= static_cast<uint32_t>(std::clamp((((p >> s) & 255u) * in + brass * (1 - in)) * a, 0.0, 255.0)) << s;
        }
        l.px[static_cast<size_t>(y) * size + x] = out;
    }
    return l;
}
void draw_worn(HDC dc, int x, int y, int size, const std::string& key, bool witnessed) {
    const int n = steam_badge(key);
    if (!n) return draw_medal(dc, x, y, size, badge_at(key), true, kSeeThrough, witnessed);
    trophies_known(), trophies8_known();  // (the names and pictures of them all)
    fetch_trophy_icons();
    lay(dc, x, y, steam_medal(n, size));
}
void draw_steam_button(const DRAWITEMSTRUCT* d, int at) {
    const int n = at + (g_steam8 ? 100 : 0);  // earned: in colour; worn: a red frame; the rest grey
    trophies_known(), trophies8_known();
    fetch_trophy_icons();
    const std::string key = steam_key(n);
    const bool have = g_card.has(key), worn = g_card.wears(key), hot = g_hot == d->hwndItem;
    const auto name = g_trophy_names.find(n);
    draw_buffered(d, [&](HDC dc, int w, int h) {
        if (g_steam8 && name == g_trophy_names.end()) return;  // (RE8 has 56)
        const int side = std::min(w, h) - S(6), x = (w - side) / 2, y = (h - side) / 2;
        if (worn || (hot && have)) lay_shade(dc, x - S(3), y - S(3), side + S(6), side + S(6), worn ? 0xC22A22 : 0xD8D0C0, worn ? 255 : 120);
        if (const Layer* l = trophy_icon(n, side, have)) lay(dc, x, y, *l);
        else lay_shade(dc, x, y, side, side, have ? 0x7FC46B : 0xFFFFFF, have ? 90 : 24);
    });
    if (hot) set_text_if(IDC_CARD_NOTE, (name == g_trophy_names.end() ? L"Achievement " + std::to_wstring(at) : widen(name->second)) + (worn ? L": worn" : have ? L": click to wear it" : L": not earned yet"));
}
void draw_their_steam(HDC dc, int w, int h) {  // the whole page: every one of RE7's, the ones they have in colour
    const Trophies& t = g_their_trophies;
    trophies_known();
    fetch_trophy_icons();
    put_ink(dc, g_mf.name, 0xF1ECE2, L"Resident Evil 7 on Steam", RECT{0, 0, w, S(24)}, DT_LEFT | DT_VCENTER, 1);
    put_ink(dc, g.font, kMoldSoft, t.got < 0 ? L"not known" : trophies_words(t), RECT{0, 0, w, S(24)}, DT_RIGHT | DT_VCENTER);
    if (t.got < 0) { put_lines(dc, g.font, kMoldSoft, L"This player's launcher did not tell: it is older than build 13.185, or Steam has not shown RE7's page in their library yet.", RECT{0, S(34), w, h}); return; }
    int done = 0;
    for (uint64_t m = t.mask; m; m &= m - 1) ++done;
    const int count = std::max(1, static_cast<int>(std::distance(g_trophy_names.begin(), g_trophy_names.lower_bound(100)))), cols = 5, rows = (count + cols - 1) / cols, step = w / cols, top = S(30);
    const int high = std::min(S(44), (h - top - (done < t.got ? S(18) : 0)) / std::max(1, rows)), side = std::min(S(34), high - S(4));
    int n = 0;
    for (const auto& name : g_trophy_names) {
        if (name.first > 64) break;  // (RE8's)
        const int x = n % cols * step, y = top + n / cols * high;
        const bool have = (t.mask >> (name.first - 1)) & 1u;
        if (const Layer* l = trophy_icon(name.first, side, have)) lay(dc, x, y, *l);
        else lay_shade(dc, x, y, side, side, have ? 0x7FC46B : 0xFFFFFF, have ? 90 : 24);
        RECT rc{x + side + S(6), y, x + step - S(6), y + side};
        HGDIOBJ of = SelectObject(dc, g_mf.tiny);
        RECT m = rc;
        const std::wstring words = widen(name.second);
        DrawTextW(dc, words.c_str(), -1, &m, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
        SelectObject(dc, of);
        rc.top += std::max(0, (side - static_cast<int>(m.bottom - m.top)) / 2);
        put_lines(dc, g_mf.tiny, have ? 0xEDE8DE : 0x7F796F, words, rc);
        ++n;
    }
    if (done < t.got) put_ink(dc, g_mf.tiny, kMoldSoft, L"Steam names only " + std::to_wstring(done) + L" of the " + std::to_wstring(t.got) + L" they have.", RECT{0, top + rows * high, w, top + rows * high + S(18)});
}
void draw_their_card(const DRAWITEMSTRUCT* d) {
    draw_buffered(d, [&](HDC dc, int w, int h) {
        if (g_their_steam) return draw_their_steam(dc, w, h);  // (13.185)
        const ShownCard& c = g_their;
        const ShownProfile& p = g_their_all;
        const int pw = S(386), x = pw + S(28);
        std::wstring who = p.have && !p.character.empty() ? L"" : L"not known";
        if (who.empty()) for (const auto& k : character_choices()) if (p.character == k.key) { who = widen(k.label); if (const size_t cut = who.find(L" ("); cut != std::wstring::npos) who.resize(cut); }
        const std::wstring title = g_their_creator ? widen(pass_title(g_their_creator)) : c.have ? widen(rank_name(c.rank)) : std::wstring();
        CassetteLook f;  // (13.147) their cassette is their card
        f.t = c.tape, f.name = g_their_name, f.line = widen(c.tape.line), f.rank = title, f.character = p.character, f.worn = c.worn, f.marks = c.seen, f.creator = g_their_creator;
        draw_cassette(dc, 0, 0, pw - S(6), f);
        put_ink(dc, g_mf.rank, g_their_creator ? title_ink(g_their_creator) : 0xF1ECE2, !c.have ? L"No rank card" : g_their_creator ? std::wstring(g_their_creator == kPassRe8 ? L"Creator of RE8 co-op" : g_their_creator == kPassTester ? L"Tester of the mod" : L"Creator of the mod") : title, RECT{x, 0, w, S(34)}, DT_LEFT | DT_VCENTER, S(2));
        const int points = p.points();
        if (p.have) put_ink(dc, g.font, kMoldSoft, points_words(points, rank_of(points)), RECT{x, S(35), w, S(53)}), draw_rank_bar(dc, x, S(57), w - x, points, rank_of(points));
        const std::pair<std::wstring, std::wstring> rows[] = {{L"On RE7", hours_words(g_their_minutes) + (g_their_trophies.got < 0 ? L"" : L", " + trophies_words(g_their_trophies) + L" achievements")}, {L"Played together", c.have ? hours_words(c.minutes) : L"not known"},
            {L"Endless Nightmare", !c.have ? L"not known" : c.round ? L"round " + std::to_wstring(c.round) : L"not yet"}, {L"Best speedrun", p.have ? clock_words(p.speedrun_s) : L"not known"}, {L"Character", who}};
        for (int i = 0; i < 5; ++i) {
            const int ry = S(75) + i * S(27);
            put_ink(dc, g.font, 0xA39D91, rows[i].first, RECT{x, ry, w, ry + S(21)});
            put_ink(dc, g_mf.bold, 0xEDE8DE, rows[i].second, RECT{x, ry, w, ry + S(21)}, DT_RIGHT | DT_VCENTER);
            if (i < 4) lay_shade(dc, x, ry + S(23), w - x, 1, 0xFFFFFF, 26);
        }
        const int head = S(222);
        if (!p.have) {
            put_lines(dc, g.font, kMoldSoft, c.have ? L"This player's launcher is older than build 13.143: it shows the badges they wear, but not all of their achievements." : L"No rank card came from this player. Their launcher may be older than build 13.129, or they are not connected yet.", RECT{0, head + S(10), w, h});
            return;
        }
        put_ink(dc, g_mf.name, 0xF1ECE2, L"Achievements", RECT{0, head, w, head + S(24)}, DT_LEFT | DT_VCENTER, 1);
        put_ink(dc, g.font, kMoldSoft, std::to_wstring(p.got.size()) + L" of " + std::to_wstring(badges_there_are()), RECT{0, head, w, head + S(24)}, DT_RIGHT | DT_VCENTER);
        const int step = w / 6, side = S(40), top = head + S(31), first = g_their_more ? kTeamBadges : 0, half = g_their_more ? kVersusBadges : kRe7Badges, last = g_their_more ? static_cast<int>(badges().size()) : kTeamBadges, low = top + (half - first + 5) / 6 * S(52);  // (13.149) two pages of them
        lay_shade(dc, 0, low + S(2), w, 1, 0xFFFFFF, 34);
        put_ink(dc, g_mf.tiny, kMoldSoft, g_their_more ? L"Versus" : L"Resident Evil 8", RECT{0, low + S(6), w, low + S(22)});
        for (int i = first; i < last; ++i) {
            const int n = i < half ? i - first : i - half, bx = n % 6 * step, by = (i < half ? top : low + S(26)) + n / 6 * S(52);
            const auto* got = p.find(badges()[static_cast<size_t>(i)].key);
            draw_medal(dc, bx, by, side, i, got != nullptr, kSeeThrough, got && got->seen);
            const std::string day = got ? day_words(got->day) : std::string(badges()[static_cast<size_t>(i)].later ? "coming later" : "not yet");
            const std::wstring name = widen(badges()[static_cast<size_t>(i)].name);
            RECT rc{bx + side + S(6), by, bx + step - S(2), by + S(50)};
            HGDIOBJ of = SelectObject(dc, g_mf.slim);
            RECT m = rc;
            DrawTextW(dc, name.c_str(), -1, &m, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
            SelectObject(dc, of);
            const int tall = m.bottom - m.top;
            rc.top = by + std::max(0, (side - tall - S(15)) / 2);
            put_lines(dc, g_mf.slim, got ? 0xF1ECE2 : 0x969084, name, rc);
            put_ink(dc, g_mf.tiny, got ? 0xAAA396 : 0x7F796F, widen(!day.empty() ? day : g_their_creator == kPassTester ? "tester" : g_their_creator ? "creator" : "earned"), RECT{rc.left, rc.top + tall, rc.right, rc.top + tall + S(16)});
        }
    });
}
// (13.131) the third tab: every finish on a small cassette in the draft's colours, every sticker; a locked one says what opens it (13.147)
void draw_extra(const DRAWITEMSTRUCT* d, bool finish, int i) {
    const ui_theme::Palette pal = pal_now();
    const Extra& e = (finish ? finishes() : stickers())[static_cast<size_t>(i)];
    const bool open = finish ? g_card.reach() >= e.points : g_card.may_wear(i), hot = g_hot == d->hwndItem;
    const bool here = finish ? g_draft.finish == i : std::any_of(g_draft.sticks.begin(), g_draft.sticks.end(), [&](const Stick& k) { return k.id == i; });
    draw_buffered(d, [&](HDC dc, int w, int h) {
        lay_shade(dc, 0, 0, w, h, hot && open ? 0x3A332C : 0x050404, hot && open ? 190 : 120);
        if (here) for (const RECT& r : {RECT{0, 0, w, S(2)}, RECT{0, h - S(2), w, h}, RECT{0, 0, S(2), h}, RECT{w - S(2), 0, w, h}}) fill_box(dc, r.left, r.top, r.right, r.bottom, pal.accent_re7);
        const int text = S(17);
        if (finish) {
            Tape t = g_draft;
            t.finish = i;
            const int tw = std::min(w - S(10), static_cast<int>((h - text - S(8)) * kTapeW / kTapeH));
            lay(dc, (w - tw) / 2, S(5), tape_body(t, tw), open ? 256 : 90);
        } else draw_sticker(dc, w / 2.0, (h - text) / 2.0 + S(1), h - text - S(6), i, 0, open);
        const std::wstring locked = e.badge ? std::wstring(L"RE8 badge") : std::to_wstring(e.points) + (e.points == 1 ? L" point" : L" points");
        put_ink(dc, g_mf.small_name, here ? kMoldInk : open ? 0xCBC4B6 : 0x857E73, open ? widen(e.name) : locked, RECT{S(1), h - text - S(1), w - S(1), h - S(1)}, DT_CENTER | DT_VCENTER);
        focus_ring(dc, d, S(3), w, h);
    });
}
// (13.132) the fourth tab: a character's picture; a locked one says only its name and its points
void draw_pic_button(const DRAWITEMSTRUCT* d, int i) {
    const ui_theme::Palette pal = pal_now();
    const Picture* p = i ? &pictures()[static_cast<size_t>(i - 1)] : nullptr;
    const bool open = !p || g_card.reach() >= p->points, here = g_draft.pic == (p ? p->key : ""), hot = g_hot == d->hwndItem && open;
    const uint32_t face = hot ? shade(pal.panel, 14) : open ? pal.panel : mix_colour(pal.window, pal.panel, 90);
    draw_buffered(d, [&](HDC dc, int w, int h) {
        draw_smooth(dc, 0, 0, w, h, kSeeThrough, [&](HDC big, int k) {
            fill_round(big, 0, 0, w * k, h * k, S(6) * k, here ? pal.accent_re7 : pal.border);
            const int m = here ? S(2) : 1;
            fill_round(big, m * k, m * k, (w - m) * k, (h - m) * k, S(6) * k, face);
        });
        const int side = std::min(w - S(12), h - S(24)), left = (w - side) / 2;
        const int top = std::max(S(5), (h - S(20) - side) / 2);
        if (p) draw_picture(dc, left, top, side, p->key, open);
        if (p && !open) put_text(dc, g_lf.tiny, 0xA8A79E, std::to_wstring(p->points) + (p->points == 1 ? L" point" : L" points"), RECT{left, top, left + side, top + side}, DT_CENTER | DT_VCENTER);
        put_text(dc, g_lf.tiny, here ? pal.accent_re7 : open ? pal.text : pal.muted, p ? widen(p->name) : L"None", RECT{0, h - S(19), w, h - S(3)}, DT_CENTER | DT_VCENTER);
        if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
            RECT fr{S(3), S(3), w - S(3), h - S(3)};
            DrawFocusRect(dc, &fr);
        }
    });
}
bool draw_card_item(const DRAWITEMSTRUCT* d) {  // true: it was one of these pages'
    const int id = static_cast<int>(d->CtlID);
    if (id == IDC_CARD_TOP) draw_card_top(d);
    else if (id == IDC_TAPE_BIG || id == IDC_TAPE_BIG2 || id == IDC_TAPE_BIG3) draw_big_tape(d);
    else if (id >= IDC_PIC && id <= IDC_PIC + static_cast<int>(pictures().size())) draw_pic_button(d, id - IDC_PIC);
    else if (id >= IDC_FINISH && id < IDC_FINISH + static_cast<int>(finishes().size())) draw_extra(d, true, id - IDC_FINISH);
    else if (id >= IDC_STICKER && id < IDC_STICKER + static_cast<int>(stickers().size())) draw_extra(d, false, id - IDC_STICKER);
    else if (id == IDC_THEIR) draw_their_card(d);
    else if (id >= IDC_STEAM && id < IDC_STEAM + kSteamButtons) draw_steam_button(d, id - IDC_STEAM + 1);
    else if (id >= IDC_BADGE && id < IDC_BADGE + static_cast<int>(badges().size())) draw_badge_button(d, id - IDC_BADGE);
    else if (id >= IDC_SWATCH && id < IDC_SWATCH + 24) draw_swatch(d, id - IDC_SWATCH);
    else if (id >= IDC_TAPE && id < IDC_TAPE + static_cast<int>(kTapesMax)) draw_saved_tape(d, id - IDC_TAPE);
    else return false;
    return true;
}

// ---- what the buttons do
void show_page(int page, bool refresh);
void redraw_card() {
    for (const int id : {IDC_CARD_TOP, IDC_TAPE_BIG, IDC_TAPE_BIG2, IDC_TAPE_BIG3, IDC_THEIR}) InvalidateRect(GetDlgItem(g.hwnd, id), nullptr, FALSE);
    for (int i = 0; i < static_cast<int>(badges().size()); ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_BADGE + i), nullptr, FALSE);
    for (int i = 0; i < 24; ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_SWATCH + i), nullptr, FALSE);
    for (int i = 0; i < static_cast<int>(kTapesMax); ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_TAPE + i), nullptr, FALSE);
    for (int i = 0; i < static_cast<int>(finishes().size()); ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_FINISH + i), nullptr, FALSE);
    for (int i = 0; i < static_cast<int>(stickers().size()); ++i) if (i) InvalidateRect(GetDlgItem(g.hwnd, IDC_STICKER + i), nullptr, FALSE);
    for (int i = 0; i <= static_cast<int>(pictures().size()); ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_PIC + i), nullptr, FALSE);
    {   // (13.131) what comes next
        const int have = g_card.reach();
        show_if(IDC_FINISH + kFinishMaster, g.page == kPageExtras && g_card.creator == kPassCreator);  // (13.133)
        const Extra* next = nullptr;
        for (const auto* list : {&finishes(), &stickers()}) for (const auto& e : *list) if (!e.badge && e.points > have && e.points < kCreatorOnly && (!next || e.points < next->points)) next = &e;
 
        const Picture* np = nullptr;
        for (const auto& e : pictures()) if (e.points > have && (!np || e.points < np->points)) np = &e;
        set_text_if(IDC_PIC_NOTE, g_card.creator ? std::wstring(g_card.creator == kPassTester ? L"You are a tester: every picture is yours." : L"You are a creator: every picture is yours.") + std::wstring(L"\r\nThe one you choose is the photo on your card, for everybody in the lobby.") : L"You have " + std::to_wstring(have) + (have == 1 ? L" point. " : L" points. ") + (np ? L"Next picture: " + widen(np->name) + L", at " + std::to_wstring(np->points) + L"." : L"Every picture is unlocked.") + L"\r\nThe one you choose is the photo on your card, for everybody in the lobby. Badges give points.");
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_USE3), g_draft != g_card.tape);
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_SAVE3), g_card.saved.size() < kTapesMax);
        set_text_if(IDC_EXTRA_NOTE, g_card.creator ? std::wstring(g_card.creator == kPassRe8 ? L"You are the creator of RE8 co-op: everything here is unlocked." : g_card.creator == kPassTester ? L"You are a tester: everything here is unlocked." : L"You are the creator: everything is unlocked, and the Master tape is yours alone.") : L"You have " + std::to_wstring(have) + (have == 1 ? L" point. " : L" points. ") + (next ? L"Next to unlock: " + widen(next->name) + L", at " + std::to_wstring(next->points) + L"." : L"Everything is unlocked.") + L" Badges give points, and those of Resident Evil 8 open its stickers.");
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_USE2), g_draft != g_card.tape);
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_SAVE2), g_card.saved.size() < kTapesMax);
    }
    set_text_if(IDC_TAPE_HEAD, L"Your tapes (" + std::to_wstring(g_card.saved.size()) + L" of " + std::to_wstring(kTapesMax) + L")");
    const size_t on = g_card.worn.size();
    set_text_if(IDC_CARD_HINT, g_card.earned.empty() && !g_card.creator ? L"None yet. A grey one says what it is for." : on >= kWornMax ? L"Three are worn. Click one to take it off." : L"Click an earned badge to wear it (" + std::to_wstring(on) + L" of 3).");
    EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_DEL), g_tape_sel >= 0);
    EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_SAVE), g_card.saved.size() < kTapesMax);
    EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_USE), g_draft != g_card.tape);
    if (g.st_remote) InvalidateRect(g.st_remote, nullptr, FALSE);
}
void card_changed() {  // the others get it within seconds, the file at once
    tell_card();
    card_save();
    redraw_card();
}
void draft_shown() {  // another tape is in the editor
    SetDlgItemTextW(g.hwnd, IDC_TAPE_LINE, widen(g_draft.line).c_str());
    redraw_card();
}
void their_refresh() {  // (13.143) the profile's page stays up to date while it is open
    if (g.page != kPageTheir || g_their_row >= g_slot_cards.size()) return;
    const ShownProfile p = g_their_row < g_slot_profiles.size() ? g_slot_profiles[g_their_row] : ShownProfile{};
    const int m = g_their_row < g_slot_minutes.size() ? g_slot_minutes[g_their_row] : -1;
    ShownCard c = g_slot_cards[g_their_row];
    c.tape = g_other_tapes ? their_tape(c, p, g_their_creator) : Tape{};
    if (g_icon_news.exchange(false)) {  // (13.187: they are on the cassettes too)
        if (g_their_steam) InvalidateRect(GetDlgItem(g.hwnd, IDC_THEIR), nullptr, FALSE);
        if (g.page == kPageSteam) for (int i = 0; i < kSteamButtons; ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_STEAM + i), nullptr, FALSE);
        redraw_card();
    }
    const Trophies t = g_their_row < g_slot_trophies.size() ? g_slot_trophies[g_their_row] : Trophies{};
    if (p == g_their_all && m == g_their_minutes && c == g_their && t == g_their_trophies) return;
    g_their_trophies = t, g_their_all = p, g_their_minutes = m, g_their = c;
    InvalidateRect(GetDlgItem(g.hwnd, IDC_THEIR), nullptr, FALSE);
}
void their_half(bool more, bool steam = false) {  // (13.149) which badges their page shows; (13.185) or Steam's
    g_their_more = more, g_their_steam = steam;
    SetWindowTextW(GetDlgItem(g.hwnd, IDC_THEIR_MORE), steam ? L"First achievements" : more ? L"RE7 on Steam" : L"More achievements");
    InvalidateRect(GetDlgItem(g.hwnd, IDC_THEIR), nullptr, FALSE);
}
void their_card(size_t row, const std::wstring& name) {
    if (static_cast<int>(row) == g_slot_mine) return show_page(kPageCard, true);
    g_their = row < g_slot_cards.size() ? g_slot_cards[row] : ShownCard{};
    g_their_creator = row < g_slot_creator.size() ? g_slot_creator[row] : 0;
    g_their_name = g_their_title = name;
    g_their_row = row;  // (13.143)
    g_their_all = row < g_slot_profiles.size() ? g_slot_profiles[row] : ShownProfile{};
    g_their.tape = g_other_tapes ? their_tape(g_their, g_their_all, g_their_creator) : Tape{};  // (13.147)
    if (!g_other_tapes) g_their_all.character.clear();
    g_their_minutes = row < g_slot_minutes.size() ? g_slot_minutes[row] : -1;
    g_their_trophies = row < g_slot_trophies.size() ? g_slot_trophies[row] : Trophies{};
    their_half(false);
    show_page(kPageTheir, true);
}
bool card_command(int id, int code) {  // true: it was one of these pages'
    if (id == IDC_TAPE_USE2 || id == IDC_TAPE_USE3) id = IDC_TAPE_USE;
    if (id == IDC_TAPE_SAVE2 || id == IDC_TAPE_SAVE3) id = IDC_TAPE_SAVE;
    if (id == IDC_CARD_TAB3) return show_page(kPageExtras, true), redraw_card(), true;
    if (id == IDC_CARD_TAB6) return show_page(kPageTeam, true), true;  // (13.149)
    if (id == IDC_CARD_TAB7) return show_page(kPageVersus, true), true;
    if (id == IDC_CARD_TAB8) return show_page(kPageSteam, true), redraw_card(), true;  // (13.187)
    if (id == IDC_STEAM_GAME) {
        g_steam8 = !g_steam8;
        SetWindowTextW(GetDlgItem(g.hwnd, id), g_steam8 ? L"Show RE7's" : L"Show RE8's");
        for (int i = 0; i < kSteamButtons; ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_STEAM + i), nullptr, FALSE);
        return InvalidateRect(GetDlgItem(g.hwnd, id), nullptr, FALSE), true;
    }
    if (id >= IDC_STEAM && id < IDC_STEAM + kSteamButtons) {
        if (g_card.toggle(steam_key(id - IDC_STEAM + 1 + (g_steam8 ? 100 : 0)))) card_changed();
        for (int i = 0; i < kSteamButtons; ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_STEAM + i), nullptr, FALSE);
        return true;
    }
    if (id == IDC_THEIR_MORE) return their_half(!g_their_more && !g_their_steam, g_their_more), true;
    if (id == IDC_CARD_TAB4) return show_page(kPagePics, true), redraw_card(), true;  // (13.132)
    if (id >= IDC_PIC && id <= IDC_PIC + static_cast<int>(pictures().size())) {  // the first one: none
        const std::string key = id == IDC_PIC ? "" : pictures()[static_cast<size_t>(id - IDC_PIC - 1)].key;
        if (picture_open(key, g_card.reach())) g_draft.pic = key, redraw_card();
        return true;
    }
    if (id >= IDC_FINISH && id < IDC_FINISH + static_cast<int>(finishes().size())) {
        if (extra_open(finishes(), id - IDC_FINISH, g_card.reach())) g_draft.finish = id - IDC_FINISH, redraw_card();
        return true;
    }
    if (id > IDC_STICKER && id < IDC_STICKER + static_cast<int>(stickers().size())) return add_sticker(id - IDC_STICKER, nullptr), true;  // (13.147)
    if (id == IDC_NAV_CARD || id == IDC_CARD_TAB1) show_page(kPageCard, true);
    else if (id == IDC_CARD_TAB5) show_page(kPageCard8, true);  // (13.142)
    else if (id == IDC_CARD_TAB2) show_page(kPageTape, true), redraw_card();
    else if (id == IDC_THEIR_BACK) show_page(1, true);
    else if (id >= IDC_BADGE && id < IDC_BADGE + static_cast<int>(badges().size())) {
        if (g_card.toggle(badges()[static_cast<size_t>(id - IDC_BADGE)].key)) card_changed();
    } else if (id >= IDC_SWATCH && id < IDC_SWATCH + 24) {
        draft_part((id - IDC_SWATCH) / 6) = kSwatches[(id - IDC_SWATCH) / 6][(id - IDC_SWATCH) % 6];
        redraw_card();
    } else if (id >= IDC_SWATCH_MORE && id < IDC_SWATCH_MORE + 4) {
        static COLORREF own[16] = {};
        uint32_t& part = draft_part(id - IDC_SWATCH_MORE);
        CHOOSECOLORW cc{};
        cc.lStructSize = sizeof cc, cc.hwndOwner = g.hwnd, cc.rgbResult = rgb_of(part), cc.lpCustColors = own, cc.Flags = CC_FULLOPEN | CC_RGBINIT;
        if (ChooseColorW(&cc)) part = (static_cast<uint32_t>(GetRValue(cc.rgbResult)) << 16) | (static_cast<uint32_t>(GetGValue(cc.rgbResult)) << 8) | GetBValue(cc.rgbResult);
        redraw_card();
    } else if (id == IDC_TAPE_LINE) {
        if (code != EN_CHANGE || !g.controls_ready) return true;
        g_draft.line = clean_tape_line(narrow(get_text(GetDlgItem(g.hwnd, IDC_TAPE_LINE))));
        redraw_card();
    } else if (id >= IDC_TAPE && id < IDC_TAPE + static_cast<int>(kTapesMax)) {
        const size_t i = static_cast<size_t>(id - IDC_TAPE);
        if (i >= g_card.saved.size()) return true;
        g_tape_sel = static_cast<int>(i);
        g_draft = g_card.saved[i];
        draft_shown();
    } else if (id == IDC_TAPE_USE) {
        g_card.tape = g_draft;
        card_changed();
    } else if (id == IDC_TAPE_SAVE) {
        if (g_card.saved.size() >= kTapesMax) return true;
        g_card.saved.push_back(g_draft);
        g_tape_sel = static_cast<int>(g_card.saved.size()) - 1;
        card_changed();
    } else if (id == IDC_TAPE_DEL) {
        if (g_tape_sel < 0 || g_tape_sel >= static_cast<int>(g_card.saved.size())) return true;
        if (MessageBoxW(g.hwnd, L"Delete this saved tape? It cannot be brought back.", widen(ui_theme::app_title()).c_str(), MB_YESNO | MB_ICONQUESTION) != IDYES) return true;
        g_card.saved.erase(g_card.saved.begin() + g_tape_sel);
        g_tape_sel = -1;
        card_changed();
    } else if (id == IDC_OTHER_TAPES) {
        g_other_tapes = IsDlgButtonChecked(g.hwnd, IDC_OTHER_TAPES) == BST_CHECKED;
        save_ini();
        redraw_card();
    } else return false;
    return true;
}

#include "gui_titletape.inl"  // (13.185)

// ---- the facts, looked at while the window is open
void card_tick(const Status& st) {
    static ULONGLONG last = 0, looked = 0, saved = 0;
    const ULONGLONG now = GetTickCount64();
    const double dt = last ? std::min(1.0, static_cast<double>(now - last) / 1000.0) : 0;
    last = now;
    if (!g_demo && st.running && g.running_mode == Mode::Network && st.game_hooked && st.peer_active) g_card.together_s += dt, g_card_news = true;  // a real second player, both in the game
    if (const int was = g_card.creator; creator_look(), was != g_card.creator) tell_card(), redraw_card();
    if (looked && now - looked < 1000) return;
    looked = now;
    if (static bool once = false; g_demo && !once) once = true, demo_title_tapes();  // (13.185)
    tell_card();  // (13.143) also the character that is chosen now; the engine sends only what is new
    title_tapes_tick(st);  // (13.185)
    CardFacts f;
    // (13.130) the game that is being played: splitscreen is player 1's copy, else RE7's own folder. It counts only what goes on while RE7 runs and this window is open.
    static bool re7 = false;
    static ULONGLONG asked = 0;
    const bool local = g.local_on && !g.local_game.empty();
    const std::wstring game = get_text(g.gamedir);
    const fs::path home = local ? local_copy_dir(g.local_game, 1) : fs::path(game);
    if (!asked || now - asked >= 5000) asked = now, re7 = g_demo || (local ? local_game_pid(home) != 0 : find_running_re7().has_value());
    if (local || !game.empty()) {
        const fs::path dir = data_dir_for(home);
        std::error_code ec;
        f.folder = !local && fs::is_directory(dir, ec);
        read_script_facts(card_read(dir / L"re7mp_badges_out.json"), f);
        read_speedruns(card_read(dir / L"re7mp" / L"speedrun.json"), f);
    }
    const int round = g_card.round, helped = g_card.helped;
    const double run = g_card.speedrun_s;
    const bool taken = g_card.old_speedruns;
    std::time_t t = std::time(nullptr);
    std::tm day{};
    localtime_s(&day, &t);
    char today[16];
    std::strftime(today, sizeof today, "%Y-%m-%d", &day);
    RankCard::Now at;
    at.t = static_cast<double>(now) / 1000.0, at.game = re7;
    at.together = g_demo || (st.running && g.running_mode == Mode::Network && st.game_hooked && st.peer_active);
    std::vector<std::string> why;
    trophies_known(), trophies8_known();
    const std::string open_before = g_card.open_characters(false);
    auto fresh = g_card.watch(f, at, today, &why);
    {   // (13.142) Resident Evil 8: the file of croissant's mod, looked at only while re8.exe runs. The folder on its page comes first: in splitscreen the second game runs from a copy of its own.
        static std::optional<fs::path> re8;
        static ULONGLONG asked8 = 0;
        if (!g_demo && (!asked8 || now - asked8 >= 5000)) {
            asked8 = now, re8 = find_running_game(L"re8.exe");
            std::error_code ec;
            if (const fs::path box(re8_dir_text()); re8 && !box.empty() && fs::exists(data_dir_for(box) / L"coop8_badges.json", ec)) re8 = box;
        }
        Re8Facts v;
        if (re8) read_re8_facts(card_read(data_dir_for(*re8) / L"coop8_badges.json"), v);
        bool news = false;
        for (const auto& k : g_card.watch_re8(v, at.t, re8.has_value(), today, news, &why)) fresh.push_back(k);
        if (news) g_card_news = true;
    }
    for (const auto& w : why) log_line(w);
    for (const auto& k : g.engine.drain_witnessed())
        if (g_card.earned.count(k) && g_card.confirmed.insert(k).second) log_line("Another player's launcher saw it too: " + std::string(badges()[static_cast<size_t>(badge_at(k))].name) + " is witnessed now."), g_card_news = true, saved = 0;
    g.engine.set_witness(g_card.to_confirm(), g_card.can_confirm());
    for (const auto& k : fresh) log_line("Badge earned: " + std::string(badges()[static_cast<size_t>(badge_at(k))].name) + ". Rank: " + rank_name(g_card.rank()) + ".");
    const std::string open_now = g_card.open_characters(false);
    if (open_now != open_before) {  // (13.187)
        for (const auto& u : character_unlocks()) if (in_words(open_now, u.character) && !in_words(open_before, u.character))
            log_line(std::string("Character unlocked: ") + character_choices()[static_cast<size_t>(character_index(u.character))].label + ". Pick it on the page Character.");
        apply_character(true);  // the script's own panel learns it
        InvalidateRect(GetDlgItem(g.hwnd, IDC_CHAR_LIST), nullptr, FALSE), redraw_photo();
    }
    if (!fresh.empty() || open_now != open_before || round != g_card.round || helped != g_card.helped || run != g_card.speedrun_s || taken != g_card.old_speedruns) card_changed(), saved = now;
    else if (g_card_news && now - saved >= 60000) saved = now, card_changed();
}
