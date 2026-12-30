// (13.108) THE LAUNCHER'S NEW WINDOW: included by gui_win.cpp, inside its namespace. The owner: "im considering making it look less like a random windows exe".
// A menu on the left, a heading, the pages, one status line at the bottom and a title bar of its own, as EVIDENCE TAPES on a shelf (the owner chose it from three looks).
// Everything here is drawn by this code, from shapes and noise. The one picture, behind the heading, is Steam's own of the game from the player's PC (banner_art_win.hpp): it is
// never part of this program, and without it the heading is plain. The owner: "I also liked that original artwork that was a part of old launcher".
namespace shell {
constexpr int kNavW = 184, kTitleH = 36, kHeadH = 64, kFootH = 30;  // logical pixels
constexpr int kW = ui_layout::kShellW, kH = ui_layout::kShellH, kOpenW = ui_layout::kShellOpenW;  // the laid-out size (also the smallest), and how wide it opens
constexpr int kX = kNavW + 12, kRight = kW - 12;                    // where a page's controls start and end
}  // namespace shell
constexpr int kPageChar = 10, kPageRules = 11, kPageSaves = 12, kPageLog = 13;

struct LookFonts { HFONT head = nullptr, card = nullptr, start = nullptr, nav = nullptr, tiny = nullptr, mono = nullptr, book = nullptr, book_head = nullptr; } g_lf;
void make_look_fonts() {
    for (HFONT* f : {&g_lf.head, &g_lf.card, &g_lf.start, &g_lf.nav, &g_lf.tiny, &g_lf.mono, &g_lf.book, &g_lf.book_head}) if (*f) { DeleteObject(*f); *f = nullptr; }
    const auto make_font = [](const wchar_t* face, int px, int weight, bool italic = false) {
        return CreateFontW(-S(px), 0, 0, 0, weight, italic, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    };
    g_lf.head = make_font(L"Consolas", 27, FW_BOLD);
    g_lf.card = make_font(L"Segoe Print", 15, FW_BOLD);
    g_lf.start = make_font(L"Consolas", 23, FW_BOLD);
    g_lf.nav = make_font(L"Segoe Print", 13, FW_BOLD);
    g_lf.book = make_font(L"Georgia", 14, FW_NORMAL);  // Resident Evil 8's page
    g_lf.book_head = make_font(L"Georgia", 28, FW_NORMAL);
    g_lf.tiny = make_font(L"Segoe UI", 12, FW_NORMAL);
    g_lf.mono = make_font(L"Consolas", 15, FW_BOLD);
}

// ---- small helpers
uint32_t noise_at(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (h ^ (h >> 16)) & 255u;
}
double soft_noise(double x, double y) {  // 0 to 1, without steps
    const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
    double fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx), fy = fy * fy * (3 - 2 * fy);
    const double a = noise_at(xi, yi), b = noise_at(xi + 1, yi), c = noise_at(xi, yi + 1), d = noise_at(xi + 1, yi + 1);
    return ((a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy) / 255.0;
}
uint32_t shade(uint32_t c, double by) {
    const auto ch = [&](int s) { return static_cast<uint32_t>(std::clamp(static_cast<int>((c >> s) & 255u) + static_cast<int>(by), 0, 255)) << s; };
    return ch(16) | ch(8) | ch(0);
}
void fill_box(HDC dc, int l, int t, int r, int b, uint32_t col) {
    RECT rc{l, t, r, b};
    HBRUSH br = CreateSolidBrush(rgb_of(col));
    FillRect(dc, &rc, br);
    DeleteObject(br);
}
void put_text(HDC dc, HFONT f, uint32_t col, const std::wstring& t, RECT rc, UINT how) {
    HGDIOBJ old = SelectObject(dc, f ? f : g.font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, rgb_of(col));
    DrawTextW(dc, t.c_str(), -1, &rc, how | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, old);
}
// ---- (13.143) words on a picture: a soft dark edge under them, so that they can be read on a picture; `wide`: room between the letters
int put_ink(HDC dc, HFONT f, uint32_t col, const std::wstring& t, RECT rc, UINT how = DT_LEFT | DT_VCENTER, int wide = 0) {  // how wide they came out
    HGDIOBJ of = SelectObject(dc, f ? f : g.font);
    const int old = SetTextCharacterExtra(dc, wide);
    SIZE sz{};
    GetTextExtentPoint32W(dc, t.c_str(), static_cast<int>(t.size()), &sz);
    SetBkMode(dc, TRANSPARENT);
    for (const POINT o : {POINT{0, S(1)}, POINT{S(1), S(1)}, POINT{0, 0}}) {
        RECT r{rc.left + o.x, rc.top + o.y, rc.right + o.x, rc.bottom + o.y};
        SetTextColor(dc, rgb_of(o.y ? 0x080707 : col));
        DrawTextW(dc, t.c_str(), -1, &r, how | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    SetTextCharacterExtra(dc, old);
    SelectObject(dc, of);
    return sz.cx;
}
int text_wide(HDC dc, HFONT f, const std::wstring& t) {
    HGDIOBJ of = SelectObject(dc, f ? f : g.font);
    SIZE sz{};
    GetTextExtentPoint32W(dc, t.c_str(), static_cast<int>(t.size()), &sz);
    SelectObject(dc, of);
    return sz.cx;
}
struct MoldFonts { HFONT slim = nullptr, head = nullptr, rank = nullptr, name = nullptr, big = nullptr, nav = nullptr, nav_on = nullptr, start = nullptr, row = nullptr, tiny = nullptr, bold = nullptr; } g_mf;
void make_mold_fonts() {
    const auto make = [](HFONT& f, const wchar_t* face, int px, int weight) {
        if (f) DeleteObject(f);
        f = CreateFontW(-S(px), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    };
    make(g_mf.head, L"Bahnschrift Light", 29, FW_LIGHT), make(g_mf.rank, L"Bahnschrift Light", 26, FW_LIGHT), make(g_mf.name, L"Bahnschrift", 18, FW_NORMAL), make(g_mf.big, L"Bahnschrift", 24, FW_NORMAL);
    make(g_mf.nav, L"Bahnschrift Light", 16, FW_LIGHT), make(g_mf.nav_on, L"Bahnschrift", 16, FW_NORMAL), make(g_mf.start, L"Bahnschrift", 21, FW_NORMAL), make(g_mf.row, L"Bahnschrift", 14, FW_NORMAL);
    make(g_mf.slim, L"Bahnschrift Condensed", 14, FW_NORMAL), make(g_mf.tiny, L"Segoe UI", 12, FW_NORMAL), make(g_mf.bold, L"Segoe UI", 13, FW_SEMIBOLD);
}

bool books() { return g.page == 2; }  // Resident Evil 8: old books on a cold shelf instead of tapes
uint32_t bar_colour() { return books() ? 0x090C11 : 0x0B0B0D; }  // the title bar; dark in both colour modes, like the shelf and the camcorder's screen
uint32_t bar_ink() { return 0xC9C6BC; }

HWND g_hot = nullptr;  // the owner-drawn button the mouse is on

// ---- the headings
std::wstring g_their_title;  // (13.143) whose profile is shown
struct Heading { std::wstring title, sub; };
bool balance_page(int p) { return p == kPageBalPresets || p == kPageBalAdvanced || p == kPageBalBosses || p == kPageBalSupplies || p == kPageBalDlcs; }
Heading heading_of(int page) {
    if (balance_page(page)) return {L"Balancing", L"how tough enemies and bosses are"};
    switch (page) {
        case 2: return {L"Resident Evil 8", L"co-op by croissant"};
        case 3: return {L"BioRand 7", L"randomizer"};
        case 4: return {L"Settings", L"folders and updates"};
        case kPageChar: return {L"Character", L"who you play as"};
        case 14: case 15: case 17: case 18: case 19: return {L"Rank card", L"badges, your rank, your cassette"};  // (13.129, gui_card.inl)
        case 16: return {g_their_title.empty() ? L"Player" : g_their_title, L"player profile"};  // (13.143)
        case kPageRules: return {L"Rules", L"death, revives, health bars"};
        case kPageSaves: return {L"Saves", L"your co-op saves"};
        case kPageLog: return {L"Log", L"what the launcher is doing"};
        default: return {L"Play", L"Resident Evil 7 online co-op"};
    }
}

// ---- THE BACKDROP: everything the window itself paints, kept as one picture until the size, page or look changes. The menu's buttons take what is behind them from it.
struct Backdrop {
    int w = 0, h = 0, page = -1;
    bool dark = false;
    HDC dc = nullptr;
    HBITMAP bmp = nullptr;
    uint32_t* px = nullptr;
    int made = 0;  // (13.143) goes up with every new picture
} g_bd;

void paint_tape_backdrop(uint32_t* px, int w, int nav, int top, int head, int foot) {
    for (int y = top; y < foot; ++y)  // the shelf behind the tapes
        for (int x = 0; x < nav; ++x) px[y * w + x] = shade(0x17161A, static_cast<double>(noise_at(x, y)) / 40.0 - 3 - 7.0 * std::abs(x - nav / 2) / nav + (x >= nav - S(2) ? -14 : 0));
    const int hh = head - top, track = top + hh * 72 / 100;  // the camcorder's screen
    for (int y = top; y < head; ++y)
        for (int x = nav; x < w; ++x) {
            const double u = static_cast<double>(x - nav) / std::max(1, w - nav);
            double v = 16 + 16 * soft_noise(u * 5, y / static_cast<double>(S(26))) + (noise_at(x / std::max(1, S(2)), y) - 128.0) / 26.0;
            if ((y - top) % std::max(2, S(3)) == 0) v -= 9;  // scan lines
            if (std::abs(y - track) < S(3)) v += noise_at(x / S(9), y) > 150 ? 34 : 7;  // the tracking line
            px[y * w + x] = shade(0x04070E, v);
        }
}
void paint_book_backdrop(uint32_t* px, int w, int nav, int top, int head, int foot) {
    for (int y = top; y < foot; ++y)  // cold stone
        for (int x = 0; x < nav; ++x) {
            const double rock = 13 * soft_noise(x / static_cast<double>(S(34)), y / static_cast<double>(S(22))) + 7 * soft_noise(x / static_cast<double>(S(7)), y / static_cast<double>(S(6)));
            px[y * w + x] = shade(0x0F141B, rock + noise_at(x, y) / 60.0 - 8 + (x >= nav - S(2) ? -12 : 0));
        }
    for (int y = top; y < head; ++y)  // night, with a little snow
        for (int x = nav; x < w; ++x) px[y * w + x] = shade(0x0C121A, 12 * soft_noise(x / static_cast<double>(S(120)), y / static_cast<double>(S(30))));
}
// ---- (13.17) Steam's picture of the shown game, on the right part of the heading, faded in from the left so that the title stays on plain dark
const BannerArt& banner_art(ui_theme::Game game) {
    static BannerArt art[2];
    static bool tried[2] = {false, false};
    const int i = game == ui_theme::Game::Re8 ? 1 : 0;  // (BioRand is Resident Evil 7)
    if (!tried[i]) {
        tried[i] = true;
        for (const auto& root : re8_steam_roots()) {
            const fs::path p = find_library_hero(root, i == 1 ? 1196590u : 418370u);
            if (p.empty()) continue;
            art[i] = load_banner_art(p);
            if (art[i].ok()) break;
        }
    }
    return art[i];
}
void paint_heading_art(uint32_t* px, int w, int nav, int top, int head) {
    const bool re8 = books();
    const BannerArt& art = banner_art(page_game());
    if (!art.ok()) return;
    const int hw = w - nav, h = head - top, aw = std::max(1, static_cast<int>(hw * 0.66)), ax = w - aw, line = std::max(2, S(3));
    const double ratio = static_cast<double>(art.w) / aw;
    const double from = std::clamp((re8 ? 0.13 : 0.22) * art.h - h * ratio / 2, 0.0, std::max(0.0, art.h - h * ratio));
    for (int x = ax; x < w; ++x) {
        const double in = std::clamp((x - ax) / (aw * 0.4), 0.0, 1.0), alpha = in * in * (3 - 2 * in);
        const double light = (re8 ? 0.95 : 0.62) * (1.0 - 0.72 * std::clamp((x - (w - S(290))) / static_cast<double>(S(110)), 0.0, 1.0));  // darker under the words at the right
        const int sx0 = std::clamp(static_cast<int>((x - ax) * ratio), 0, art.w - 1), sx1 = std::clamp(static_cast<int>((x + 1 - ax) * ratio), sx0 + 1, std::max(sx0 + 1, art.w));
        for (int y = 0; y < h; ++y) {
            const int sy0 = std::clamp(static_cast<int>(from + y * ratio), 0, art.h - 1), sy1 = std::clamp(static_cast<int>(from + (y + 1) * ratio), sy0 + 1, std::max(sy0 + 1, art.h));
            double sum[3] = {0, 0, 0};
            for (int sy = sy0; sy < std::min(sy1, art.h); ++sy)
                for (int sx = sx0; sx < std::min(sx1, art.w); ++sx) {
                    const uint32_t p = art.px[static_cast<size_t>(sy) * art.w + sx];
                    sum[0] += (p >> 16) & 255, sum[1] += (p >> 8) & 255, sum[2] += p & 255;
                }
            const double n = static_cast<double>(sy1 - sy0) * (sx1 - sx0), tape = !re8 && y % line == 0 ? 0.8 : 1.0;  // on the tape: the camcorder's scan lines over it
            uint32_t& to = px[static_cast<size_t>(top + y) * w + x];
            uint32_t out = 0;
            for (int i = 0; i < 3; ++i) {
                const int s = 16 - 8 * i;
                const double c = ((to >> s) & 255u) * (1 - alpha) + sum[i] / n * light * tape * alpha;
                out |= static_cast<uint32_t>(std::clamp(c, 0.0, 255.0)) << s;
            }
            to = out;
        }
    }
}
void paint_snow(uint32_t* px, int w, int nav, int top, int head) {
    for (int i = 0; i < (w - nav) / std::max(1, S(11)); ++i) {
        const int x = nav + static_cast<int>((noise_at(i, 7) * 256 + noise_at(i, 11)) * static_cast<uint64_t>(w - nav - S(4)) / 65536), y = top + static_cast<int>(noise_at(i, 23) * static_cast<uint32_t>(head - top - S(6)) / 255);
        const int r = noise_at(i, 41) > 190 ? S(2) : S(1);
        for (int b = 0; b < r; ++b) for (int a = 0; a < r; ++a) px[(y + b) * w + x + a] = shade(px[(y + b) * w + x + a], 40 + noise_at(i, 57) / 4.0);
    }
}
void paint_mold_page(int w, int h);
const Backdrop& backdrop() {
    RECT rc{};
    GetClientRect(g.hwnd, &rc);
    const int w = std::max(1L, rc.right), h = std::max(1L, rc.bottom), page = balance_page(g.page) ? static_cast<int>(kPageBalPresets) : g.page;
    if (g_bd.px && g_bd.w == w && g_bd.h == h && g_bd.page == page && g_bd.dark == g.dark) return g_bd;
    if (!g_bd.px || g_bd.w != w || g_bd.h != h) {
        if (g_bd.dc) DeleteDC(g_bd.dc);
        if (g_bd.bmp) DeleteObject(g_bd.bmp);
        const int count = g_bd.made;
        g_bd = Backdrop{};
        g_bd.made = count;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        void* bits = nullptr;
        g_bd.dc = CreateCompatibleDC(nullptr);
        g_bd.bmp = CreateDIBSection(g_bd.dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!g_bd.bmp) return g_bd;
        SelectObject(g_bd.dc, g_bd.bmp);
        g_bd.px = static_cast<uint32_t*>(bits);
        g_bd.w = w, g_bd.h = h;
    }
    g_bd.page = page, g_bd.dark = g.dark, ++g_bd.made;
    if (moldy()) return paint_mold_page(w, h), g_bd;  // (13.143)
    const ui_theme::Palette pal = pal_now();
    const uint32_t accent = ui_theme::accent_of(pal, page_game());
    const int nav = std::min(w, S(shell::kNavW)), top = std::min(h, S(shell::kTitleH)), head = std::min(h, S(shell::kTitleH + shell::kHeadH)), foot = std::max(head, h - S(shell::kFootH));
    GdiFlush();
    HDC dc = g_bd.dc;
    fill_box(dc, 0, 0, w, h, pal.window);
    fill_box(dc, 0, 0, w, top, bar_colour());
    GdiFlush();
    if (books()) paint_book_backdrop(g_bd.px, w, nav, top, head, foot);
    else paint_tape_backdrop(g_bd.px, w, nav, top, head, foot);
    paint_heading_art(g_bd.px, w, nav, top, head);
    if (books()) paint_snow(g_bd.px, w, nav, top, head);
    // the title bar's words
    put_text(dc, g.font, bar_ink(), widen(ui_theme::app_title()) + L"  v" + widen(kReleaseVersion) + (g_demo ? L"   design preview" : L""), RECT{S(14), 0, w, top}, DT_LEFT | DT_VCENTER);
    // the heading
    const Heading t = heading_of(g.page);
    const RECT hr{S(shell::kX), top, w - S(250), head - S(2)};
    HFONT hf = books() ? g_lf.book_head : g_lf.head;
    if (!books()) {  // the colours of a worn tape do not quite meet
        put_text(dc, g_lf.head, 0x7E2B2B, t.title, RECT{hr.left - S(2), hr.top, hr.right, hr.bottom}, DT_LEFT | DT_VCENTER);
        put_text(dc, g_lf.head, 0x1F6470, t.title, RECT{hr.left + S(2), hr.top, hr.right, hr.bottom}, DT_LEFT | DT_VCENTER);
    }
    put_text(dc, hf, books() ? 0xEBD9A6 : 0xF3EFE2, t.title, hr, DT_LEFT | DT_VCENTER);
    SIZE sz{};
    HGDIOBJ of = SelectObject(dc, hf);
    GetTextExtentPoint32W(dc, t.title.c_str(), static_cast<int>(t.title.size()), &sz);
    SelectObject(dc, of);
    put_text(dc, g.font, 0xC2BCAC, t.sub, RECT{hr.left + sz.cx + S(16), hr.top + S(5), hr.right, hr.bottom}, DT_LEFT | DT_VCENTER);
    fill_box(dc, nav, head - S(2), w, head, accent);
    fill_box(dc, 0, foot, w, foot + 1, pal.border);
    GdiFlush();
    return g_bd;
}
void copy_backdrop(HDC to, HWND child, const RECT& rc) {
    const Backdrop& b = backdrop();
    POINT at{rc.left, rc.top};
    MapWindowPoints(child, g.hwnd, &at, 1);
    BitBlt(to, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, b.dc, at.x, at.y, SRCCOPY);
}

// Draws into memory first and shows the result at once (no flicker)
template <class Draw>
void draw_buffered(HDC to, const RECT& rc, Draw draw) {
    const int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;
    HDC mem = CreateCompatibleDC(to);
    HBITMAP bmp = CreateCompatibleBitmap(to, w, h);
    HGDIOBJ old = SelectObject(mem, bmp);
    draw(mem, w, h);
    BitBlt(to, rc.left, rc.top, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
}
template <class Draw>
void draw_buffered(const DRAWITEMSTRUCT* d, Draw draw) {  // (13.143) on what the page has there: its picture, or its plain colour
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        if (moldy()) {
            const Backdrop& b = backdrop();
            POINT at{d->rcItem.left, d->rcItem.top};
            MapWindowPoints(d->hwndItem, g.hwnd, &at, 1);
            BitBlt(dc, 0, 0, w, h, b.dc, at.x, at.y, SRCCOPY);
        } else fill_box(dc, 0, 0, w, h, pal_now().window);
        draw(dc, w, h);
    });
}
LRESULT backdrop_brush(HDC dc, HWND ctl) {  // the page's picture as a brush that begins where the control lies
    static HBRUSH brush = nullptr;
    static HBITMAP kept = nullptr;
    static int made = -1;
    const Backdrop& b = backdrop();
    if (!b.px) return 0;
    if (made != b.made) {
        HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
        HBITMAP copy = CreateCompatibleBitmap(screen, b.w, b.h);
        HGDIOBJ old = SelectObject(mem, copy);
        BitBlt(mem, 0, 0, b.w, b.h, b.dc, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        if (brush) DeleteObject(brush);
        if (kept) DeleteObject(kept);
        kept = copy, brush = CreatePatternBrush(copy), made = b.made;
    }
    POINT at{0, 0};
    MapWindowPoints(ctl, g.hwnd, &at, 1);
    SetBrushOrgEx(dc, -at.x, -at.y, nullptr);
    return reinterpret_cast<LRESULT>(brush);
}
void draw_nav_mold(HDC dc, const DRAWITEMSTRUCT* d, int w, int h, const wchar_t* text, bool here, bool small_one);
void draw_button_mold(HDC dc, const DRAWITEMSTRUCT* d, int w, int h, const wchar_t* text, bool chosen);
void draw_start_mold(HDC dc, const DRAWITEMSTRUCT* d, int w, int h);

// ---- THE MENU
bool nav_here(int id) {
    switch (id) {
        case IDC_TAB_RE7: return g.page == 1 || g.page == 16;
        case IDC_NAV_CARD: return g.page == 14 || g.page == 15 || g.page == 17 || g.page == 18 || g.page == 19;
        case IDC_NAV_CHAR: return g.page == kPageChar;
        case IDC_NAV_BAL: return balance_page(g.page);
        case IDC_NAV_RULES: return g.page == kPageRules;
        case IDC_NAV_SAVES: return g.page == kPageSaves;
        case IDC_TAB_BIORAND: return g.page == 3;
        case IDC_SETTINGS: return g.page == 4;
        case IDC_TAB_RE8: return g.page == 2;
        default: return false;
    }
}
bool is_nav(int id) {
    for (const int n : {IDC_TAB_RE7, IDC_NAV_CHAR, IDC_NAV_CARD, IDC_NAV_BAL, IDC_NAV_RULES, IDC_NAV_SAVES, IDC_TAB_BIORAND, IDC_SETTINGS, IDC_TAB_RE8, IDC_BUG, IDC_DISCORD}) if (n == id) return true;
    return false;
}
void draw_nav(const DRAWITEMSTRUCT* d) {
    const int id = static_cast<int>(d->CtlID);
    const ui_theme::Palette pal = pal_now();
    const bool here = nav_here(id), hot = g_hot == d->hwndItem, small_one = id == IDC_BUG || id == IDC_DISCORD;
    const uint32_t colour = id == IDC_TAB_BIORAND ? pal.accent_biorand : id == IDC_TAB_RE8 ? pal.accent_re8 : pal.accent_re7;
    wchar_t text[64] = {};
    GetWindowTextW(d->hwndItem, text, 63);
    copy_backdrop(d->hDC, d->hwndItem, d->rcItem);
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        copy_backdrop(dc, d->hwndItem, RECT{0, 0, w, h});
        if (moldy()) return draw_nav_mold(dc, d, w, h, text, here, small_one);  // (13.143)
        RECT tr{S(16), 0, w - S(6), h};
        if (books() && !small_one) {  // an old book, seen from its back: leather, a rounded shine, gold bands; the chosen one is pulled out
            const int x = here ? S(12) : hot ? S(6) : 0, r = w - S(14) + x;
            const uint32_t leather = here ? 0x5B2F2A : id == IDC_TAB_BIORAND ? 0x47171B : 0x2A323D;
            for (int y = S(1); y < h - S(1); ++y) {
                const double c = (y - h * 0.38) / (h * 0.62);
                fill_box(dc, x, y, r, y + 1, shade(leather, 16 - 46 * c * c));
            }
            for (const int at : {x + S(9), x + S(13), r - S(15), r - S(11)}) fill_box(dc, at, S(1), at + std::max(1, S(2)), h - S(1), here ? 0xE3BC5A : 0x9C8447);
            tr.left = x + S(24), tr.right = r - S(18);
            put_text(dc, g_lf.book, here ? 0xFAEBC4 : 0xD8C894, text, tr, DT_LEFT | DT_VCENTER);
        } else if (!small_one) {  // a tape on the shelf, seen from its back; the chosen one is pulled out
            const int x = here ? S(12) : hot ? S(6) : 0, r = w - S(14) + x;
            fill_box(dc, x, S(1), r, h - S(1), 0x050506);
            fill_box(dc, x, S(1), r, S(2), 0x3A3A40);
            fill_box(dc, x + S(7), S(6), r - S(7), h - S(6), here ? 0xF1E9D2 : 0xC9C1AB);
            fill_box(dc, x + S(7), S(6), x + S(15), h - S(6), colour);
            for (int i = 0; i < 2; ++i) fill_box(dc, r - S(17) + i * S(4), S(6), r - S(15) + i * S(4), h - S(6), colour);
            tr.left = x + S(22), tr.right = r - S(18);
            put_text(dc, g_lf.nav, 0x1C1A17, text, tr, DT_LEFT | DT_VCENTER);
        } else {
            if (hot) fill_box(dc, 0, 0, w, h, 0x2A2620);
            put_text(dc, g.font, 0xE6DDCB, text, tr, DT_LEFT | DT_VCENTER);
        }
        if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
            RECT fr{1, 1, w - 1, h - 1};
            DrawFocusRect(dc, &fr);
        }
    });
}

// ---- THE TITLE BAR'S BUTTONS: minimise, maximise, close
void draw_bar_button(const DRAWITEMSTRUCT* d) {
    const int id = static_cast<int>(d->CtlID);
    const bool hot = g_hot == d->hwndItem;
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        const uint32_t face = hot ? (id == IDC_WIN_CLOSE ? 0xC42B1C : shade(bar_colour(), 32)) : bar_colour();
        if (moldy() && !hot) copy_backdrop(dc, d->hwndItem, RECT{0, 0, w, h});
        else fill_box(dc, 0, 0, w, h, face);
        const uint32_t ink = hot && id == IDC_WIN_CLOSE ? 0xFFFFFF : bar_ink();
        const int cx = w / 2, cy = h / 2, r = S(5), pen = std::max(1, S(1));
        if (id == IDC_WIN_MIN) stroke_line(dc, cx - r, cy, cx + r, cy, pen, ink);
        if (id == IDC_WIN_CLOSE) stroke_line(dc, cx - r, cy - r, cx + r, cy + r, pen, ink), stroke_line(dc, cx + r, cy - r, cx - r, cy + r, pen, ink);
        if (id == IDC_WIN_MAX) {
            const int o = IsZoomed(g.hwnd) ? S(2) : 0;
            HBRUSH b = CreateSolidBrush(rgb_of(ink));
            if (o) { RECT back{cx - r + o + 1, cy - r - 1, cx + r + 1, cy + r - o - 1}; FrameRect(dc, &back, b); fill_box(dc, cx - r - 1, cy - r + o, cx + r - o, cy + r, face); }
            RECT box{cx - r - (o ? 1 : 0), cy - r + o, cx + r - o, cy + r};
            FrameRect(dc, &box, b);
            DeleteObject(b);
        }
    });
}

