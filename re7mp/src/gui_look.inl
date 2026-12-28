// (13.108) THE LAUNCHER'S NEW WINDOW: included by gui_win.cpp, inside its namespace. The owner: "im considering making it look less like a random windows exe".
// A menu on the left, a heading, the pages, one status line at the bottom, a title bar of its own; and three LOOKS (ui_theme::Look) for all of it.
// Everything here is drawn by this code, from shapes and noise: there is no picture, and nothing is taken from the games.
namespace shell {
constexpr int kNavW = 184, kTitleH = 36, kHeadH = 64, kFootH = 30;  // logical pixels
constexpr int kW = 944, kH = 680, kOpenW = 1000;                    // the laid-out size (also the smallest), and how wide it opens
constexpr int kX = kNavW + 12, kRight = kW - 12;                    // where a page's controls start and end
}  // namespace shell
constexpr int kPageChar = 10, kPageRules = 11, kPageSaves = 12, kPageLog = 13;

struct LookFonts { HFONT head = nullptr, card = nullptr, start = nullptr, nav = nullptr, tiny = nullptr, mono = nullptr; } g_lf;
void make_look_fonts() {
    for (HFONT* f : {&g_lf.head, &g_lf.card, &g_lf.start, &g_lf.nav, &g_lf.tiny, &g_lf.mono}) if (*f) { DeleteObject(*f); *f = nullptr; }
    const auto make_font = [](const wchar_t* face, int px, int weight, bool italic = false) {
        return CreateFontW(-S(px), 0, 0, 0, weight, italic, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    };
    const bool tape = g_look == ui_theme::kLookTape, house = g_look == ui_theme::kLookHouse;
    g_lf.head = tape ? make_font(L"Consolas", 27, FW_BOLD) : house ? make_font(L"Georgia", 28, FW_BOLD, true) : make_font(L"Segoe UI", 25, FW_SEMIBOLD);
    g_lf.card = tape ? make_font(L"Segoe Print", 15, FW_BOLD) : house ? make_font(L"Georgia", 16, FW_BOLD) : make_font(L"Segoe UI", 16, FW_SEMIBOLD);
    g_lf.start = tape ? make_font(L"Consolas", 23, FW_BOLD) : house ? make_font(L"Georgia", 23, FW_BOLD) : make_font(L"Segoe UI", 21, FW_SEMIBOLD);
    g_lf.nav = tape ? make_font(L"Segoe Print", 13, FW_BOLD) : house ? make_font(L"Georgia", 15, FW_NORMAL) : make_font(L"Segoe UI", 14, FW_NORMAL);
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
uint32_t bar_colour() {  // the title bar (and the menu, in the clean look)
    if (g_look == ui_theme::kLookTape) return 0x0B0B0D;
    if (g_look == ui_theme::kLookHouse) return 0x130D0A;
    return g.dark ? 0x0B0D0C : 0xE2E6DF;
}
uint32_t bar_ink() { return g_look == ui_theme::kLookClean && !g.dark ? 0x39413C : 0xC9C6BC; }

HWND g_hot = nullptr;  // the owner-drawn button the mouse is on

// ---- the headings
struct Heading { std::wstring title, sub; };
bool balance_page(int p) { return p == kPageBalPresets || p == kPageBalAdvanced || p == kPageBalBosses || p == kPageBalSupplies || p == kPageBalDlcs; }
Heading heading_of(int page) {
    if (balance_page(page)) return {L"Balancing", L"how tough enemies and bosses are"};
    switch (page) {
        case 2: return {L"Resident Evil 8", L"co-op by croissant"};
        case 3: return {L"BioRand 7", L"randomizer"};
        case 4: return {L"Settings", L"folders, updates, VR"};
        case kPageChar: return {L"Character", L"who you play as"};
        case kPageRules: return {L"Rules", L"death, revives, health bars"};
        case kPageSaves: return {L"Saves", L"your co-op saves"};
        case kPageLog: return {L"Log", L"what the launcher is doing"};
        default: return {L"Play", L"Resident Evil 7 online co-op"};
    }
}

// ---- THE BACKDROP: everything the window itself paints, kept as one picture until the size, page or look changes. The menu's buttons take what is behind them from it.
struct Backdrop {
    int w = 0, h = 0, page = -1, look = -1;
    bool dark = false;
    HDC dc = nullptr;
    HBITMAP bmp = nullptr;
    uint32_t* px = nullptr;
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
void paint_house_backdrop(uint32_t* px, int w, int nav, int top, int head, int foot) {
    const int stripe = std::max(4, S(23)), step = S(46);
    for (int y = top; y < foot; ++y)  // faded wallpaper: stripes, a small diamond on every second one, damp stains
        for (int x = 0; x < nav; ++x) {
            const int n = x / stripe, cx = n * stripe + stripe / 2, cy = (y + (n / 2 % 2) * step / 2) / step * step + step / 2 - (n / 2 % 2) * step / 2;
            uint32_t c = n % 2 ? 0x4B4836 : 0x423F2F;
            const int dist = std::abs(x - cx) * 3 / 2 + std::abs(y - cy);
            if (n % 2 && (dist < S(5) || (dist > S(8) && dist < S(10)))) c = 0x6A6144;
            const double damp = soft_noise(x / static_cast<double>(S(60)), y / static_cast<double>(S(75)));
            px[y * w + x] = shade(c, (noise_at(x, y) - 128.0) / 26.0 - 46.0 * std::max(0.0, damp - 0.42) - 13 - 10.0 * (y - top) / std::max(1, foot - top) + (x >= nav - S(3) ? -22 : 0));
        }
    const int plank = std::max(8, S(21));
    for (int y = top; y < head; ++y)  // boards, with the light of a candle from the right
        for (int x = nav; x < w; ++x) {
            const int p = (y - top) / plank, in = (y - top) % plank;
            double v = 26 * soft_noise((x + p * 977) / static_cast<double>(S(95)), (y + p * 31) / 2.6) + 12 * soft_noise((x + p * 311) / static_cast<double>(S(14)), y / 1.3);
            if (in == 0) v -= 26;
            const double dx = (x - (w - S(120))) / static_cast<double>(S(330)), dy = (y - (top + S(14))) / static_cast<double>(S(95));
            const double glow = std::max(0.0, 1.0 - std::sqrt(dx * dx + dy * dy));
            const uint32_t c = shade(0x27170E, v);
            px[y * w + x] = shade(c, 0) + ((static_cast<uint32_t>(58 * glow) << 16) | (static_cast<uint32_t>(32 * glow) << 8) | static_cast<uint32_t>(8 * glow));
        }
}
const Backdrop& backdrop() {
    RECT rc{};
    GetClientRect(g.hwnd, &rc);
    const int w = std::max(1L, rc.right), h = std::max(1L, rc.bottom), page = balance_page(g.page) ? static_cast<int>(kPageBalPresets) : g.page;
    if (g_bd.px && g_bd.w == w && g_bd.h == h && g_bd.page == page && g_bd.look == g_look && g_bd.dark == g.dark) return g_bd;
    if (!g_bd.px || g_bd.w != w || g_bd.h != h) {
        if (g_bd.dc) DeleteDC(g_bd.dc);
        if (g_bd.bmp) DeleteObject(g_bd.bmp);
        g_bd = Backdrop{};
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
    g_bd.page = page, g_bd.look = g_look, g_bd.dark = g.dark;
    const ui_theme::Palette pal = pal_now();
    const uint32_t accent = ui_theme::accent_of(pal, page_game());
    const int nav = std::min(w, S(shell::kNavW)), top = std::min(h, S(shell::kTitleH)), head = std::min(h, S(shell::kTitleH + shell::kHeadH)), foot = std::max(head, h - S(shell::kFootH));
    GdiFlush();
    HDC dc = g_bd.dc;
    fill_box(dc, 0, 0, w, h, pal.window);
    fill_box(dc, 0, 0, w, top, bar_colour());
    if (g_look == ui_theme::kLookClean) fill_box(dc, 0, top, nav, foot, bar_colour());
    GdiFlush();
    if (g_look == ui_theme::kLookTape) paint_tape_backdrop(g_bd.px, w, nav, top, head, foot);
    if (g_look == ui_theme::kLookHouse) paint_house_backdrop(g_bd.px, w, nav, top, head, foot);
    // the title bar's words
    put_text(dc, g.font, bar_ink(), widen(ui_theme::app_title()) + L"  v" + widen(kReleaseVersion) + (g_demo ? L"   design preview" : L""), RECT{S(14), 0, w, top}, DT_LEFT | DT_VCENTER);
    // the heading
    const Heading t = heading_of(g.page);
    const uint32_t ink = g_look == ui_theme::kLookClean ? pal.text : 0xF3EFE2;
    const RECT hr{S(shell::kX), top, w - S(250), head - S(2)};
    if (g_look == ui_theme::kLookTape) {  // the colours of a worn tape do not quite meet
        put_text(dc, g_lf.head, 0x7E2B2B, t.title, RECT{hr.left - S(2), hr.top, hr.right, hr.bottom}, DT_LEFT | DT_VCENTER);
        put_text(dc, g_lf.head, 0x1F6470, t.title, RECT{hr.left + S(2), hr.top, hr.right, hr.bottom}, DT_LEFT | DT_VCENTER);
    }
    put_text(dc, g_lf.head, ink, t.title, hr, DT_LEFT | DT_VCENTER);
    SIZE sz{};
    HGDIOBJ of = SelectObject(dc, g_lf.head);
    GetTextExtentPoint32W(dc, t.title.c_str(), static_cast<int>(t.title.size()), &sz);
    SelectObject(dc, of);
    put_text(dc, g.font, g_look == ui_theme::kLookClean ? pal.muted : 0xC2BCAC, t.sub, RECT{hr.left + sz.cx + S(16), hr.top + S(5), hr.right, hr.bottom}, DT_LEFT | DT_VCENTER);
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

// ---- THE MENU
bool nav_here(int id) {
    switch (id) {
        case IDC_TAB_RE7: return g.page == 1;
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
    for (const int n : {IDC_TAB_RE7, IDC_NAV_CHAR, IDC_NAV_BAL, IDC_NAV_RULES, IDC_NAV_SAVES, IDC_TAB_BIORAND, IDC_SETTINGS, IDC_TAB_RE8, IDC_BUG, IDC_DISCORD}) if (n == id) return true;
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
        RECT tr{S(16), 0, w - S(6), h};
        if (g_look == ui_theme::kLookTape && !small_one) {  // a tape on the shelf, seen from its back; the chosen one is pulled out
            const int x = here ? S(12) : hot ? S(6) : 0, r = w - S(14) + x;
            fill_box(dc, x, S(1), r, h - S(1), 0x050506);
            fill_box(dc, x, S(1), r, S(2), 0x3A3A40);
            fill_box(dc, x + S(7), S(6), r - S(7), h - S(6), here ? 0xF1E9D2 : 0xC9C1AB);
            fill_box(dc, x + S(7), S(6), x + S(15), h - S(6), colour);
            for (int i = 0; i < 2; ++i) fill_box(dc, r - S(17) + i * S(4), S(6), r - S(15) + i * S(4), h - S(6), colour);
            tr.left = x + S(22), tr.right = r - S(18);
            put_text(dc, g_lf.nav, 0x1C1A17, text, tr, DT_LEFT | DT_VCENTER);
        } else if (g_look == ui_theme::kLookHouse && !small_one) {  // a small wooden sign; the chosen one is brass
            const uint32_t face = here ? 0xC9964A : hot ? 0x4A3324 : 0x36251A;
            fill_box(dc, S(2), S(3), w - S(4), h - S(1), 0x120C08);
            fill_box(dc, S(2), S(1), w - S(6), h - S(4), face);
            for (int y = S(2); y < h - S(5); y += S(4)) fill_box(dc, S(3), y, w - S(7), y + 1, shade(face, here ? 9 : -5));
            fill_box(dc, S(2), S(1), w - S(6), S(2), shade(face, 26));
            for (const int x : {S(8), w - S(14)}) fill_box(dc, x, h / 2 - S(3), x + S(3), h / 2, here ? 0x6B4A1C : 0x8A7550);
            if (colour != pal.accent_re7) fill_box(dc, S(2), S(1), S(5), h - S(4), colour);
            tr.left = S(19), tr.bottom -= S(3);
            put_text(dc, g_lf.nav, here ? 0x1F1408 : 0xEBDDC4, text, tr, DT_LEFT | DT_VCENTER);
        } else {
            const bool plain = g_look == ui_theme::kLookClean;
            if (here || hot) fill_box(dc, 0, 0, w, h, plain ? (here ? pal.panel : shade(bar_colour(), g.dark ? 9 : -9)) : 0x2A2620);
            if (here) fill_box(dc, 0, 0, S(3), h, colour);
            put_text(dc, small_one ? g.font : g_lf.nav, plain ? (here ? pal.text : g.dark ? 0xA9AFA8 : 0x39413C) : 0xE6DDCB, text, tr, DT_LEFT | DT_VCENTER);
            if (plain && !here && colour != pal.accent_re7) fill_box(dc, w - S(14), h / 2 - S(3), w - S(8), h / 2 + S(3), colour);
        }
        if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
            RECT fr{1, 1, w - 1, h - 1};
            DrawFocusRect(dc, &fr);
        }
    });
}

// ---- THE TITLE BAR'S BUTTONS: the three looks (while the owner chooses), minimise, maximise, close
void draw_bar_button(const DRAWITEMSTRUCT* d) {
    const int id = static_cast<int>(d->CtlID);
    const bool hot = g_hot == d->hwndItem;
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        const uint32_t under = bar_colour();
        const bool look = id >= IDC_LOOK && id < IDC_LOOK + ui_theme::kLooks, on = look && id - IDC_LOOK == g_look;
        const uint32_t face = on ? pal_now().accent_re7 : hot ? (id == IDC_WIN_CLOSE ? 0xC42B1C : shade(under, g_look == ui_theme::kLookClean && !g.dark ? -20 : 32)) : under;
        fill_box(dc, 0, 0, w, h, face);
        const uint32_t ink = on ? pal_now().on_accent : hot && id == IDC_WIN_CLOSE ? 0xFFFFFF : bar_ink();
        if (look) {
            wchar_t t[40] = {};
            GetWindowTextW(d->hwndItem, t, 39);
            put_text(dc, g_lf.tiny, ink, t, RECT{0, 0, w, h}, DT_CENTER | DT_VCENTER);
            return;
        }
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

// ---- THE STATE, at the right of the heading: what is going on, in one or two words (and, on the tape, its counter)
struct { std::wstring text; uint32_t colour = 0; ULONGLONG since = 0; } g_state;
void draw_state(const DRAWITEMSTRUCT* d) {
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        copy_backdrop(dc, d->hwndItem, RECT{0, 0, w, h});
        const uint32_t ink = g_look == ui_theme::kLookClean ? pal_now().text : 0xF3EFE2;
        SIZE sz{};
        HFONT f = g_look == ui_theme::kLookTape ? g_lf.mono : g.font;
        HGDIOBJ of = SelectObject(dc, f);
        GetTextExtentPoint32W(dc, g_state.text.c_str(), static_cast<int>(g_state.text.size()), &sz);
        SelectObject(dc, of);
        const bool tape = g_look == ui_theme::kLookTape;
        const RECT line{0, 0, w, tape ? h / 2 : h};
        put_text(dc, f, ink, g_state.text, line, DT_RIGHT | DT_VCENTER);
        const int r = S(4), cx = w - sz.cx - S(14), cy = (line.bottom) / 2;
        fill_ellipse(dc, cx - r, cy - r, cx + r + 1, cy + r + 1, g_state.colour);
        if (tape) {
            const ULONGLONG s = g.ui_running && g_state.since ? (GetTickCount64() - g_state.since) / 1000 : 0;
            wchar_t t[32];
            swprintf_s(t, L"SP  %llu:%02llu:%02llu", s / 3600, s / 60 % 60, s % 60);
            put_text(dc, f, 0xC2BCAC, t, RECT{0, h / 2, w, h}, DT_RIGHT | DT_VCENTER);
        }
    });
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
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        fill_box(dc, 0, 0, w, h, pal.window);
        const int gap = S(10), cw = w - gap, ch = h - S(2);
        const uint32_t line = empty ? pal.border : pal.accent_re7;
        const auto edge = [&](HDC big, int k, int rad, uint32_t rim, uint32_t face) {
            fill_round(big, 0, 0, cw * k, ch * k, 2 * rad * k, rim);
            fill_round(big, k, k, (cw - 1) * k, (ch - 1) * k, 2 * rad * k, face);
        };
        RECT nr{}, sr{}, hr{}, ar{};
        UINT how = DT_LEFT | DT_VCENTER;
        uint32_t name_ink = empty ? pal.muted : pal.text, state_ink = pal.muted;
        if (g_look == ui_theme::kLookTape) {  // a cassette: the label with the name on it, and the window with the two reels under it
            const uint32_t body = empty ? pal.window : 0x0A0A0C, label = empty ? pal.panel : 0xEFE7D0;
            const int cx = cw / 2 - (kick ? S(28) : 0), reel = S(kick ? 27 : 34), half = S(kick ? 49 : 58), ry = ch - S(27);
            const double turn = g.ui_running && !empty ? static_cast<double>(GetTickCount64() % 60000) / 420.0 : 0.4;
            draw_smooth(dc, 0, 0, cw, ch, pal.window, [&](HDC big, int k) {
                edge(big, k, S(6), empty ? pal.border : 0x45454C, body);
                fill_round(big, S(10) * k, S(9) * k, (cw - S(10)) * k, S(64) * k, S(6) * k, label);
                if (!empty) fill_box(big, S(10) * k, S(14) * k, (cw - S(10)) * k, S(18) * k, pal.accent_re7);
                fill_round(big, (cx - half) * k, (ry - S(17)) * k, (cx + half) * k, (ry + S(17)) * k, S(8) * k, empty ? pal.panel : 0x26262B);
                for (const int side : {-1, 1}) {
                    const int rx = (cx + side * reel) * k, y = ry * k, r = S(14) * k;
                    fill_ellipse(big, rx - r, y - r, rx + r, y + r, empty ? pal.window : 0x5A3F2C);
                    fill_ellipse(big, rx - r / 2, y - r / 2, rx + r / 2, y + r / 2, empty ? pal.panel : 0xE9E4D6);
                    if (!empty) for (int i = 0; i < 3; ++i) {
                        const double a = turn + i * 2.0944;
                        stroke_line(big, rx, y, rx + static_cast<int>(std::cos(a) * r * 0.42), y + static_cast<int>(std::sin(a) * r * 0.42), S(2) * k, 0x26262B);
                    }
                }
            });
            if (!empty) name_ink = 0x1C1A17, state_ink = 0x4B463B;
            int left = S(18);
            if (!empty && pic && cw > S(200)) ar = RECT{S(18), S(23), S(54), S(59)}, left = S(62);
            nr = RECT{left, S(18), cw - S(14), S(43)};
            sr = RECT{left, S(42), cw - S(14), S(61)};
            hr = RECT{cx + half + S(6), ry - S(10), cw - S(12), ry + S(10)};
        } else if (g_look == ui_theme::kLookHouse) {  // a place at the table: the plate (their picture is on it), a fork and a knife
            const bool narrow_one = cw < S(240);  // four at the table: the name is under the plate
            const int pr = S(narrow_one ? 24 : 37), px = narrow_one ? cw / 2 : S(26) + pr, py = narrow_one ? S(39) : ch / 2;
            const uint32_t table = empty ? shade(pal.window, g.dark ? 8 : -8) : 0x4A2E1C, china = empty ? pal.panel : 0xEDE3CF, steel = empty ? pal.border : 0xB9B2A2;
            draw_smooth(dc, 0, 0, cw, ch, pal.window, [&](HDC big, int k) {
                edge(big, k, S(4), empty ? pal.border : 0x7A5231, table);
                if (!empty) for (int y = S(11); y < ch - S(6); y += S(13)) fill_box(big, S(3) * k, y * k, (cw - S(3)) * k, (y + 1) * k, shade(table, -9));
                const auto disc = [&](int r, uint32_t c) { fill_ellipse(big, (px - r) * k, (py - r) * k, (px + r) * k, (py + r) * k, c); };
                disc(pr + S(1), shade(table, empty ? 0 : -22));
                disc(pr, china);
                disc(pr - S(7), shade(china, empty ? -8 : -20));
                disc(pr - S(9), china);
                const int fx = px - pr - S(10), kx = px + pr + S(10);
                stroke_line(big, fx * k, (py - S(6)) * k, fx * k, (py + S(27)) * k, S(3) * k, steel);
                for (const int i : {-1, 0, 1}) stroke_line(big, (fx + i * S(3)) * k, (py - S(27)) * k, (fx + i * S(3)) * k, (py - S(9)) * k, S(1) * k, steel);
                stroke_line(big, (fx - S(3)) * k, (py - S(9)) * k, (fx + S(3)) * k, (py - S(9)) * k, S(2) * k, steel);
                stroke_line(big, kx * k, (py - S(26)) * k, kx * k, (py + S(4)) * k, S(5) * k, steel);
                stroke_line(big, kx * k, (py + S(4)) * k, kx * k, (py + S(27)) * k, S(3) * k, steel);
            });
            if (!empty) name_ink = 0xF6ECD9, state_ink = 0xD6C3A5;
            const int a = pr * 58 / 100, left = px + pr + S(22);
            if (!empty) ar = RECT{px - a, py - a, px + a, py + a};
            nr = RECT{left, py - S(30), cw - S(8), py - S(6)};
            sr = RECT{left, py - S(5), cw - S(8), py + S(14)};
            hr = RECT{left, py + S(14), cw - S(8), py + S(32)};
            if (narrow_one) nr = RECT{S(6), S(70), cw - S(6), S(92)}, sr = RECT{S(6), S(92), cw - S(6), S(111)}, hr = RECT{}, how = DT_CENTER | DT_VCENTER;
        } else {
            draw_smooth(dc, 0, 0, cw, ch, pal.window, [&](HDC big, int k) {
                edge(big, k, S(3), empty ? pal.border : shade(pal.panel, g.dark ? 24 : -30), empty ? pal.window : pal.panel);
                if (!empty) fill_box(big, 0, S(8) * k, S(3) * k, (ch - S(8)) * k, line);
                if (empty) {
                    fill_round(big, S(16) * k, (ch / 2 - S(24)) * k, S(64) * k, (ch / 2 + S(24)) * k, S(6) * k, pal.panel);
                    stroke_line(big, S(31) * k, ch / 2 * k, S(49) * k, ch / 2 * k, S(2) * k, pal.muted);
                    stroke_line(big, S(40) * k, (ch / 2 - S(9)) * k, S(40) * k, (ch / 2 + S(9)) * k, S(2) * k, pal.muted);
                }
            });
            if (!empty) ar = RECT{S(16), ch / 2 - S(24), S(64), ch / 2 + S(24)};
            nr = RECT{S(76), ch / 2 - S(28), cw - S(8), ch / 2 - S(4)};
            sr = RECT{S(76), ch / 2 - S(4), cw - S(8), ch / 2 + S(15)};
            hr = RECT{S(76), ch / 2 + S(15), cw - S(8), ch / 2 + S(33)};
        }
        if (ar.right > ar.left) draw_avatar(dc, ar, pic, name);
        put_text(dc, g_lf.card, name_ink, name, nr, how);
        put_text(dc, g_lf.tiny, state_ink, state, sr, how);
        if (!hours.empty() && !kick) put_text(dc, g_lf.tiny, g_look == ui_theme::kLookTape ? pal.muted : state_ink, hours, hr, DT_LEFT | DT_VCENTER);
        if (kick) {
            const RECT kr = lobby_kick_rect(RECT{0, 0, w, h});
            draw_smooth(dc, kr.left, kr.top, kr.right - kr.left, kr.bottom - kr.top, g_look == ui_theme::kLookTape ? 0x0A0A0C : g_look == ui_theme::kLookHouse ? 0x4A2E1C : pal.panel,
                        [&](HDC big, int k) { fill_round(big, 0, 0, (kr.right - kr.left) * k, (kr.bottom - kr.top) * k, S(6) * k, 0xA03030); });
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
void draw_start(const DRAWITEMSTRUCT* d) {
    const ui_theme::Palette pal = pal_now();
    const bool off = (d->itemState & ODS_DISABLED) != 0, down = (d->itemState & ODS_SELECTED) != 0, hot = g_hot == d->hwndItem;
    uint32_t face = off ? pal.panel : g.ui_running ? 0x7F2424 : pal.accent_re7;
    if (hot && !off) face = shade(face, 14);
    const uint32_t ink = off ? pal.muted : g.ui_running ? 0xFFFFFF : pal.on_accent;
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        const int push = down ? S(2) : 0, deep = g_look == ui_theme::kLookClean ? 0 : S(5), rad = g_look == ui_theme::kLookTape ? S(5) : S(4);
        draw_smooth(dc, 0, 0, w, h, pal.window, [&](HDC big, int k) {
            if (deep) fill_round(big, 0, deep * k, w * k, h * k, 2 * rad * k, shade(face, -75));  // the side of the key
            fill_round(big, 0, push * k, w * k, (h - deep + push) * k, 2 * rad * k, face);
            if (deep) fill_round(big, S(3) * k, (push + S(3)) * k, (w - S(3)) * k, (h - deep + push - S(3)) * k, 2 * rad * k, shade(face, 10));
            if (g_look == ui_theme::kLookHouse && !off) for (int y = S(9); y < h - deep - S(5); y += S(9)) fill_box(big, S(6) * k, (y + push) * k, (w - S(6)) * k, (y + push + 1) * k, shade(face, -7));
        });
        const std::wstring t = start_words();
        SIZE sz{};
        HGDIOBJ of = SelectObject(dc, g_lf.start);
        GetTextExtentPoint32W(dc, t.c_str(), static_cast<int>(t.size()), &sz);
        SelectObject(dc, of);
        const int mark = off ? 0 : S(30), x = (w - sz.cx - mark) / 2, cy = (h - deep) / 2 + push;
        if (!off) draw_smooth(dc, x, cy - S(9), S(18), S(18), g_look == ui_theme::kLookClean ? face : shade(face, 10), [&](HDC big, int k) {
            if (g.ui_running) { fill_box(big, S(2) * k, S(2) * k, S(16) * k, S(16) * k, ink); return; }
            const POINT p[3] = {{S(3) * k, S(1) * k}, {S(17) * k, S(9) * k}, {S(3) * k, S(17) * k}};
            HBRUSH b = CreateSolidBrush(rgb_of(ink));
            HGDIOBJ ob = SelectObject(big, b), op = SelectObject(big, GetStockObject(NULL_PEN));
            Polygon(big, p, 3);
            SelectObject(big, op);
            SelectObject(big, ob);
            DeleteObject(b);
        });
        put_text(dc, g_lf.start, ink, t, RECT{x + mark, push, w, h - deep + push}, DT_LEFT | DT_VCENTER);
        if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) {
            RECT fr{S(4), S(4), w - S(4), h - deep - S(4)};
            DrawFocusRect(dc, &fr);
        }
    });
}
void draw_plain_button(const DRAWITEMSTRUCT* d) {  // every other button: the system's own look is gone
    const ui_theme::Palette pal = pal_now();
    const bool off = (d->itemState & ODS_DISABLED) != 0, down = (d->itemState & ODS_SELECTED) != 0, hot = g_hot == d->hwndItem && !off;
    const uint32_t face = down ? pal.border : hot ? shade(pal.panel, g.dark ? 14 : -12) : pal.panel;
    wchar_t text[160] = {};
    GetWindowTextW(d->hwndItem, text, 159);
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        const int rad = g_look == ui_theme::kLookTape ? S(3) : S(4);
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
    put(IDC_ST_REMOTE, 1, kX, 218, W + 10, 122, A_W);  // (each slot ends with a gap: the last one's is outside the edge)
    put(IDC_LOBBY4, 1, kX, 350, 190, 22);
    put(IDC_INVITE, 1, kX + 200, 347, 140, 28);
    put(IDC_GIVE_HOST, 1, R - 190, 347, 190, 28, A_X);
    put(IDC_START, 1, kX, 386, W, 62, A_W);
    put(IDC_BAL_MAIN, 1, kX, 464, 236, 22);
    put(IDC_SPEEDRUN, 1, kX + 250, 464, 320, 22);
    for (int i = 0; i < 4; ++i) put(IDC_CHIP + i, 1, kX + i * (W + 8) / 4, 496, (W + 8) / 4 - 8, 30);
    put(label_named(L"Game hook:"), 1, kX, 546, 80, 20);
    put(IDC_ST_HOOK, 1, kX + 84, 546, W - 84, 20, A_W);
    put(IDC_ROW_LBL, 1, kX, 576, 80, 20);
    put(IDC_ST_PKTS, 1, kX + 84, 576, W - 84, 20, A_W);
    put(IDC_ROW_BAR, 1, kX + 84, 574, W - 84 - 150, 22, A_W);
    put(IDC_ROW_BTN, 1, R - 142, 572, 142, 26, A_X);
    put(label_named(L"Updates:"), 1, kX, 608, 80, 20);
    put(IDC_UPD_ST, 1, kX + 84, 608, W - 84 - 150, 20, A_W);
    put(IDC_UPD_BAR, 1, kX + 84, 606, W - 84 - 150, 22, A_W);
    put(IDC_UPD_BTN, 1, R - 142, 604, 142, 28, A_X);
    // Character: the list is always open here; the drop-down it stands for is hidden
    put(IDC_PLAYAS, 99, kX, 114, 300, 420);
    put(g.playas_note, kPageChar, kX, 116, W, 22, A_W);
    put(IDC_CHAR_LIST, kPageChar, kX, 146, 420, 484, A_H);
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
    put(IDC_STRIP_NOTE, 4, kX + 204, 352, 260, 20);
    put(IDC_FUT_VR, 4, kX, 350, 190, 22);
    put(IDC_FUT_VR_LINK, 4, R - 240, 347, 240, 28, A_X);
    put(IDC_UPD_AUTO, 4, kX, 386, 320, 22);
    put(IDC_ALPHA_BTN, 4, R - 240, 383, 240, 28, A_X);
    put(IDC_INSTALL, 4, kX, 424, 180, 32);
    // every page: the menu, the title bar, the state, the status line
    const struct { int id; const wchar_t* text; int y; } menu[] = {{IDC_TAB_RE7, L"Play", 48}, {IDC_NAV_CHAR, L"Character", 88}, {IDC_NAV_BAL, L"Balancing", 128}, {IDC_NAV_RULES, L"Rules", 168},
        {IDC_NAV_SAVES, L"Saves", 208}, {IDC_TAB_BIORAND, L"BioRand 7", 248}, {IDC_SETTINGS, L"Settings", 288}, {IDC_TAB_RE8, L"Resident Evil 8", 344}};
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
    for (int i = 0; i < ui_theme::kLooks; ++i) put(IDC_LOOK + i, 0, kW - 490 + i * 90, 6, 88, 24, A_X);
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
}
void draw_char_row(const DRAWITEMSTRUCT* d) {
    if (d->itemID == static_cast<UINT>(-1)) return;
    const ui_theme::Palette pal = pal_now();
    const bool on = (d->itemState & ODS_SELECTED) != 0;
    wchar_t t[256] = {};
    if (SendMessageW(d->hwndItem, LB_GETTEXTLEN, d->itemID, 0) < 255) SendMessageW(d->hwndItem, LB_GETTEXT, d->itemID, reinterpret_cast<LPARAM>(t));
    draw_buffered(d->hDC, d->rcItem, [&](HDC dc, int w, int h) {
        fill_box(dc, 0, 0, w, h, on ? pal.accent_re7 : pal.edit_bg);
        put_text(dc, g.font, on ? pal.on_accent : pal.edit_text, t, RECT{S(10), 0, w - S(6), h}, DT_LEFT | DT_VCENTER);
    });
}

// ---- every tick of the window's timer: the state, the four short lines under Start, the reels
void shell_tick(const Status& st) {
    const ui_theme::Palette pal = pal_now();
    std::wstring text;
    uint32_t col = 0;
    const uint32_t green = 0x63B36A, amber = 0xF0A23A, red = 0xE0322E, grey = 0x8C8F8C;
    if (!st.running) text = IsWindowEnabled(g.start) ? L"Ready" : L"Updating", col = IsWindowEnabled(g.start) ? green : amber;
    else if (st.foreign_protocol != 0) text = L"Different versions", col = red;
    else if (st.peer_active) text = L"Playing together", col = g_look == ui_theme::kLookTape ? red : green;
    else text = L"Waiting for players", col = amber;
    (void)grey;
    if (st.running && !g_state.since) g_state.since = GetTickCount64();
    if (!st.running) g_state.since = 0;
    static ULONGLONG second = 0;
    const ULONGLONG now = GetTickCount64() / 1000;
    if (text != g_state.text || col != g_state.colour || (g_look == ui_theme::kLookTape && st.running && now != second)) {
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
        set_text_if(IDC_CHIP, L"Playing as: " + as);
        set_text_if(IDC_CHIP + 1, L"Death: " + death);
        set_text_if(IDC_CHIP + 2, IsDlgButtonChecked(g.hwnd, IDC_BAL_MAIN) == BST_CHECKED ? L"Balancing: on" : L"Balancing: off");
        set_text_if(IDC_CHIP + 3, L"Co-op saves");
        if (g_look == ui_theme::kLookTape && st.running && motion_wanted()) InvalidateRect(g.st_remote, nullptr, FALSE);
    }
    (void)pal;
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
