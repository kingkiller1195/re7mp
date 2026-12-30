// (13.129, docs/BADGES.md) THE RANK CARD AND THE CASSETTES: included by gui_look.inl. What a badge is earned for, the file and the line for the others: rank_card.hpp. Here is how it looks and what the
// buttons do. Pages: 14 the badges, 15 the cassette, 16 another player's card (a click on their tape in the lobby).
constexpr int kPageExtras = 17, kPagePics = 18;  // (13.131, 13.132)
constexpr int kPageCard8 = 19, kPageBadgesBoth = 58;  // (13.142) the badges of Resident Evil 8, and what both badge tabs show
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
    const ULONGLONG now = GetTickCount64();
    if (none || !g_pass.empty() || (at && now - at < 5000)) return;
    at = now;
    std::string p = card_read(exe_dir() / L"re7mp_creator.txt");
    while (!p.empty() && (p.back() == '\n' || p.back() == '\r' || p.back() == ' ')) p.pop_back();
    if (p.empty()) { none = true; return; }
    const int kind = creator_seen(my_steam_id(), p);
    if (!kind) return;
    g_pass = p, g_card.creator = kind;
    g.engine.set_pass(p);
    log_line(std::string("Welcome back, ") + (kind == kPassRe8 ? "creator of RE8 co-op" : "creator") + ". Your pass is good: everything is unlocked, and the lobby sees it.");
}
fs::path card_path() { return exe_dir() / L"re7mp_card.json"; }
void card_save() {
    if (save_card(card_path(), g_card)) g_card_news = false;
}
void card_start() {  // after re7mp.ini was read
    const CardLoad how = load_card(card_path(), g_card);
    if (how == CardLoad::FromBackup) log_line("Your rank card's file was damaged or edited. The last good copy is used.");
    if (how == CardLoad::Lost) {
        std::error_code ec;
        fs::copy_file(card_path(), exe_dir() / L"re7mp_card.damaged.json", fs::copy_options::overwrite_existing, ec);
        log_line("Your rank card's file cannot be read, and there is no good copy. A new card is started; the old file is kept as re7mp_card.damaged.json.");
    }
    if (g_demo && how == CardLoad::New) {  // only to look at
        g_card.round = 17, g_card.speedrun_s = 5 * 3600 + 760, g_card.together_s = 23 * 3600, g_card.old_speedruns = true;
        for (const char* k : {"fin", "two", "nig", "e6", "e11", "e16", "h1", "h10", "sr"}) g_card.earned[k] = "2026-12-29";
        g_card.confirmed = {"fin", "two", "nig"};
        for (const char* k : {"nig", "e16", "h10"}) g_card.toggle(k);
        g_card.tape = {0x1B2A24, 0xE4EFD8, 0x3E9B63, 0x8B3A2E, "do not rewind", 4, 5, "jack"};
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
void draw_medal(HDC dc, int x, int y, int size, int which, bool on, uint32_t behind, bool witnessed = false) {  // on = earned (else grey); witnessed: a green tick in its corner
    if (which < 0 || which >= static_cast<int>(badges().size()) || size < 4 || size > 1024) return;
    const auto open = [](int id) { const std::string png = load_resource(id); return png.empty() ? BannerArt{} : load_banner_art(png.data(), png.size(), true); };
    static const BannerArt re7 = open(kBadgesResourceId), re8 = open(kBadgesRe8ResourceId);  // (13.142)
    const BannerArt& sheet = which < kRe7Badges ? re7 : re8;
    const int place = which < kRe7Badges ? which : which - kRe7Badges;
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

void draw_star(HDC dc, int x, int y, int size, uint32_t behind) {  // (13.133)
    draw_smooth(dc, x, y, size, size, behind, [&](HDC big, int k) {
        const Pen100 p{big, 0, 0, size * k / 100.0};
        p.disc(50, 50, 49, 49, 0xA3121C), p.disc(50, 50, 44, 44, 0x17110F);
        std::vector<std::pair<double, double>> v;
        for (int i = 0; i < 10; ++i) { const double a = -1.5708 + i * 0.62832, r = i % 2 ? 15 : 38; v.push_back({50 + r * std::cos(a), 51 + r * std::sin(a)}); }
        for (int i = 0; i < 10; ++i) p.shape({{50, 51}, v[static_cast<size_t>(i)], v[static_cast<size_t>((i + 1) % 10)]}, 0xE9BA3C, 0.8);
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
    double turn = 0.4;
    const SteamFriendInfo* pic = nullptr;
};
// A cassette, w x h pixels: the label, and the window with the two reels under it. u = pixels for one of its units (a tape in the lobby: one logical pixel); what is taller than kSlotsH goes to both halves.
void draw_tape(HDC dc, int x, int y, int cw, int ch, uint32_t behind, double u, const TapeLook& f) {
    const ui_theme::Palette pal = pal_now();
    const auto Z = [&](double v) { return static_cast<int>(std::lround(v * u)); };
    const int more = std::max(0, ch - Z(ui_layout::kSlotsH - 2)), four = !f.title.empty() && !f.line.empty() && !f.state.empty(), low = Z(four ? 82 : 78) + more / 2;  // four lines: a little closer, on a label a little longer
    const uint32_t body = f.empty ? pal.window : finish_base(f.t.finish, f.t.body, behind), label = f.empty ? pal.panel : f.t.label, ink = f.empty ? pal.muted : ink_on(label), on_body = ink_on(body);
    const int cx = cw / 2 - (f.kick ? Z(28) : 0), rr = Z(14) + more / 7, reel = Z(!f.kick ? 34 : f.t.pic.empty() ? 27 : 30) + more / 7, half = reel + rr + Z(9), hh = rr + Z(3), ry = ch - Z(10) - hh;
    const uint32_t glass = f.empty ? pal.panel : mix_colour(body, on_body, 30);
    draw_smooth(dc, x, y, cw, ch, behind, [&](HDC big, int k) {
        fill_round(big, 0, 0, cw * k, ch * k, Z(12) * k, f.empty ? pal.border : mix_colour(body, on_body, 64));
        fill_round(big, k, k, (cw - 1) * k, (ch - 1) * k, Z(12) * k, body);
        if (!f.empty) paint_finish(big, f.t.finish, cw * k, ch * k, k, u, body);  // (13.131)
        fill_round(big, Z(10) * k, Z(9) * k, (cw - Z(10)) * k, low * k, Z(6) * k, label);
        if (!f.empty) fill_box(big, Z(10) * k, Z(14) * k, (cw - Z(10)) * k, Z(18) * k, f.t.stripe);
        if (!f.empty) for (int at = Z(80); at < low - Z(6); at += Z(14)) fill_box(big, Z(18) * k, at * k, (cw - Z(18)) * k, at * k + k, mix_colour(label, ink, 36));  // the label's empty lines
        fill_round(big, (cx - half) * k, (ry - hh) * k, (cx + half) * k, (ry + hh) * k, Z(8) * k, glass);
        for (const int side : {-1, 1}) {
            const int rx = (cx + side * reel) * k, at = ry * k, r = rr * k;
            fill_ellipse(big, rx - r, at - r, rx + r, at + r, f.empty ? pal.window : f.t.reel);
            fill_ellipse(big, rx - r / 2, at - r / 2, rx + r / 2, at + r / 2, f.empty ? pal.panel : 0xE9E4D6);
            if (!f.empty) for (int i = 0; i < 3; ++i) {
                const double a = f.turn + i * 2.0944;
                stroke_line(big, rx, at, rx + static_cast<int>(std::cos(a) * r * 0.42), at + static_cast<int>(std::sin(a) * r * 0.42), std::max(1, Z(2)) * k, 0x26262B);
            }
        }
    });
    if (!f.empty && !f.t.pic.empty()) {  // (13.132) small and sharp: not drawn enlarged as the shapes are
        const int side = std::min(2 * (reel - rr) - Z(2), 2 * hh);
        draw_picture(dc, x + cx - side / 2, y + ry + hh - side, side, f.t.pic);
    }
    const SizedFont card(L"Segoe Print", 15 * u, FW_BOLD), tiny(L"Segoe UI", 12 * u, FW_NORMAL);
    int left = x + Z(18), right = x + cw - Z(14);
    if (f.pic && cw > Z(200)) {
        draw_avatar(dc, RECT{left, y + Z(24), left + Z(38), y + Z(62)}, f.pic, f.name);
        left += Z(46);
    }
    if (!f.empty && f.t.sticker) draw_sticker(dc, right - Z(27), y + Z(44), Z(31), f.t.sticker, label);  // (13.131)
    const int text_end = !f.empty && f.t.sticker ? right - Z(29) : right;
    if (f.creator) {
        draw_star(dc, left, y + Z(four ? 20 : 22), Z(18), label);
        left += Z(22);
    }
    int medals = right;
    for (auto it = f.worn.rbegin(); it != f.worn.rend(); ++it) medals -= Z(21), draw_medal(dc, medals, y + Z(21), Z(20), badge_at(*it), true, label, std::find(f.marks.begin(), f.marks.end(), *it) != f.marks.end());
    put_text(dc, card.f, f.empty ? pal.muted : ink, f.name, RECT{left, y + Z(four ? 15 : 18), medals - Z(2), y + Z(four ? 39 : 43)}, DT_LEFT | DT_VCENTER);
    const uint32_t soft = f.empty ? pal.muted : mix_colour(ink, label, 50);
    int row = four ? 36 : 42;
    const int step = four ? 14 : 16;
    const auto one_line = [&](const std::wstring& t, uint32_t c, HFONT with) {
        if (t.empty()) return;
        put_text(dc, with, c, t, RECT{left, y + Z(row), text_end, y + Z(row + step + 1)}, DT_LEFT | DT_VCENTER);
        row += step;
    };
    one_line(f.line, ink, tiny.f);
    one_line(f.state, soft, tiny.f);
    if (!f.title.empty()) {
        const SizedFont bold(L"Segoe UI", 12 * u, FW_BOLD);
        one_line(f.title, ink == ink_on(0xFFFFFF) ? 0x8A5A00 : 0xE9BA3C, bold.f);
    }
    const uint32_t beside = mix_colour(on_body, body, 70);
    if (!f.hours.empty() && !f.kick) put_text(dc, tiny.f, beside, f.hours, RECT{x + cx + half + Z(6), y + ry - Z(10), x + cw - Z(12), y + ry + Z(10)}, DT_LEFT | DT_VCENTER);
    if (!f.hours.empty() && f.kick && cw > Z(250)) put_text(dc, tiny.f, beside, f.hours, RECT{x + Z(14), y + ry - Z(10), x + cx - half - Z(6), y + ry + Z(10)}, DT_LEFT | DT_VCENTER);
}

#include "gui_mold.inl"

std::wstring hours_words(int minutes) { return minutes < 0 ? L"not known" : minutes < 60 ? std::to_wstring(minutes) + L" min" : std::to_wstring(minutes / 60) + L" h"; }
std::wstring my_name_shown() { std::wstring n = widen(my_name());  // (13.134: over Steam the Steam name)
    return n.empty() ? L"You" : n; }

// (13.143) my card: the photo with the rank's mold, the rank, the numbers
void draw_card_top(const DRAWITEMSTRUCT* d) {
    if (g_re7_minutes == -2) g_re7_minutes = g_demo ? 313 * 60 : my_re7_minutes();
    draw_buffered(d, [&](HDC dc, int w, int) {
        const ShownCard my = g_card.shown();
        const int points = g_card.points(), rank = rank_of(points), pw = S(292), ph = S(150), band = S(my.tape.finish ? 8 : 4), foot = ph - band;
        lay(dc, 0, 0, player_photo(photo_key(my.tape, own_character()), pw, ph, my.rank, 42));
        draw_band(dc, 0, foot, pw, band, my.tape);
        int left = S(13);
        if (g_card.creator) draw_star(dc, left, foot - S(50), S(20), kSeeThrough), left += S(26);
        int medals = pw - S(8);
        for (auto it = my.worn.rbegin(); it != my.worn.rend(); ++it) medals -= S(36), draw_medal(dc, medals, foot - S(41), S(34), badge_at(*it), true, kSeeThrough, my.marked(*it));
        put_ink(dc, g_mf.big, 0xF1ECE2, my_name_shown(), RECT{left, foot - S(56), pw - S(8), foot - S(26)}, DT_LEFT | DT_VCENTER, 1);
        put_ink(dc, g.font, 0xCBC4B6, widen(my.tape.line), RECT{S(13), foot - S(28), medals - S(4), foot - S(8)});
        if (my.tape.sticker) draw_sticker(dc, pw - S(44), S(8), S(36), my.tape.sticker, kSeeThrough);
        const int x = pw + S(20);
        put_ink(dc, g_mf.rank, g_card.creator ? kGold : 0xF1ECE2, g_card.creator ? widen(pass_title(g_card.creator)) : widen(rank_name(rank)), RECT{x, 0, w, S(34)}, DT_LEFT | DT_VCENTER, S(2));
        put_ink(dc, g.font, kMoldSoft, points_words(points, rank), RECT{x, S(35), w, S(53)});
        draw_rank_bar(dc, x, S(57), std::min(w - x, S(300)), points, rank);
        const std::pair<std::wstring, std::wstring> rows[] = {{L"Played together", hours_words(static_cast<int>(g_card.together_s / 60))}, {L"On RE7", hours_words(g_re7_minutes)},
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
    const bool have = g_card.earned.count(b.key) != 0, worn = g_card.wears(b.key), hot = g_hot == d->hwndItem && have, seen = have && g_card.confirmed.count(b.key) != 0;
    draw_buffered(d, [&](HDC dc, int w, int h) {
        if (have) lay_plate(dc, 0, 0, w, h, i, hot ? 1.7 : 1.0);
        else lay_shade(dc, 0, 0, w, h, 0x050404, 140);
        if (worn) lay_red(dc, 0, 0, S(5), h);
        draw_badge_mold(dc, S(8), (h - S(48)) / 2, S(48), i, have, seen);
        RECT rc{S(63), 0, w - S(3), h};
        const std::wstring name = widen(b.name), how = widen(std::string(worn ? "Worn" : have ? "Earned" : b.how) + (seen ? ", witnessed" : ""));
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
        draw_smooth(dc, 0, 0, w, h, ground(), [&](HDC big, int k) {
            fill_ellipse(big, 0, 0, w * k, h * k, here ? pal.accent_re7 : hot ? pal.text : pal.border);
            const int e = here ? S(3) : std::max(1, S(1));
            fill_ellipse(big, e * k, e * k, (w - e) * k, (h - e) * k, c);
        });
    });
}
void draw_big_tape(const DRAWITEMSTRUCT* d) {
    const ui_theme::Palette pal = pal_now();
    draw_buffered(d, [&](HDC dc, int w, int h) {
        TapeLook t;
        t.t = g_draft, t.name = my_name_shown(), t.line = widen(g_draft.line), t.creator = g_card.creator, t.state = g_card.creator ? widen(pass_title(g_card.creator)) : widen(rank_name(rank_of(g_card.points()))), t.worn = g_card.worn, t.marks = g_card.shown().seen;
        draw_tape(dc, 0, 0, w, h, ground(), static_cast<double>(h) / ui_layout::kSlotsH, t);
    });
}
void draw_saved_tape(const DRAWITEMSTRUCT* d, int i) {
    const ui_theme::Palette pal = pal_now();
    draw_buffered(d, [&](HDC dc, int w, int h) {
        const int e = S(3);
        TapeLook t;
        t.empty = i >= static_cast<int>(g_card.saved.size());
        if (!t.empty) {
            t.t = g_card.saved[static_cast<size_t>(i)];
            t.name = widen(t.t.line);
            t.state = t.t == g_card.tape ? L"in use" : L"";
        }
        const bool sel = i == g_tape_sel && !t.empty;
        if (sel || g_hot == d->hwndItem) draw_smooth(dc, 0, 0, w, h, ground(), [&](HDC big, int k) { fill_round(big, 0, 0, w * k, h * k, S(12) * k, sel ? pal.accent_re7 : pal.border); });
        draw_tape(dc, e, e, w - 2 * e, h - 2 * e, sel ? pal.accent_re7 : g_hot == d->hwndItem ? pal.border : ground(), static_cast<double>(h - 2 * e) / (ui_layout::kSlotsH - 2), t);
    });
}
// (13.143, the owner: "being able to see all of someones profile details like how many hours on re7, rank and what achievements they have") ANOTHER PLAYER: the photo, the numbers, the rank and every achievement
void draw_their_card(const DRAWITEMSTRUCT* d) {
    draw_buffered(d, [&](HDC dc, int w, int h) {
        const ShownCard& c = g_their;
        const ShownProfile& p = g_their_all;
        const int pw = S(226), ph = S(318), band = S(c.tape.finish ? 9 : 5), foot = ph - band;
        lay(dc, 0, 0, player_photo(photo_key(c.tape, p.character), pw, ph, c.have ? c.rank : 0, 54));
        draw_band(dc, 0, foot, pw, band, c.tape);
        int y = foot - S(c.worn.empty() ? 52 : 94), left = S(14);
        if (g_their_creator) draw_star(dc, left, y + S(5), S(20), kSeeThrough), left += S(26);
        put_ink(dc, g_mf.big, 0xF1ECE2, g_their_name, RECT{left, y, pw - S(8), y + S(30)}, DT_LEFT | DT_VCENTER, 1);
        put_ink(dc, g.font, 0xCBC4B6, widen(c.tape.line), RECT{S(14), y + S(28), pw - S(8), y + S(46)});
        left = S(11);
        for (const auto& k : c.worn) draw_medal(dc, left, foot - S(46), S(40), badge_at(k), true, kSeeThrough, c.marked(k)), left += S(44);
        if (c.tape.sticker) draw_sticker(dc, pw - S(50), S(9), S(41), c.tape.sticker, kSeeThrough);
        std::wstring who = p.have && !p.character.empty() ? L"" : L"not known";
        if (who.empty()) for (const auto& x : character_choices()) if (p.character == x.key) { who = widen(x.label); if (const size_t cut = who.find(L" ("); cut != std::wstring::npos) who.resize(cut); }
        const std::pair<std::wstring, std::wstring> rows[] = {{L"On RE7", hours_words(g_their_minutes)}, {L"Played together", c.have ? hours_words(c.minutes) : L"not known"},
            {L"Endless Nightmare", !c.have ? L"not known" : c.round ? L"round " + std::to_wstring(c.round) : L"not yet"}, {L"Best speedrun", p.have ? clock_words(p.speedrun_s) : L"not known"}, {L"Character", who}};
        for (int i = 0; i < 5; ++i) {
            const int ry = ph + S(14) + i * S(29);
            put_ink(dc, g.font, 0xA39D91, rows[i].first, RECT{0, ry, pw, ry + S(22)});
            put_ink(dc, g_mf.bold, 0xEDE8DE, rows[i].second, RECT{0, ry, pw, ry + S(22)}, DT_RIGHT | DT_VCENTER);
            if (i < 4) lay_shade(dc, 0, ry + S(25), pw, 1, 0xFFFFFF, 26);
        }
        const int x = pw + S(24);
        if (!c.have) {
            put_ink(dc, g_mf.rank, 0xF1ECE2, L"No rank card", RECT{x, 0, w, S(34)}, DT_LEFT | DT_VCENTER, S(2));
            put_lines(dc, g.font, kMoldSoft, L"No rank card came from this player. Their launcher may be older than build 13.129, or they are not connected yet.", RECT{x, S(40), w, h});
            return;
        }
        put_ink(dc, g_mf.rank, g_their_creator ? kGold : 0xF1ECE2, g_their_creator ? std::wstring(g_their_creator == kPassRe8 ? L"Creator of RE8 co-op" : L"Creator of the mod") : widen(rank_name(c.rank)), RECT{x, 0, w, S(34)}, DT_LEFT | DT_VCENTER, S(2));
        if (!p.have) {
            put_lines(dc, g.font, kMoldSoft, L"This player's launcher is older than build 13.143: it shows the badges they wear, but not all of their achievements.", RECT{x, S(40), w, h});
            return;
        }
        const int points = p.points();
        put_ink(dc, g.font, kMoldSoft, points_words(points, rank_of(points)), RECT{x, S(35), w, S(53)});
        draw_rank_bar(dc, x, S(57), w - x, points, rank_of(points));
        put_ink(dc, g_mf.name, 0xF1ECE2, L"Achievements", RECT{x, S(75), w, S(99)}, DT_LEFT | DT_VCENTER, 1);
        put_ink(dc, g.font, kMoldSoft, std::to_wstring(p.got.size()) + L" of " + std::to_wstring(badges().size()), RECT{x, S(75), w, S(99)}, DT_RIGHT | DT_VCENTER);
        const int step = (w - x) / 3, side = S(36), low = S(106) + (kRe7Badges + 2) / 3 * S(44);
        lay_shade(dc, x, low + S(3), w - x, 1, 0xFFFFFF, 34);
        put_ink(dc, g_mf.tiny, kMoldSoft, L"Resident Evil 8", RECT{x, low + S(7), w, low + S(23)});
        for (int i = 0; i < static_cast<int>(badges().size()); ++i) {
            const int n = i < kRe7Badges ? i : i - kRe7Badges, bx = x + n % 3 * step, by = (i < kRe7Badges ? S(106) : low + S(28)) + n / 3 * S(44);
            const auto* got = p.find(badges()[static_cast<size_t>(i)].key);
            draw_medal(dc, bx, by, side, i, got != nullptr, kSeeThrough, got && got->seen);
            const std::string day = got ? day_words(got->day) : std::string("not yet");
            const std::wstring name = widen(badges()[static_cast<size_t>(i)].name);
            put_ink(dc, text_wide(dc, g_mf.row, name) > step - side - S(12) ? g_mf.slim : g_mf.row, got ? 0xF1ECE2 : 0x969084, name, RECT{bx + side + S(8), by, bx + step - S(2), by + S(19)});
            put_ink(dc, g_mf.tiny, got ? 0xAAA396 : 0x7F796F, widen(day.empty() ? "earned" : day), RECT{bx + side + S(8), by + S(18), bx + step - S(2), by + S(35)});
        }
    });
}
// (13.131) the third tab: every finish on a small tape in the draft's colours, every sticker; a locked one says its points
void draw_extra(const DRAWITEMSTRUCT* d, bool finish, int i) {
    const ui_theme::Palette pal = pal_now();
    const Extra& e = (finish ? finishes() : stickers())[static_cast<size_t>(i)];
    const bool open = g_card.reach() >= e.points, here = (finish ? g_draft.finish : g_draft.sticker) == i, hot = g_hot == d->hwndItem && open;
    const uint32_t face = hot ? shade(pal.panel, dark_now() ? 14 : -12) : open ? pal.panel : mix_colour(pal.window, pal.panel, 90);
    draw_buffered(d, [&](HDC dc, int w, int h) {
        draw_smooth(dc, 0, 0, w, h, ground(), [&](HDC big, int k) {
            fill_round(big, 0, 0, w * k, h * k, S(6) * k, here ? pal.accent_re7 : pal.border);
            const int m = here ? S(2) : 1;
            fill_round(big, m * k, m * k, (w - m) * k, (h - m) * k, S(6) * k, face);
        });
        const int text = S(34);
        if (finish) {
            const int tw = w - S(16), th = h - text - S(10);
            const uint32_t b = finish_base(i, g_draft.body, face);
            draw_smooth(dc, S(8), S(8), tw, th, face, [&](HDC big, int k) {
                fill_round(big, 0, 0, tw * k, th * k, S(10) * k, open ? mix_colour(b, ink_on(b), 64) : pal.border);
                fill_round(big, k, k, (tw - 1) * k, (th - 1) * k, S(10) * k, b);
                paint_finish(big, i, tw * k, th * k, k, S(1000) / 1000.0, b);
            });
        } else if (i) draw_sticker(dc, (w - S(40)) / 2, S(6), S(40), i, face, open);
        put_text(dc, g_lf.tiny, open ? pal.text : pal.muted, widen(e.name), RECT{S(3), h - text, w - S(3), h - S(18)}, DT_CENTER | DT_VCENTER);
        put_text(dc, g_lf.tiny, here ? pal.accent_re7 : pal.muted, here ? L"on" : open ? L"" : std::to_wstring(e.points) + (e.points == 1 ? L" point" : L" points"), RECT{S(3), h - S(19), w - S(3), h - S(4)}, DT_CENTER | DT_VCENTER);
        if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
            RECT fr{S(3), S(3), w - S(3), h - S(3)};
            DrawFocusRect(dc, &fr);
        }
    });
}
// (13.132) the fourth tab: a character's picture; a locked one says only its name and its points
void draw_pic_button(const DRAWITEMSTRUCT* d, int i) {
    const ui_theme::Palette pal = pal_now();
    const Picture* p = i ? &pictures()[static_cast<size_t>(i - 1)] : nullptr;
    const bool open = !p || g_card.reach() >= p->points, here = g_draft.pic == (p ? p->key : ""), hot = g_hot == d->hwndItem && open;
    const uint32_t face = hot ? shade(pal.panel, dark_now() ? 14 : -12) : open ? pal.panel : mix_colour(pal.window, pal.panel, 90);
    draw_buffered(d, [&](HDC dc, int w, int h) {
        draw_smooth(dc, 0, 0, w, h, ground(), [&](HDC big, int k) {
            fill_round(big, 0, 0, w * k, h * k, S(6) * k, here ? pal.accent_re7 : pal.border);
            const int m = here ? S(2) : 1;
            fill_round(big, m * k, m * k, (w - m) * k, (h - m) * k, S(6) * k, face);
        });
        const int side = std::min(w - S(12), h - S(24)), left = (w - side) / 2;
        const int top = std::max(S(5), (h - S(20) - side) / 2);
        if (p) draw_picture(dc, left, top, side, p->key, open);
        if (p && !open) put_text(dc, g_lf.tiny, 0xA8A79E, std::to_wstring(p->points) + (p->points == 1 ? L" point" : L" points"), RECT{left, top, left + side, top + side}, DT_CENTER | DT_VCENTER);
        put_text(dc, g_lf.tiny, here ? pal.accent_re7 : open ? pal.text : pal.muted, p ? widen(p->name) : L"None", RECT{S(2), h - S(19), w - S(2), h - S(3)}, DT_CENTER | DT_VCENTER);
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
    for (int i = 0; i < static_cast<int>(stickers().size()); ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_STICKER + i), nullptr, FALSE);
    for (int i = 0; i <= static_cast<int>(pictures().size()); ++i) InvalidateRect(GetDlgItem(g.hwnd, IDC_PIC + i), nullptr, FALSE);
    {   // (13.131) what comes next
        const int have = g_card.reach();
        show_if(IDC_FINISH + kFinishMaster, g.page == kPageExtras && g_card.creator == kPassCreator);  // (13.133)
        const Extra* next = nullptr;
        for (const auto* list : {&finishes(), &stickers()}) for (const auto& e : *list) if (e.points > have && e.points < kCreatorOnly && (!next || e.points < next->points)) next = &e;
 
        const Picture* np = nullptr;
        for (const auto& e : pictures()) if (e.points > have && (!np || e.points < np->points)) np = &e;
        set_text_if(IDC_PIC_NOTE, g_card.creator ? std::wstring(L"You are a creator: every picture is yours.\r\nThe one you choose is the photo on your card, for everybody in the lobby.") : L"You have " + std::to_wstring(have) + (have == 1 ? L" point. " : L" points. ") + (np ? L"Next picture: " + widen(np->name) + L", at " + std::to_wstring(np->points) + L"." : L"Every picture is unlocked.") + L"\r\nThe one you choose is the photo on your card, for everybody in the lobby. Badges give points.");
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_USE3), g_draft != g_card.tape);
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_SAVE3), g_card.saved.size() < kTapesMax);
        set_text_if(IDC_EXTRA_NOTE, g_card.creator ? std::wstring(g_card.creator == kPassRe8 ? L"You are the creator of RE8 co-op: everything here is unlocked." : L"You are the creator: everything is unlocked, and the Master tape is yours alone.") : L"You have " + std::to_wstring(have) + (have == 1 ? L" point. " : L" points. ") + (next ? L"Next to unlock: " + widen(next->name) + L", at " + std::to_wstring(next->points) + L"." : L"Everything is unlocked.") + L" Badges give points.");
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_USE2), g_draft != g_card.tape);
        EnableWindow(GetDlgItem(g.hwnd, IDC_TAPE_SAVE2), g_card.saved.size() < kTapesMax);
    }
    set_text_if(IDC_TAPE_HEAD, L"Your tapes (" + std::to_wstring(g_card.saved.size()) + L" of " + std::to_wstring(kTapesMax) + L")");
    const size_t on = g_card.worn.size();
    set_text_if(IDC_CARD_HINT, g_card.earned.empty() ? L"None yet. A grey one says what it is for." : on >= kWornMax ? L"Three are worn. Click one to take it off." : L"Click an earned badge to wear it (" + std::to_wstring(on) + L" of 3).");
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
    if (!g_other_tapes || c.tape.finish == kFinishMaster) c.tape = g_their.tape;
    if (p == g_their_all && m == g_their_minutes && c == g_their) return;
    g_their_all = p, g_their_minutes = m, g_their = c;
    InvalidateRect(GetDlgItem(g.hwnd, IDC_THEIR), nullptr, FALSE);
}
void their_card(size_t row, const std::wstring& name) {
    if (static_cast<int>(row) == g_slot_mine) return show_page(kPageCard, true);
    g_their = row < g_slot_cards.size() ? g_slot_cards[row] : ShownCard{};
    g_their_creator = row < g_slot_creator.size() ? g_slot_creator[row] : 0;
    if (g_their_creator != kPassCreator && g_their.tape.finish == kFinishMaster) g_their.tape.finish = 0;
    if (!g_other_tapes) g_their.tape = Tape{};
    g_their_name = g_their_title = name;
    g_their_row = row;  // (13.143)
    g_their_all = row < g_slot_profiles.size() ? g_slot_profiles[row] : ShownProfile{};
    if (!g_other_tapes) g_their_all.character.clear();
    g_their_minutes = row < g_slot_minutes.size() ? g_slot_minutes[row] : -1;
    show_page(kPageTheir, true);
}
bool card_command(int id, int code) {  // true: it was one of these pages'
    if (id == IDC_TAPE_USE2 || id == IDC_TAPE_USE3) id = IDC_TAPE_USE;
    if (id == IDC_TAPE_SAVE2 || id == IDC_TAPE_SAVE3) id = IDC_TAPE_SAVE;
    if (id == IDC_CARD_TAB3) return show_page(kPageExtras, true), redraw_card(), true;
    if (id == IDC_CARD_TAB4) return show_page(kPagePics, true), redraw_card(), true;  // (13.132)
    if (id >= IDC_PIC && id <= IDC_PIC + static_cast<int>(pictures().size())) {  // the first one: none
        const std::string key = id == IDC_PIC ? "" : pictures()[static_cast<size_t>(id - IDC_PIC - 1)].key;
        if (picture_open(key, g_card.reach())) g_draft.pic = key, redraw_card();
        return true;
    }
    for (const bool fin : {true, false}) {
        const auto& list = fin ? finishes() : stickers();
        const int i = id - (fin ? IDC_FINISH : IDC_STICKER);
        if (i < 0 || i >= static_cast<int>(list.size())) continue;
        if (extra_open(list, i, g_card.reach())) (fin ? g_draft.finish : g_draft.sticker) = i, redraw_card();
        return true;
    }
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
    tell_card();  // (13.143) also the character that is chosen now; the engine sends only what is new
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
    const int round = g_card.round;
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
    for (const auto& k : fresh) log_line("Badge earned: " + std::string(badges()[static_cast<size_t>(badge_at(k))].name) + ". Rank: " + rank_name(rank_of(g_card.points())) + ".");
    if (!fresh.empty() || round != g_card.round || run != g_card.speedrun_s || taken != g_card.old_speedruns) card_changed(), saved = now;
    else if (g_card_news && now - saved >= 60000) saved = now, card_changed();
}