// ---- THE STATE, at the right of the heading: what is going on, in one or two words (and the tape's counter: how long you have been playing)
struct { std::wstring text; uint32_t colour = 0; ULONGLONG since = 0; } g_state;
void draw_state(const DRAWITEMSTRUCT* d) {
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        copy_backdrop(dc, d->hwndItem, RECT{0, 0, w, h});
        if (moldy()) {  // (13.143)
            const int words = put_ink(dc, g_mf.bold, 0xEDE8DE, g_state.text, RECT{0, 0, w, h / 2}, DT_RIGHT | DT_VCENTER), r = S(3), cx = w - words - S(11), cy = h / 4 + 1;
            draw_smooth(dc, cx - r, cy - r, 2 * r, 2 * r, kSeeThrough, [&](HDC big, int k) { fill_ellipse(big, 0, 0, 2 * r * k, 2 * r * k, g_state.colour); });
            const ULONGLONG s = g.ui_running && g_state.since ? (GetTickCount64() - g_state.since) / 1000 : 0;
            wchar_t t[32];
            swprintf_s(t, L"SP  %llu:%02llu:%02llu", s / 3600, s / 60 % 60, s % 60);
            put_ink(dc, g.font, 0xA39D91, t, RECT{0, h / 2, w, h}, DT_RIGHT | DT_VCENTER);
            return;
        }
        SIZE sz{};
        HGDIOBJ of = SelectObject(dc, g_lf.mono);
        GetTextExtentPoint32W(dc, g_state.text.c_str(), static_cast<int>(g_state.text.size()), &sz);
        SelectObject(dc, of);
        if (books()) return put_text(dc, g_lf.book, 0xEBE3CC, L"", RECT{0, 0, w, h}, DT_RIGHT | DT_VCENTER);  // (the RE7 session is not this page's)
        put_text(dc, g_lf.mono, 0xF3EFE2, g_state.text, RECT{0, 0, w, h / 2}, DT_RIGHT | DT_VCENTER);
        const int r = S(4), cx = w - sz.cx - S(14), cy = h / 4;
        fill_ellipse(dc, cx - r, cy - r, cx + r + 1, cy + r + 1, g_state.colour);
        const ULONGLONG s = g.ui_running && g_state.since ? (GetTickCount64() - g_state.since) / 1000 : 0;
        wchar_t t[32];
        swprintf_s(t, L"SP  %llu:%02llu:%02llu", s / 3600, s / 60 % 60, s % 60);
        put_text(dc, g_lf.mono, 0xC2BCAC, t, RECT{0, h / 2, w, h}, DT_RIGHT | DT_VCENTER);
    });
}

int put_lines(HDC dc, HFONT f, uint32_t col, const std::wstring& t, RECT rc);
#include "gui_card.inl"
void paint_mold_page(int w, int h) {  // (13.143) the backdrop of the dark look: the picture, the title bar's words and the heading
    GdiFlush();
    paint_mold_backdrop(g_bd.px, w, h);
    HDC dc = g_bd.dc;
    put_ink(dc, g.font, bar_ink(), widen(ui_theme::app_title()) + L"  v" + widen(kReleaseVersion) + (g_demo ? L"   design preview" : L""), RECT{S(14), 0, w, S(shell::kTitleH)});
    Heading t = heading_of(g.page);
    CharUpperBuffW(t.title.data(), static_cast<DWORD>(t.title.size()));
    const int top = S(shell::kTitleH), foot = S(shell::kTitleH + shell::kHeadH), left = S(shell::kX);
    const int wide = put_ink(dc, g_mf.head, 0xF1ECE2, t.title, RECT{left, top, w - S(260), foot - S(2)}, DT_LEFT | DT_VCENTER, S(6));
    put_ink(dc, g.font, 0xA39D91, t.sub, RECT{left + wide + S(14), top + S(8), w - S(250), foot});
    lay_shade(dc, left, foot - S(1), w - left - S(12), std::max(1, S(1)), 0xFFFFFF, 70);
    GdiFlush();
}

// ---- THE PLAYER SLOTS: the lobby list, with its rows side by side. A row's item data is 1 for an empty place.
int slot_count() {
    if (!network_mode_selected()) return 2;
    if (local_selected()) return local_count();
    if (steam_selected()) return lobby4_on() ? kLocalMax : 2;
    return selected_transport() == Transport::TcpHost ? kLocalMax : 2;
}
void size_slots() {
    if (!g.st_remote) return;
    RECT rc{};
    GetClientRect(g.st_remote, &rc);
    if (rc.right < 8 || rc.bottom < 8) return;
    const int n = std::max(slot_count(), static_cast<int>(SendMessageW(g.st_remote, LB_GETCOUNT, 0, 0)));
    SendMessageW(g.st_remote, LB_SETCOLUMNWIDTH, static_cast<WPARAM>(rc.right / std::max(1, n)), 0);
    SendMessageW(g.st_remote, LB_SETITEMHEIGHT, 0, std::min(255L, rc.bottom));
    InvalidateRect(g.st_remote, nullptr, TRUE);
}
bool motion_wanted() {  // "Show animations in Windows"
    BOOL on = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &on, 0);
    return on != FALSE;
}
void draw_slot(const DRAWITEMSTRUCT* d) {
    const ui_theme::Palette pal = pal_now();
    if (d->itemID == static_cast<UINT>(-1)) return;
    wchar_t raw[256] = {};
    const LRESULT len = SendMessageW(d->hwndItem, LB_GETTEXTLEN, d->itemID, 0);
    if (len > 0 && len < 255) SendMessageW(d->hwndItem, LB_GETTEXT, d->itemID, reinterpret_cast<LPARAM>(raw));
    const std::wstring row(raw);
    const size_t t1 = row.find(L'\t');
    const std::wstring name = row.substr(0, t1);
    std::wstring state = t1 == std::wstring::npos ? std::wstring() : row.substr(t1 + 1), hours;
    if (const size_t t2 = state.find(L'\t'); t2 != std::wstring::npos) { hours = state.substr(t2 + 1); state.resize(t2); }
    const bool empty = d->itemData == 1;
    const bool kick = !empty && d->itemID < g.row_ids.size() && g.row_ids[d->itemID] != 0;
    const SteamFriendInfo* pic = nullptr;
    if (!empty && d->itemID < g_lobby_who.size()) if (const auto p = g_lobby_pics.find(g_lobby_who[d->itemID]); p != g_lobby_pics.end()) pic = &p->second.f;
    // a cassette (gui_card.inl, draw_tape): the player's own colours and line (13.129), else the plain one. In a tall window all of it grows (ui_layout::taller_slots).
    const int row_no = static_cast<int>(d->itemID);
    const bool mine = row_no == g_slot_mine && !empty;
    const ShownCard card = empty ? ShownCard{} : mine ? g_card.shown() : d->itemID < g_slot_cards.size() ? g_slot_cards[d->itemID] : ShownCard{};
    TapeLook t;
    t.empty = empty, t.kick = kick, t.name = name, t.state = state, t.hours = hours, t.pic = pic;
    if (card.have && (mine || g_other_tapes)) t.t = card.tape, t.line = widen(card.tape.line);
    t.creator = mine ? g_card.creator : d->itemID < g_slot_creator.size() ? g_slot_creator[d->itemID] : 0;  // (13.133)
    if (t.creator != kPassCreator && t.t.finish == kFinishMaster) t.t.finish = 0;
    if (card.have) t.worn = card.worn, t.marks = card.seen, t.state = t.creator ? (state == L"Joined" ? L"" : state) : (state == L"Joined" ? L"" : state + L"  /  ") + widen(rank_name(card.rank)), t.title = widen(pass_title(t.creator));  // (13.140: the creator's on a line of its own) (13.131: "Joined" says nothing, and a sticker needs the room)
    const std::string character = mine ? own_character() : d->itemID < g_slot_profiles.size() && g_other_tapes ? g_slot_profiles[d->itemID].character : std::string();
    draw_buffered(d, [&](HDC dc, int w, int h) {
        draw_slot_mold(dc, w - S(10), h - S(2), t, card.have ? card.rank : 0, character);  // (13.143; was draw_tape)
        if (kick) {
            const RECT kr = lobby_kick_rect(RECT{0, 0, w, h});
            draw_smooth(dc, kr.left, kr.top, kr.right - kr.left, kr.bottom - kr.top, kSeeThrough, [&](HDC big, int k) { fill_round(big, 0, 0, (kr.right - kr.left) * k, (kr.bottom - kr.top) * k, S(3) * k, 0x8E1F16); });
            put_text(dc, g_lf.tiny, 0xFFFFFF, L"Kick", kr, DT_CENTER | DT_VCENTER);
        }
    });
}

// ---- START, and the plain buttons
std::wstring start_words() {
    if (g.ui_running) return L"Stop";
    if (!IsWindowEnabled(g.start)) return L"Updating the mod...";
    if (!network_mode_selected()) return L"Start with Ethan's friend";
    if (local_selected()) return L"Start " + std::to_wstring(local_count()) + L" games";
    return selected_transport() == Transport::TcpJoin ? L"Join the host" : L"Start co-op";
}
void draw_start(const DRAWITEMSTRUCT* d) { draw_buffered(d, [&](HDC dc, int w, int h) { draw_start_mold(dc, d, w, h); }); }  // (13.143; it is only on the Play page)
void draw_plain_button(const DRAWITEMSTRUCT* d) {  // every other button: the system's own look is gone
    const ui_theme::Palette pal = pal_now();
    const bool off = (d->itemState & ODS_DISABLED) != 0, down = (d->itemState & ODS_SELECTED) != 0, hot = g_hot == d->hwndItem && !off;
    const uint32_t face = down ? pal.border : hot ? shade(pal.panel, dark_now() ? 14 : -12) : pal.panel;
    wchar_t text[160] = {};
    GetWindowTextW(d->hwndItem, text, 159);
    if (moldy()) return draw_buffered(d, [&](HDC dc, int w, int h) { draw_button_mold(dc, d, w, h, text, false); });  // (13.143)
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        const int rad = S(3);
        draw_smooth(dc, 0, 0, w, h, pal.window, [&](HDC big, int k) {
            fill_round(big, 0, 0, w * k, h * k, 2 * rad * k, hot ? pal.accent_re7 : pal.border);
            fill_round(big, k, k, (w - 1) * k, (h - 1) * k, 2 * rad * k, face);
        });
        put_text(dc, g.font, off ? pal.muted : pal.text, text, RECT{S(6), 0, w - S(6), h}, DT_CENTER | DT_VCENTER);
        if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
            RECT fr{S(3), S(3), w - S(3), h - S(3)};
            DrawFocusRect(dc, &fr);
        }
    });
}

// ---- (13.111) THE PHOTO beside the character list, the owner: "for the character select we should have pictures for each character when you go over them". It shows the
// player's own, from the folder "portraits" beside it (<key>.png or .jpg, the keys of character.hpp), else ours (13.132: a photo taken in the game, resources 201 and up), else a plain figure.
int g_char_hot = -1;  // the row the mouse is on
fs::path portraits_dir() { return exe_dir() / L"portraits"; }
std::map<std::string, BannerArt> g_portraits;  // read once; "Add your own pictures" and coming back to the window read them again
const BannerArt& portrait(const std::string& key) {
    const auto old = g_portraits.find(key);
    if (old != g_portraits.end()) return old->second;
    BannerArt a;
    for (const char* ext : {".png", ".jpg", ".jpeg", ".bmp"}) {
        const fs::path p = portraits_dir() / (key + ext);
        std::error_code ec;
        if (fs::is_regular_file(p, ec)) a = load_banner_art(p);
        if (a.ok()) break;
    }
    if (const int i = picture_at(key); !a.ok() && i >= 0) {  // (13.132) ours: a photo of the character in front of the trailer
        const std::string jpg = load_resource(kPictureResourceId + i);
        if (!jpg.empty()) a = load_banner_art(jpg.data(), jpg.size());
    }
    return g_portraits[key] = std::move(a);
}
int photo_row() { return g_char_hot >= 0 ? g_char_hot : static_cast<int>(SendDlgItemMessageW(g.hwnd, IDC_CHAR_LIST, LB_GETCURSEL, 0, 0)); }
void redraw_photo() {
    const int at = photo_row();
    if (at >= 0 && at < static_cast<int>(character_choices().size())) set_text_if(IDC_CHAR_PIC, widen(character_choices()[at].label));  // for screen readers
    InvalidateRect(GetDlgItem(g.hwnd, IDC_CHAR_PIC), nullptr, FALSE);
}
void open_portraits() {
    std::error_code ec;
    fs::create_directories(portraits_dir(), ec);
    std::ofstream f(portraits_dir() / "names.txt", std::ios::trunc);
    f << "Put your own pictures here, named like this (.png or .jpg):\r\n\r\n";
    for (const auto& c : character_choices()) if (std::string(c.key) != "auto") f << c.key << ".png\t" << c.label << "\r\n";
    f.close();
    ShellExecuteW(g.hwnd, L"open", portraits_dir().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
int put_lines(HDC dc, HFONT f, uint32_t col, const std::wstring& t, RECT rc) {  // several lines; how tall they came out
    HGDIOBJ old = SelectObject(dc, f ? f : g.font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, rgb_of(col));
    RECT m = rc;
    DrawTextW(dc, t.c_str(), -1, &m, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
    DrawTextW(dc, t.c_str(), -1, &rc, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    return m.bottom - m.top;
}
// The groups' symbols, plain shapes of our own in a box of 100 x 100. c: the shape, u: what is under it (for the holes).
void draw_group(HDC dc, CharGroup group, int left, int top, double k, uint32_t c, uint32_t u) {
    const auto X = [&](double v) { return left + static_cast<int>(std::lround(v * k)); };
    const auto Y = [&](double v) { return top + static_cast<int>(std::lround(v * k)); };
    const auto box = [&](double l, double t, double r, double b, uint32_t col) { fill_box(dc, X(l), Y(t), X(r), Y(b), col); };
    const auto disc = [&](double x, double y, double r, uint32_t col) { fill_ellipse(dc, X(x - r), Y(y - r), X(x + r), Y(y + r), col); };
    const auto line = [&](double a, double b, double e, double f, double w) { stroke_line(dc, X(a), Y(b), X(e), Y(f), static_cast<int>(w * k), c); };
    const auto shape = [&](std::initializer_list<std::pair<double, double>> p, uint32_t col) {
        std::vector<POINT> v;
        for (const auto& q : p) v.push_back({X(q.first), Y(q.second)});
        HBRUSH b = CreateSolidBrush(rgb_of(col));
        HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, GetStockObject(NULL_PEN));
        Polygon(dc, v.data(), static_cast<int>(v.size()));
        SelectObject(dc, op);
        SelectObject(dc, ob);
        DeleteObject(b);
    };
    switch (group) {
        case CharGroup::Survivors:  // a torch and its light
            shape({{8, 42}, {38, 42}, {52, 32}, {52, 68}, {38, 58}, {8, 58}}, c);
            box(20, 38, 28, 42, c);
            line(62, 50, 94, 50, 6), line(61, 36, 88, 20, 6), line(61, 64, 88, 80, 6);
            break;
        case CharGroup::FilmCrew:  // a film camera
            fill_round(dc, X(8), Y(44), X(66), Y(84), static_cast<int>(12 * k), c);
            disc(24, 28, 15, c), disc(52, 28, 15, c), disc(24, 28, 5, u), disc(52, 28, 5, u);
            shape({{70, 60}, {94, 46}, {94, 82}, {70, 68}}, c);
            break;
        case CharGroup::Family:  // a house with a light on
            shape({{50, 10}, {94, 48}, {6, 48}}, c);
            box(18, 46, 82, 90, c), box(70, 14, 80, 40, c), box(42, 62, 58, 90, u), box(26, 56, 36, 68, u), box(64, 56, 74, 68, u);
            break;
        case CharGroup::Ship:  // an anchor
            disc(50, 18, 12, c), disc(50, 18, 5, u);
            line(50, 28, 50, 86, 9), line(30, 40, 70, 40, 8), line(50, 88, 22, 74, 9), line(50, 88, 78, 74, 9);
            shape({{12, 56}, {32, 66}, {14, 82}}, c), shape({{88, 56}, {68, 66}, {86, 82}}, c);
            break;
        case CharGroup::Soldiers:  // chevrons
            for (const double y : {16.0, 38.0, 60.0}) shape({{50, y}, {88, y + 20}, {88, y + 33}, {50, y + 13}, {12, y + 33}, {12, y + 20}}, c);
            break;
        case CharGroup::Police: {  // a star with five points
            std::vector<std::pair<double, double>> p;
            for (int i = 0; i < 10; ++i) p.push_back({50 + std::sin(i * 0.628319) * (i % 2 ? 19 : 45), 52 - std::cos(i * 0.628319) * (i % 2 ? 19 : 45)});
            shape({p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9]}, c);
            break;
        }
        case CharGroup::Anyone:  // two arrows: it changes with the story
            line(14, 34, 72, 34, 9), line(28, 68, 86, 68, 9);
            shape({{66, 16}, {92, 34}, {66, 52}}, c), shape({{34, 50}, {8, 68}, {34, 86}}, c);
            break;
        case CharGroup::Molded:  // a padlock
            disc(50, 36, 24, c), disc(50, 36, 14, u), box(26, 36, 74, 50, u), box(26, 34, 36, 50, c), box(64, 34, 74, 50, c);
            fill_round(dc, X(16), Y(46), X(84), Y(92), static_cast<int>(10 * k), c);
            disc(50, 64, 6, u), box(47, 64, 53, 80, u);
            break;
        default:  // a question mark
            disc(50, 34, 26, c), disc(50, 34, 15, u), box(20, 36, 44, 64, u), box(44, 46, 56, 70, c), disc(50, 84, 7, c);
    }
}
void draw_char_photo(const DRAWITEMSTRUCT* d) {
    const ui_theme::Palette pal = pal_now();
    const auto& all = character_choices();
    const int at = photo_row();
    if (at < 0 || at >= static_cast<int>(all.size())) return;
    const std::string key = all[at].key;
    std::wstring name = widen(all[at].label), part;
    if (const size_t cut = name.find(L" ("); cut != std::wstring::npos) { part = name.substr(cut + 2, name.size() - cut - 3); name.resize(cut); }
    const CharGroup group = char_group(key);
    if (key != "auto") part = part.empty() ? widen(char_group_name(group)) : widen(char_group_name(group)) + L"  /  " + part;
    else part = widen(char_group_name(group));
    CharCard card = char_card(key, !network_mode_selected());
    if (all[at].locked) card.note = std::string("To be earned: ") + all[at].locked + ". Not in this version yet.";  // (13.116)
    static const BannerArt none;
    const BannerArt& art = key == "auto" ? none : portrait(key);
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int full, int h) {
        fill_box(dc, 0, 0, full, h, pal.window);
        const int text_h = S(204), ih = std::min(h - text_h, S(400)), w = std::min(full, std::max(S(340), ih * 5 / 4));
        if (ih < S(60)) return;
        if (art.ok()) {  // the picture fills the box; what does not fit is cut off (little at the top, where a face is)
            const double k = std::min(static_cast<double>(art.w) / w, static_cast<double>(art.h) / ih);
            const int sx = (art.w - static_cast<int>(w * k)) / 2, sy = static_cast<int>((art.h - ih * k) * photo_cut(key, art.w == 512 && art.h == 512));  // (13.139)
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = art.w;
            bi.bmiHeader.biHeight = -art.h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            bi.bmiHeader.biCompression = BI_RGB;
            SetStretchBltMode(dc, HALFTONE);
            SetBrushOrgEx(dc, 0, 0, nullptr);
            const int keep = SaveDC(dc);
            IntersectClipRect(dc, 0, 0, w, ih);
            StretchDIBits(dc, -static_cast<int>(sx / k), -static_cast<int>(sy / k), static_cast<int>(art.w / k), static_cast<int>(art.h / k), 0, 0, art.w, art.h, art.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
            RestoreDC(dc, keep);
        } else {
            fill_box(dc, 0, 0, w, ih, pal.panel);
            const int side = std::min({ih - S(50), w - S(60), S(230)});
            draw_smooth(dc, (w - side) / 2, (ih - side) / 2, side, side, pal.panel, [&](HDC big, int k) { draw_group(big, group, 0, 0, side * k / 100.0, pal.accent_re7, pal.panel); });
        }
        fill_box(dc, 0, ih, w, ih + S(3), pal.accent_re7);
        int y = ih + S(10);
        put_text(dc, g_lf.start, pal.text, name, RECT{0, y, w, y + S(30)}, DT_LEFT | DT_VCENTER);
        put_text(dc, g_lf.tiny, pal.muted, part, RECT{0, y + S(30), w, y + S(48)}, DT_LEFT | DT_VCENTER);
        y += S(58);
        for (const auto& row : {std::pair<const wchar_t*, std::string>{L"Others", card.others}, {L"You", card.you}, {L"Note", card.note}}) {
            if (row.second.empty()) continue;
            put_text(dc, g.font, pal.accent_re7, row.first, RECT{0, y, S(52), y + S(18)}, DT_LEFT | DT_TOP);
            y += std::max(S(18), put_lines(dc, g.font, pal.text, widen(row.second), RECT{S(56), y, w, h})) + S(6);
        }
    });
}

// ---- the mouse over a button, and the thin frame of the text boxes
std::unordered_map<HWND, WNDPROC> g_shell_procs;
LRESULT CALLBACK shell_child_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    const auto it = g_shell_procs.find(hw);
    if (it == g_shell_procs.end()) return DefWindowProcW(hw, msg, wp, lp);
    const WNDPROC orig = it->second;
    if (msg == WM_NCDESTROY) {
        SetWindowLongPtrW(hw, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(orig));
        g_shell_procs.erase(hw);
        if (g_hot == hw) g_hot = nullptr;
        return CallWindowProcW(orig, hw, msg, wp, lp);
    }
    const bool button = (GetWindowLongPtrW(hw, GWL_STYLE) & WS_BORDER) == 0;
    if (button) {
        if (msg == WM_ERASEBKGND) return 1;
        if (msg == WM_MOUSEMOVE && g_hot != hw) {
            HWND was = g_hot;
            g_hot = hw;
            if (was) InvalidateRect(was, nullptr, FALSE);
            InvalidateRect(hw, nullptr, FALSE);
            TRACKMOUSEEVENT t{sizeof(t), TME_LEAVE, hw, 0};
            TrackMouseEvent(&t);
        }
        if (msg == WM_MOUSELEAVE && g_hot == hw) {
            g_hot = nullptr;
            InvalidateRect(hw, nullptr, FALSE);
        }
        return CallWindowProcW(orig, hw, msg, wp, lp);
    }
    if (GetDlgCtrlID(hw) == IDC_CHAR_LIST && (msg == WM_MOUSEMOVE || msg == WM_MOUSELEAVE || msg == WM_MOUSEWHEEL)) {  // (13.111) the photo follows the mouse
        const LRESULT r = CallWindowProcW(orig, hw, msg, wp, lp);
        int row = -1;
        if (msg != WM_MOUSELEAVE) {
            POINT pt{};
            GetCursorPos(&pt);
            if (msg == WM_MOUSEMOVE) pt = {static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
            else ScreenToClient(hw, &pt);
            const LRESULT hit = SendMessageW(hw, LB_ITEMFROMPOINT, 0, MAKELPARAM(pt.x, pt.y));
            if (HIWORD(hit) == 0) row = LOWORD(hit);
            POINT real{};
            GetCursorPos(&real);
            TRACKMOUSEEVENT tm{sizeof(tm), TME_LEAVE, hw, 0};
            if (WindowFromPoint(real) == hw) TrackMouseEvent(&tm);  // (with the mouse elsewhere Windows would say "left" at once)
        }
        if (row != g_char_hot) {
            g_char_hot = row;
            InvalidateRect(hw, nullptr, FALSE);
            redraw_photo();
        }
        return r;
    }
    const bool one_line = (GetWindowLongPtrW(hw, GWL_STYLE) & ES_MULTILINE) == 0 && GetDlgCtrlID(hw) != IDC_CHAR_LIST;
    if (msg == WM_NCCALCSIZE && one_line) {  // the text in the middle of the box, not at its top
        const LRESULT r = CallWindowProcW(orig, hw, msg, wp, lp);
        RECT& in = wp ? reinterpret_cast<NCCALCSIZE_PARAMS*>(lp)->rgrc[0] : *reinterpret_cast<RECT*>(lp);
        const int spare = (in.bottom - in.top - S(15)) / 2;
        if (spare > 0) in.top += spare, in.bottom -= spare;
        in.left += S(3);
        return r;
    }
    const LRESULT r = CallWindowProcW(orig, hw, msg, wp, lp);
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS) RedrawWindow(hw, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
    if (msg == WM_NCPAINT) {
        const ui_theme::Palette pal = pal_now();
        HDC dc = GetWindowDC(hw);
        RECT rc{};
        GetWindowRect(hw, &rc);
        OffsetRect(&rc, -rc.left, -rc.top);
        HBRUSH b = CreateSolidBrush(rgb_of(GetFocus() == hw && hw != g.log ? pal.accent_re7 : pal.border));
        if (one_line) {  // the room above and below the text
            RECT in{};
            GetClientRect(hw, &in);
            MapWindowPoints(hw, nullptr, reinterpret_cast<POINT*>(&in), 2);
            RECT at{};
            GetWindowRect(hw, &at);
            OffsetRect(&in, -at.left, -at.top);
            const int keep = SaveDC(dc);
            ExcludeClipRect(dc, in.left, in.top, in.right, in.bottom);
            fill_box(dc, rc.left, rc.top, rc.right, rc.bottom, pal.edit_bg);
            RestoreDC(dc, keep);
        }
        FrameRect(dc, &rc, b);
        DeleteObject(b);
        ReleaseDC(hw, dc);
    }
    return r;
}
void install_shell_subclass(HWND hw) {
    if (!hw || g_shell_procs.count(hw)) return;
    const LONG_PTR prev = SetWindowLongPtrW(hw, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(shell_child_proc));
    if (prev) g_shell_procs[hw] = reinterpret_cast<WNDPROC>(prev);
}

// ---- WHERE EVERYTHING IS. The controls are made by create_controls() as before (what they do has not changed); this says which page each is on and where.
HWND retire(HWND h);
std::vector<HWND> g_put;
void put(HWND h, int page, int x, int y, int w, int hh, unsigned anchor = 0) {
    for (auto& it : g_items) if (it.hw == h) { it = Item{h, x, y, w, hh, anchor, page}; g_put.push_back(h); return; }
}
void put(int id, int page, int x, int y, int w, int hh, unsigned anchor = 0) { put(GetDlgItem(g.hwnd, id), page, x, y, w, hh, anchor); }
HWND label_named(const wchar_t* text) {  // the labels without a number of their own
    for (const auto& it : g_items) if (it.page == 1 && GetDlgCtrlID(it.hw) == 0xFFFF && get_text(it.hw) == text) return it.hw;
    for (const auto& it : g_items) if (it.page == 1 && GetDlgCtrlID(it.hw) == -1 && get_text(it.hw) == text) return it.hw;
    return nullptr;
}
void place_controls() {
    using namespace shell;
    constexpr int R = kRight, W = kRight - kX;
    for (HWND h : {g.re8_head, g.br_head, g.set_head, g.bal_head}) retire(h);  // the window's heading says it
    for (const int id : {IDC_SET_BACK, IDC_BAL_BACK, IDC_HEADER_LINE, IDC_BALANCE}) retire(GetDlgItem(g.hwnd, id));
    for (auto& it : g_items) if ((it.page >= 2 && it.page <= 9) || it.page == kPageBalBoth) it.x += kNavW, it.y -= 44;
    for (const int id : {IDC_BAL_RESET, IDC_BAL_RESET2, IDC_BAL_RESET3, IDC_BAL_RESET4}) for (auto& it : g_items) if (it.hw == GetDlgItem(g.hwnd, id)) it.x = kX;
    for (auto& it : g_items) if (it.hw == GetDlgItem(g.hwnd, IDC_RE8_NEWS)) it.hh = kH - kFootH - 10 - it.y, it.anchor = A_W | A_H;
    // Play
    put(IDC_MODE_NET, 1, kX, 114, 226, 22);
    put(IDC_TR_HOST, 1, kX + 236, 114, 62, 22);
    put(IDC_TR_JOIN, 1, kX + 304, 114, 58, 22);
    put(IDC_TR_STEAM, 1, kX + 368, 114, 118, 22);
    put(IDC_TR_LOCAL, 1, kX + 492, 114, 160, 22);
    put(IDC_LBL_PEER, 1, kX, 150, 80, 20);
    put(IDC_PEER, 1, kX + 84, 146, 340, 26);
    put(IDC_NAME_NOTE, 1, kX + 440, 150, 80, 20);
    put(IDC_NAME, 1, kX + 522, 146, W - 522, 26, A_W);
    put(IDC_STEAM_LBL, 1, kX, 150, 80, 20);
    put(IDC_STEAM_ID, 1, kX + 84, 146, W - 84 - 150, 26, A_W);
    put(IDC_STEAM_PICK, 1, R - 142, 145, 142, 28, A_X);
    put(IDC_FRIEND_LBL, 1, kX, 150, 84, 20);
    put(IDC_BOT_TELE, 1, kX + 84, 145, 140, 28);
    put(IDC_FRIEND_ADDON, 1, kX + 232, 145, 180, 28);
    put(IDC_FRIEND_NOTE, 1, kX + 424, 150, W - 424, 20, A_W);
    for (int i = 0; i < kLocalMax; ++i) {
        const int x = i % 2 ? 270 : 0, y = i < 2 ? 146 : 180;
        put(i == 0 ? IDC_LOC_P1_LBL : i == 1 ? IDC_LOC_P2_LBL : i == 2 ? IDC_LOC_P3_LBL : IDC_LOC_P4_LBL, 1, kX + x, y + 4, 62, 20);
        put(kLocLists[i], 1, kX + x + 64, y, 190, 200);
    }
    put(IDC_LOC_COUNT, 1, kX + 544, 146, 90, 200);
    put(IDC_LOC_LAYOUT, 1, kX + 640, 146, W - 640, 200, A_W);
    put(IDC_LOC_FPS, 1, kX + 544, 180, 90, 200);
    put(IDC_LOC_LIGHT, 1, kX + 640, 182, W - 640, 22, A_W);
    put(IDC_CONN_NOTE, 1, kX + 84, 180, W - 84, 20, A_W);
    put(IDC_ST_REMOTE, 1, kX, 218, W + 10, ui_layout::kSlotsH, A_W);  // (each slot ends with a gap: the last one's is outside the edge)
    put(IDC_LOBBY4, 1, kX, 364, 190, 22);
    put(IDC_INVITE, 1, kX + 200, 360, 140, 28);
    put(IDC_GIVE_HOST, 1, R - 190, 360, 190, 28, A_X);
    put(IDC_START, 1, kX, 396, W, 54, A_W);
    put(IDC_BAL_MAIN, 1, kX, 460, 236, 22);
    put(IDC_SPEEDRUN, 1, kX + 250, 460, 320, 22);
    // (13.109, the owner: "the vr support and install/ update should be on the play section since its a bit hidden and people may get confused/lost")
    put(IDC_FUT_VR, 1, kX, 488, 130, 22);
    put(IDC_STRIP_NOTE, 1, kX + 250, 491, 230, 20);
    put(IDC_FUT_VR_LINK, 1, R - 240, 485, 240, 28, A_X);
    for (int i = 0; i < 4; ++i) put(IDC_CHIP + i, 1, kX + i * (W + 8) / 4, 520, (W + 8) / 4 - 8, 30);
    put(label_named(L"Game hook:"), 1, kX, 562, 80, 20);
    put(IDC_ST_HOOK, 1, kX + 84, 562, W - 84, 20, A_W);
    put(IDC_ROW_LBL, 1, kX, 588, 80, 20);
    put(IDC_ST_PKTS, 1, kX + 84, 588, W - 84, 20, A_W);
    put(IDC_ROW_BAR, 1, kX + 84, 586, W - 84 - 150, 22, A_W);
    put(IDC_ROW_BTN, 1, R - 142, 583, 142, 26, A_X);
    put(label_named(L"Updates:"), 1, kX, 618, 80, 20);
    put(IDC_UPD_ST, 1, kX + 84, 618, W - 84 - 320, 20, A_W);
    put(IDC_UPD_BAR, 1, kX + 84, 616, W - 84 - 320, 22, A_W);
    put(IDC_UPD_BTN, 1, R - 142, 614, 142, 28, A_X);
    put(IDC_INSTALL, 1, R - 312, 614, 162, 28, A_X);
    // Character: the list is always open here; the drop-down it stands for is hidden
    put(IDC_PLAYAS, 99, kX, 114, 300, 420);
    put(g.playas_note, kPageChar, kX, 116, W, 22, A_W);
    put(IDC_CHAR_LIST, kPageChar, kX, 146, 370, 484, A_H);
    put(IDC_CHAR_PIC, kPageChar, kX + 388, 146, W - 388, 440, A_W | A_H);  // (13.111)
    put(IDC_CHAR_DIR, kPageChar, kX + 388, 600, 200, 30, A_Y);
    // the rank card (13.129)
    put(IDC_CARD_TAB1, kPageCardBoth, kX, 114, 88, 30);
    put(IDC_CARD_TAB5, kPageCardBoth, kX + 90, 114, 88, 30);  // (13.142)
    put(IDC_CARD_TAB2, kPageCardBoth, kX + 180, 114, 88, 30);
    // (13.131) the third tab
    put(IDC_CARD_TAB4, kPageCardBoth, kX + 360, 114, 88, 30);  // (13.132) the fourth
    put(IDC_TAPE_BIG3, kPagePics, kX, 154, 244, 120);
    put(IDC_PIC_NOTE, kPagePics, kX + 260, 158, W - 260, 60, A_W);
    put(IDC_TAPE_USE3, kPagePics, kX + 260, 238, 170, 32);
    put(IDC_TAPE_SAVE3, kPagePics, kX + 438, 238, 170, 32);
    for (int i = 0; i <= static_cast<int>(pictures().size()); ++i) put(IDC_PIC + i, kPagePics, kX + (i % 9) * (W + 6) / 9, 284 + (i / 9) * 118, (W + 6) / 9 - 6, 112);
    put(IDC_CARD_TAB3, kPageCardBoth, kX + 270, 114, 88, 30);
    put(IDC_TAPE_BIG2, kPageExtras, kX, 156, 386, 190);
    put(IDC_EXTRA_NOTE, kPageExtras, kX + 402, 158, W - 402, 54, A_W);
    put(IDC_FINISH_HEAD, kPageExtras, kX, 360, 300, 18);
    for (int i = 0; i < static_cast<int>(finishes().size()); ++i) put(IDC_FINISH + i, kPageExtras, kX + i * (W + 8) / 8, 380, (W + 8) / 8 - 8, 92);  // (the eighth: the creator's)
    put(IDC_STICKER_HEAD, kPageExtras, kX, 482, 300, 18);
    for (int i = 0; i < static_cast<int>(stickers().size()); ++i) put(IDC_STICKER + i, kPageExtras, kX + i * (W + 6) / 10, 502, (W + 6) / 10 - 6, 86);
    put(IDC_TAPE_USE2, kPageExtras, kX, 602, 170, 32);
    put(IDC_TAPE_SAVE2, kPageExtras, kX + 178, 602, 170, 32);
    put(IDC_CARD_TOP, kPageBadgesBoth, kX, 156, W, 152, A_W);
    for (int i = kRe7Badges; i < static_cast<int>(badges().size()); ++i) { const int n = i - kRe7Badges; put(IDC_BADGE + i, kPageCard8, kX + (n % 3) * (W + 8) / 3, 318 + (n / 3) * 80, (W + 8) / 3 - 8, 74); }  // (13.142)
    for (int i = 0; i < kRe7Badges; ++i) put(IDC_BADGE + i, kPageCard, kX + (i % 4) * (W + 8) / 4, 318 + (i / 4) * 80, (W + 8) / 4 - 8, 74);
    put(IDC_CARD_HINT, kPageBadgesBoth, kX + 464, 112, W - 464, 18, A_W);
    put(IDC_CARD_NOTE, kPageBadgesBoth, kX + 464, 130, W - 464, 18, A_W);  // (13.130)
    put(IDC_TAPE_BIG, kPageTape, kX, 156, 386, 190);
    for (int row = 0; row < 4; ++row) {
        const int y = 158 + row * 40;
        put(IDC_SWATCH_LBL + row, kPageTape, kX + 402, y + 5, 56, 20);
        for (int i = 0; i < 6; ++i) put(IDC_SWATCH + row * 6 + i, kPageTape, kX + 460 + i * 32, y, 27, 27);
        put(IDC_SWATCH_MORE + row, kPageTape, kX + 660, y, 76, 28);
    }
    put(IDC_SWATCH_LBL + 4, kPageTape, kX + 402, 322, 70, 20);
    put(IDC_TAPE_LINE, kPageTape, kX + 476, 318, W - 476, 26);
    put(IDC_TAPE_HEAD, kPageTape, kX, 362, 300, 20);
    for (int i = 0; i < static_cast<int>(kTapesMax); ++i) put(IDC_TAPE + i, kPageTape, kX - 3 + (i % 6) * 124, 384 + (i / 6) * 92, 122, 88);
    put(IDC_TAPE_USE, kPageTape, kX, 576, 170, 32);
    put(IDC_TAPE_SAVE, kPageTape, kX + 178, 576, 170, 32);
    put(IDC_TAPE_DEL, kPageTape, kX + 356, 576, 110, 32);
    put(IDC_OTHER_TAPES, kPageTape, kX, 618, 320, 22);
    put(IDC_THEIR, kPageTheir, kX, 114, W, 484, A_W);  // (13.143) the whole profile
    put(IDC_THEIR_BACK, kPageTheir, kX, 608, 110, 30);
    // Rules
    put(label_named(L"On death:"), kPageRules, kX, 118, 84, 20);
    put(IDC_DEATH_MODE, kPageRules, kX + 84, 114, W - 84, 160, A_W);
    put(IDC_DEATH_NOTE, kPageRules, kX + 84, 144, W - 84, 20, A_W);
    put(IDC_DEATH_AUTO, kPageRules, kX + 84, 170, 420, 22);
    put(IDC_HEALTHBARS, kPageRules, kX + 84, 210, 320, 22);
    put(IDC_BOSSBAR, kPageRules, kX + 84, 240, 320, 22);
    // Saves
    put(IDC_SAVES_NOTE, kPageSaves, kX, 118, W, 20, A_W);
    put(IDC_COOP_SAVES, kPageSaves, kX, 148, 180, 34);
    retire(GetDlgItem(g.hwnd, IDC_SAVES_LBL));
    // Settings (the folder rows are there already)
    put(IDC_UPD_AUTO, 4, kX, 350, 320, 22);
    put(IDC_ALPHA_BTN, 4, R - 240, 347, 240, 28, A_X);
    // every page: the menu, the title bar, the state, the status line
    const struct { int id; const wchar_t* text; int y; } menu[] = {{IDC_TAB_RE7, L"Play", 48}, {IDC_NAV_CHAR, L"Character", 88}, {IDC_NAV_CARD, L"Rank card", 128}, {IDC_NAV_BAL, L"Balancing", 168}, {IDC_NAV_RULES, L"Rules", 208},
        {IDC_NAV_SAVES, L"Saves", 248}, {IDC_TAB_BIORAND, L"BioRand 7", 288}, {IDC_SETTINGS, L"Settings", 328}, {IDC_TAB_RE8, L"Resident Evil 8", 384}};
    for (const auto& m : menu) {
        put(m.id, 0, 6, m.y, kNavW - 12, 36);
        SetWindowTextW(GetDlgItem(g.hwnd, m.id), m.text);
    }
    put(IDC_BUG, 0, 0, 576, kNavW - 4, 30, A_Y);
    put(IDC_DISCORD, 0, 0, 608, kNavW - 4, 30, A_Y);
    put(IDC_WIN_CLOSE, 0, kW - 46, 0, 46, kTitleH, A_X);
    put(IDC_WIN_MAX, 0, kW - 92, 0, 46, kTitleH, A_X);
    put(IDC_WIN_MIN, 0, kW - 138, 0, 46, kTitleH, A_X);
    put(IDC_THEME, 0, kW - 206, 5, 56, 26, A_X);
    put(IDC_STATE, 0, R - 230, kTitleH + 8, 230, kHeadH - 18, A_X);
    put(IDC_LOG_BTN, 0, kX, kH - 27, 84, 24, A_Y);
    put(IDC_LOG_LAST, 0, kX + 94, kH - 23, 390, 18, A_Y | A_W);
    put(IDC_CREDIT, 0, R - 240, kH - 23, 240, 18, A_X | A_Y);
    put(IDC_LOG, kPageLog, kX, 114, W, kH - kFootH - 114 - 12, A_W | A_H);
    std::vector<HWND> left;  // labels the new places have no use for
    for (const auto& it : g_items) if (it.page == 1 && std::find(g_put.begin(), g_put.end(), it.hw) == g_put.end()) left.push_back(it.hw);
    for (HWND h : left) retire(h);
}

// ---- the character list, filled from the drop-down (which changes with the mode)
void fill_char_list() {
    HWND l = GetDlgItem(g.hwnd, IDC_CHAR_LIST);
    if (!l || !g.playas) return;
    SendMessageW(l, LB_RESETCONTENT, 0, 0);
    const LRESULT n = SendMessageW(g.playas, CB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < n; ++i) {
        wchar_t t[256] = {};
        if (SendMessageW(g.playas, CB_GETLBTEXTLEN, static_cast<WPARAM>(i), 0) < 255) SendMessageW(g.playas, CB_GETLBTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(t));
        SendMessageW(l, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t));
    }
    SendMessageW(l, LB_SETCURSEL, static_cast<WPARAM>(SendMessageW(g.playas, CB_GETCURSEL, 0, 0)), 0);
    g_portraits.clear();  // (13.111) pictures put into the folder meanwhile
    redraw_photo();
}
void draw_char_row(const DRAWITEMSTRUCT* d) {
    if (d->itemID == static_cast<UINT>(-1)) return;
    const ui_theme::Palette pal = pal_now();
    const bool on = (d->itemState & ODS_SELECTED) != 0;
    wchar_t t[256] = {};
    if (SendMessageW(d->hwndItem, LB_GETTEXTLEN, d->itemID, 0) < 255) SendMessageW(d->hwndItem, LB_GETTEXT, d->itemID, reinterpret_cast<LPARAM>(t));
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        fill_box(dc, 0, 0, w, h, on ? pal.accent_re7 : static_cast<int>(d->itemID) == g_char_hot ? pal.panel : pal.edit_bg);
        const bool locked = d->itemID < character_choices().size() && character_choices()[d->itemID].locked != nullptr;  // (13.116)
        put_text(dc, g.font, on ? pal.on_accent : locked ? pal.muted : pal.edit_text, t, RECT{S(10), 0, w - S(locked ? 60 : 6), h}, DT_LEFT | DT_VCENTER);
        if (locked) put_text(dc, g_lf.tiny, on ? pal.on_accent : pal.muted, L"locked", RECT{w - S(56), 0, w - S(8), h}, DT_RIGHT | DT_VCENTER);
    });
}

// ---- every tick of the window's timer: the state, the four short lines under Start
void shell_tick(const Status& st) {
    std::wstring text;
    uint32_t col = 0;
    const uint32_t green = 0x63B36A, amber = 0xF0A23A, red = 0xE0322E;
    if (!st.running) text = IsWindowEnabled(g.start) ? L"Ready" : L"Updating", col = IsWindowEnabled(g.start) ? green : amber;
    else if (st.foreign_protocol != 0) text = L"Different versions", col = red;
    else if (st.peer_active) text = L"Playing together", col = red;  // (the red light of a camcorder that records)
    else text = L"Waiting for players", col = amber;
    if (st.running && !g_state.since) g_state.since = GetTickCount64();
    if (!st.running) g_state.since = 0;
    static ULONGLONG second = 0;
    const ULONGLONG now = GetTickCount64() / 1000;
    if (text != g_state.text || col != g_state.colour || (st.running && now != second)) {
        g_state.text = text, g_state.colour = col, second = now;
        HWND h = GetDlgItem(g.hwnd, IDC_STATE);
        if (get_text(h) != text) SetWindowTextW(h, text.c_str());
        InvalidateRect(h, nullptr, FALSE);
    }
    if (g.page == 1) {
        std::wstring as = get_text(g.playas);
        if (const size_t cut = as.find(L" ("); cut != std::wstring::npos) as.resize(cut);
        std::wstring death = get_text(g.death_mode);
        if (const size_t cut = death.find(L" ("); cut != std::wstring::npos) death.resize(cut);
        if (const size_t cut = death.find(L':'); cut != std::wstring::npos) death.resize(cut);
        set_text_if(IDC_CHIP, (network_mode_selected() ? L"Playing as: " : L"Friend looks: ") + as);
        set_text_if(IDC_CHIP + 1, L"Death: " + death);
        set_text_if(IDC_CHIP + 2, IsDlgButtonChecked(g.hwnd, IDC_BAL_MAIN) == BST_CHECKED ? L"Balancing: on" : L"Balancing: off");
        set_text_if(IDC_CHIP + 3, L"Co-op saves");
    }
}

// ---- (preview only, re7mp.ini demo=1) a session that is not there: friends sit down one after the other, so that the slots can be looked at. No network, no game, no Steam.
ULONGLONG g_demo_since = 0;
Status demo_status() {
    Status st{};
    if (!g.ui_running) return st;
    st.running = true;
    const ULONGLONG s = (GetTickCount64() - g_demo_since) / 1000;
    const int here = std::min(slot_count(), 1 + static_cast<int>(s / 3));
    const char* rows[] = {"You\tHost", "Friend one\tJoined\t312 h in RE7", "Friend two\tJoined\t48 h in RE7", "Friend three\tJoined\t7 h in RE7"};
    for (int i = 0; i < here; ++i) {
        st.lobby_rows.push_back(rows[i]);
        st.lobby_who.push_back(0);
        st.lobby_ids.push_back(i ? 1u : 0u);
        // (13.129) two with cassettes of their own, the last one with an older launcher
        ShownCard c;
        if (i == 0) c = g_card.shown();
        if (i == 1) c.have = true, c.rank = 3, c.minutes = 121 * 60, c.round = 27, c.worn = {"mad", "h100"}, c.seen = {"mad"}, c.tape = {0x5A1D1D, 0xF3E3C4, 0xD61F26, 0x20201F, "SWAMP TAPES vol. 3", 5, 7, "molded"};
        if (i == 2) c.have = true, c.rank = 1, c.minutes = 90, c.worn = {"h1"}, c.tape = {0xE8E2D0, 0x2C3350, 0xF2C230, 0x6B7FC4, "property of Lucas", 1, 2, "mia"};
        st.lobby_cards.push_back(c);
        ShownProfile p;  // (13.143)
        if (i == 1) p.have = true, p.speedrun_s = 3 * 3600 + 2890, p.character = "jack", p.got = {{"fin", 2500, true}, {"two", 2500, true}, {"nig", 2510, true}, {"mad", 2511, true}, {"e6", 2520, false}, {"h1", 2480, false}, {"h10", 2490, false}, {"h50", 2530, false}, {"h100", 2550, false}, {"sr", 2540, true}, {"sr4", 2552, true}, {"vfin", 2554, false}};
        if (i == 2) p.have = true, p.character = "mia", p.got = {{"h1", 2554, false}};
        st.lobby_profiles.push_back(p);
        st.lobby_minutes.push_back(i == 1 ? 312 * 60 : i == 2 ? 48 * 60 : i == 3 ? 7 * 60 : -1);
    }
    st.peer_active = here > 1;
    st.game_hooked = here > 1;
    st.sent = st.received = s * 60;
    return st;
}
bool demo_blocks(int id) {  // what would touch a real game, Steam or the internet
    for (const int n : {IDC_STEAM_PICK, IDC_INVITE, IDC_COOP_SAVES, IDC_INSTALL, IDC_ALPHA_BTN, IDC_UPD_BTN, IDC_BUG, IDC_DISCORD, IDC_RE8_BUG, IDC_RE8_INSTALL, IDC_RE8_START, IDC_RE8_PAGE, IDC_RE8_CHECK, IDC_RE8_MYID,
                        IDC_BR_SITE, IDC_BR_ADD, IDC_BR_USE, IDC_BR_REMOVE, IDC_PROBE, IDC_FRIEND_ADDON, IDC_FUT_VR, IDC_FUT_VR_LINK, IDC_DETECT, IDC_BROWSE, IDC_SAVE_DETECT, IDC_RE8_DETECT, IDC_RE8_BROWSE, IDC_GIVE_HOST,
                        IDC_OPEN_DATA, IDC_BOT_TELE})
        if (n == id) return true;
    return false;
}
