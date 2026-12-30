// (13.147) THE CASSETTE AS A PLAYER CARD, and the stickers. Included by gui_card.inl, after gui_mold.inl. The owner: "the cassetes can be like a player card that will be shown when someone clicks on the other
// persons profile, we should make more detailed cassettes"; "more detailed and more variety of stickers, related to re7 and 8"; and "up to three stickers you drag onto your tape".
// Its parts are ready-made pictures (tools/mold/tape.js, stickers.js; resources 326 and up). A part that takes a colour comes in two: what is there without the colour, and half of what the colour adds.
enum TapePic { kPicStickers = 326, kPicShell, kPicShellTint, kPicReels, kPicLabel, kPicLabelTint, kPicPolaroid, kPicTapeBit };
constexpr double kTapeW = 386, kTapeH = 212, kStickSize = 66;  // the cassette's own units

uint32_t tinted(uint32_t plain, uint32_t adds, uint32_t colour) {
    uint32_t o = 0;
    for (int s = 0; s < 24; s += 8) o |= std::min(255u, ((plain >> s) & 255u) + ((adds >> s) & 255u) * ((colour >> s) & 255u) * 2 / 255u) << s;
    return o;
}
Layer tinted_layer(int plain, int adds, int row, int rows, uint32_t colour, int w, int h) {  // (copies: `surface` may forget the first while it makes the second)
    Layer a = surface(plain, w, h, row, rows);
    const Layer b = surface(adds, w, h, row, rows);
    for (size_t i = 0; i < a.px.size() && i < b.px.size(); ++i) a.px[i] = 0xFF000000u | tinted(a.px[i], b.px[i], colour);
    return a;
}
uint32_t faded(uint32_t c, double a) {  // an opaque colour, seen through
    const uint32_t q = static_cast<uint32_t>(std::clamp(a, 0.0, 1.0) * 255 + 0.5);
    uint32_t o = q << 24;
    for (int s = 0; s < 24; s += 8) o |= ((c >> s) & 255u) * q / 255u << s;
    return o;
}
void round_off(Layer& l, double r) {  // round corners, one pixel soft
    for (int y = 0; y < l.h; ++y) for (int x = 0; x < l.w; ++x) {
        const double dx = std::max(0.0, std::abs(x + 0.5 - l.w / 2.0) - l.w / 2.0 + r), dy = std::max(0.0, std::abs(y + 0.5 - l.h / 2.0) - l.h / 2.0 + r), in = r - std::hypot(dx, dy);
        if (in < 0.5) { uint32_t& p = l.px[static_cast<size_t>(y) * l.w + x]; p = faded(p, in + 0.5); }
    }
}
void lay_into(Layer& to, const Layer& l, int x0, int y0) {  // onto what is opaque there
    for (int y = std::max(0, -y0); y < l.h && y + y0 < to.h; ++y) for (int x = std::max(0, -x0); x < l.w && x + x0 < to.w; ++x) {
        uint32_t& p = to.px[static_cast<size_t>(y + y0) * to.w + x + x0];
        const uint32_t c = l.at(x, y);
        if (c >> 24) p = (p & 0xFF000000u) | over(p, c);
    }
}
Layer turned(const Layer& l, double degrees) {  // about its middle
    if (l.w == 0 || std::abs(degrees) < 0.01) return l;
    const double a = degrees * 3.14159265358979 / 180, c = std::cos(a), s = std::sin(a);
    Layer o;
    o.w = static_cast<int>(std::ceil(std::abs(l.w * c) + std::abs(l.h * s))) + 2, o.h = static_cast<int>(std::ceil(std::abs(l.w * s) + std::abs(l.h * c))) + 2;
    o.px.assign(static_cast<size_t>(o.w) * o.h, 0);
    const auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= l.w || y >= l.h ? 0u : l.at(x, y); };
    for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) {
        const double u = x + 0.5 - o.w / 2.0, v = y + 0.5 - o.h / 2.0, fx = u * c + v * s + l.w / 2.0 - 0.5, fy = -u * s + v * c + l.h / 2.0 - 0.5;
        const int ix = static_cast<int>(std::floor(fx)), iy = static_cast<int>(std::floor(fy));
        if (ix < -1 || iy < -1 || ix >= l.w || iy >= l.h) continue;
        const double wx = fx - ix, wy = fy - iy;
        const uint32_t p[4] = {at(ix, iy), at(ix + 1, iy), at(ix, iy + 1), at(ix + 1, iy + 1)};
        uint32_t r = 0;
        for (int k = 0; k < 32; k += 8) r |= static_cast<uint32_t>((((p[0] >> k) & 255) * (1 - wx) + ((p[1] >> k) & 255) * wx) * (1 - wy) + (((p[2] >> k) & 255) * (1 - wx) + ((p[3] >> k) & 255) * wx) * wy + 0.5) << k;
        o.px[static_cast<size_t>(y) * o.w + x] = r;
    }
    return o;
}
void lay_shadow(HDC dc, int x, int y, const Layer& l, int part) {  // its own shape, dark
    Layer d = l;
    for (uint32_t& p : d.px) p &= 0xFF000000u;
    lay(dc, x, y, d, part);
}

// ---- a sticker
const Layer& sticker_layer(int id, int size, int turn) {
    static std::map<std::tuple<int, int, int>, Layer> made;
    if (made.size() > 160) made.clear();
    const auto key = std::make_tuple(id, size, turn);
    if (const auto it = made.find(key); it != made.end()) return it->second;
    static const BannerArt sheet = [] { const std::string png = load_resource(kPicStickers); return png.empty() ? BannerArt{} : load_banner_art(png.data(), png.size(), true); }();
    BannerArt one;
    const int cell = sheet.w / 8, sx = (id - 1) % 8 * cell, sy = (id - 1) / 8 * cell;
    if (sheet.ok() && id > 0 && sy + cell <= sheet.h) {
        one.w = one.h = cell;
        for (int y = 0; y < cell; ++y) for (int x = 0; x < cell; ++x) one.px.push_back(sheet.px[static_cast<size_t>(sy + y) * sheet.w + sx + x]);
    }
    return made[key] = turned(scaled(one, 0, cell, size, size), turn);
}
void draw_sticker(HDC dc, double cx, double cy, int size, int id, int turn = 0, bool open = true) {  // its middle; not open: only a dark shape of it
    const Layer& l = sticker_layer(id, size, turn);
    if (l.w == 0) return;
    const int x = static_cast<int>(std::lround(cx - l.w / 2.0)), y = static_cast<int>(std::lround(cy - l.h / 2.0));
    if (!open) return lay(dc, x, y, l, 110, 0.35);
    lay_shadow(dc, x + std::max(1, size / 40), y + std::max(1, size / 28), l, 120);
    lay(dc, x, y, l);
}

// ---- the cassette
const Layer& tape_body(const Tape& t, int w, bool whole = true) {  // shell, reels and label; whole = false: only the shell
    static std::map<std::string, Layer> made;
    if (made.size() > 48) made.clear();
    const std::string key = tape_colours(t) + "." + std::to_string(t.finish) + "." + std::to_string(w) + (whole ? "w" : "s");
    if (const auto it = made.find(key); it != made.end()) return it->second;
    const double u = w / kTapeW;
    const auto Z = [&](double v) { return static_cast<int>(std::lround(v * u)); };
    Layer all = tinted_layer(kPicShell, kPicShellTint, std::clamp(t.finish, 0, kFinishMaster), 8, t.body, w, Z(kTapeH));
    if (whole) {
        Layer wheels;  // both rows of one picture: without the colour, and what it adds
        const int ww = Z(230), wh = Z(44), lw = Z(310), lh = Z(118);
        wheels = surface(kPicReels, ww, wh, 0, 2);
        const Layer adds = surface(kPicReels, ww, wh, 1, 2);
        for (size_t i = 0; i < wheels.px.size() && i < adds.px.size(); ++i) wheels.px[i] = 0xFF000000u | tinted(wheels.px[i], adds.px[i], t.reel);
        round_off(wheels, 7 * u);
        lay_into(all, wheels, Z(78), Z(146));
        Layer label = surface(kPicLabel, lw, lh);
        const Layer paper = surface(kPicLabelTint, lw, lh, 0, 2), stripe = surface(kPicLabelTint, lw, lh, 1, 2);
        for (size_t i = 0; i < label.px.size() && i < paper.px.size() && i < stripe.px.size(); ++i) {
            const uint32_t a = label.px[i] >> 24;
            if (!a) continue;
            uint32_t c = 0;
            for (int s = 0; s < 24; s += 8) c |= std::min(255u, ((label.px[i] >> s) & 255u) * 255u / a) << s;
            label.px[i] = faded(tinted(tinted(c, paper.px[i], t.label), stripe.px[i], t.stripe), a / 255.0);
        }
        lay_into(all, label, Z(38), Z(14));
    }
    round_off(all, 9 * u);
    return made[key] = std::move(all);
}
const Layer& taped_photo(const std::string& key, double u) {  // an instant picture, 80 x 92, a little crooked
    static std::map<std::pair<std::string, int>, Layer> made;
    if (made.size() > 30) made.clear();
    const int w = static_cast<int>(std::lround(80 * u)), h = static_cast<int>(std::lround(92 * u)), side = static_cast<int>(std::lround(71 * u)), e = static_cast<int>(std::lround(4.5 * u));
    const auto id = std::make_pair(key, w);
    if (const auto it = made.find(id); it != made.end()) return it->second;
    Layer all;
    all.w = w, all.h = h, all.px.assign(static_cast<size_t>(w) * h, 0xFF15120Fu);
    Layer face = player_photo(key, side, side, 0, 100);
    for (uint32_t& p : face.px) { uint32_t c = 0xFF000000u; for (int s = 0; s < 24; s += 8) { const double v = ((p >> s) & 255u) / 255.0; c |= static_cast<uint32_t>(255 * std::pow(v, 0.72) + 0.5) << s; } p = c; }  // lighter than on a dark page
    lay_into(all, face, e, e);
    lay_into(all, surface(kPicPolaroid, w, h), 0, 0);
    return made[id] = turned(all, 3);
}
struct CassetteLook {
    Tape t;
    std::wstring name, line, rank;
    std::string character;  // the photo when the player chose no picture
    std::vector<std::string> worn, marks;
    int creator = 0;
};
void draw_cassette(HDC dc, int x, int y, int w, const CassetteLook& f, bool shadow = true) {  // w pixels wide, as high as it is then (tape_high)
    const double u = w / kTapeW;
    const auto Z = [&](double v) { return static_cast<int>(std::lround(v * u)); };
    const Layer& body = tape_body(f.t, w);
    if (shadow) for (const int i : {5, 3, 1}) lay_shadow(dc, x + Z(i), y + Z(i + 1), body, 46);
    lay(dc, x, y, body);
    const bool dark = ink_on(f.t.label) == ink_on(0x000000);
    const uint32_t ink = dark ? 0xEDE6D6 : 0x251C14;
    const int left = x + Z(50), right = x + Z(252);
    const SizedFont name(L"Segoe Print", 21 * u, FW_BOLD), line(L"Segoe Print", 13 * u, FW_NORMAL), typed(L"Courier New", 11.5 * u, FW_BOLD), small_print(L"Courier New", 9.5 * u, FW_BOLD);
    put_text(dc, small_print.f, ink_on(f.t.stripe) == ink_on(0xFFFFFF) ? 0x251C14 : 0xF3EAD8, L"E-180", RECT{left, y + Z(14), right, y + Z(27)}, DT_LEFT | DT_VCENTER);
    int at = left;
    if (f.creator) draw_star(dc, at, y + Z(35), Z(19), kSeeThrough, f.creator == kPassTester), at += Z(24);
    put_text(dc, name.f, ink, f.name, RECT{at, y + Z(29), right, y + Z(61)}, DT_LEFT | DT_VCENTER);
    put_text(dc, line.f, ink, f.line, RECT{left, y + Z(59), right, y + Z(80)}, DT_LEFT | DT_VCENTER);
    std::wstring rank = f.rank;
    CharUpperBuffW(rank.data(), static_cast<DWORD>(rank.size()));
    put_text(dc, typed.f, f.creator ? (dark ? title_ink(f.creator) : f.creator == kPassTester ? 0x46525E : 0x8A5A00) : ink, rank, RECT{left, y + Z(79), right, y + Z(95)}, DT_LEFT | DT_VCENTER);
    at = left;
    for (const auto& k : f.worn) draw_medal(dc, at, y + Z(97), Z(30), badge_at(k), true, kSeeThrough, std::find(f.marks.begin(), f.marks.end(), k) != f.marks.end()), at += Z(32);
    const Layer& photo = taped_photo(photo_key(f.t, f.character), u);
    const int px = x + Z(296) - photo.w / 2, py = y + Z(75) - photo.h / 2;
    lay_shadow(dc, px + Z(1), py + Z(2), photo, 110);
    lay(dc, px, py, photo);
    const Layer bit = turned(surface(kPicTapeBit, Z(40), Z(15)), -4);
    lay(dc, x + Z(298) - bit.w / 2, y + Z(29) - bit.h / 2, bit);
    for (const auto& k : f.t.sticks) draw_sticker(dc, x + k.x * w / 1000.0, y + k.y * Z(kTapeH) / 1000.0, Z(kStickSize), k.id, k.turn);
}
int tape_high(int w) { return static_cast<int>(std::lround(w * kTapeH / kTapeW)); }
void draw_finish_strip(HDC dc, int x, int y, int w, int h, const Tape& t) {  // a strip of the shell, for the band under a photo
    const Layer& s = tape_body(t, std::max(w, S(386)), false);
    Layer l;
    l.w = w, l.h = h;
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) l.px.push_back(0xFF000000u | s.at(std::min(s.w - 1, i + (s.w - w) / 2), std::min(s.h - 1, s.h * 3 / 10 + j)));
    lay(dc, x, y, l);
}

// ---- PUTTING STICKERS ON: the big cassette of the editor. Press on a sticker and pull it; the mouse wheel turns it; pulled off the cassette, or with the right button, it is gone. From the list: a click, or pull it over.
struct { int held = -1; double dx = 0, dy = 0; Stick ghost; bool over = false; } g_stick;  // held: which of the draft's; ghost: one that comes from the list and is over the cassette
RECT big_tape_rect(HWND hw) {  // where the cassette lies in its control: a rim all round for what hangs over its edge
    RECT rc{};
    GetClientRect(hw, &rc);
    const int m = S(8), w = std::max(20, std::min(static_cast<int>(rc.right) - 2 * m, static_cast<int>((rc.bottom - 2 * m) * kTapeW / kTapeH)));
    return RECT{m, m, m + w, m + tape_high(w)};
}
void tape_edited(bool all) {  // while it is pulled only the cassette is drawn again
    for (const int id : {IDC_TAPE_BIG, IDC_TAPE_BIG2, IDC_TAPE_BIG3}) InvalidateRect(GetDlgItem(g.hwnd, id), nullptr, FALSE);
    if (all) redraw_card();
}
int stick_under(HWND hw, POINT p) {
    const RECT r = big_tape_rect(hw);
    const double w = r.right - r.left, h = r.bottom - r.top, reach = kStickSize * 0.46 * w / kTapeW;
    for (int i = static_cast<int>(g_draft.sticks.size()) - 1; i >= 0; --i) if (std::hypot(p.x - r.left - g_draft.sticks[i].x * w / 1000, p.y - r.top - g_draft.sticks[i].y * h / 1000) <= reach) return i;
    return -1;
}
bool on_tape(HWND hw, POINT p) { RECT r = big_tape_rect(hw); InflateRect(&r, S(6), S(6)); return PtInRect(&r, p) != FALSE; }
Stick stick_at(HWND hw, double x, double y, int id, int turn) {
    const RECT r = big_tape_rect(hw);
    return clean_stick(id, static_cast<int>(std::lround((x - r.left) * 1000 / (r.right - r.left))), static_cast<int>(std::lround((y - r.top) * 1000 / (r.bottom - r.top))), turn);
}
void sticker_note(int id) {  // why this one is still locked
    const Extra& e = stickers()[static_cast<size_t>(id)];
    set_text_if(IDC_EXTRA_NOTE, widen(e.name) + (e.badge ? L": earn the badge " + widen(badges()[static_cast<size_t>(badge_at(e.badge))].name) + L" in Resident Evil 8 first. (" + widen(badges()[static_cast<size_t>(badge_at(e.badge))].how) + L")"
                                                       : L": unlocks at " + std::to_wstring(e.points) + (e.points == 1 ? L" point." : L" points.") + L" You have " + std::to_wstring(g_card.points()) + L"."));
}
void add_sticker(int id, const Stick* where) {
    if (!g_card.may_wear(id)) return sticker_note(id);
    if (g_draft.sticks.size() >= kSticksMax) return set_text_if(IDC_EXTRA_NOTE, L"Three stickers are on it already. Pull one off the cassette first.");
    Stick k = old_stick(id);
    if (where) k = *where;
    else for (const Stick& s : {Stick{id, 885, 640, 12}, Stick{id, 115, 780, 348}, Stick{id, 890, 130, 8}}) {  // a free place
        k = s;
        if (std::none_of(g_draft.sticks.begin(), g_draft.sticks.end(), [&](const Stick& o) { return std::abs(o.x - s.x) < 120 && std::abs(o.y - s.y) < 200; })) break;
    }
    g_draft.sticks.push_back(k);
    tape_edited(true);
}
WNDPROC g_tape_proc = nullptr;
LRESULT CALLBACK big_tape_proc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    const POINT p{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
    auto& v = g_draft.sticks;
    switch (msg) {
        case WM_NCHITTEST: return HTCLIENT;  // (a label lets the mouse through)
        case WM_SETCURSOR: {
            POINT c{};
            GetCursorPos(&c);
            ScreenToClient(hw, &c);
            SetCursor(LoadCursorW(nullptr, stick_under(hw, c) >= 0 || g_stick.held >= 0 ? IDC_SIZEALL : IDC_ARROW));
            return TRUE;
        }
        case WM_LBUTTONDOWN: {
            const int i = stick_under(hw, p);
            if (i < 0) return 0;
            const Stick k = v[static_cast<size_t>(i)];
            v.erase(v.begin() + i), v.push_back(k);  // the one that is held lies on top
            const RECT r = big_tape_rect(hw);
            g_stick.held = static_cast<int>(v.size()) - 1, g_stick.dx = r.left + k.x * (r.right - r.left) / 1000.0 - p.x, g_stick.dy = r.top + k.y * (r.bottom - r.top) / 1000.0 - p.y;
            SetCapture(hw);
            tape_edited(false);
            return 0;
        }
        case WM_MOUSEMOVE:
            if (g_stick.held < 0 || g_stick.held >= static_cast<int>(v.size())) return 0;
            { Stick& k = v[static_cast<size_t>(g_stick.held)]; k = stick_at(hw, p.x + g_stick.dx, p.y + g_stick.dy, k.id, k.turn); }
            tape_edited(false);
            return 0;
        case WM_LBUTTONUP:
        case WM_CAPTURECHANGED: {
            const int i = g_stick.held;
            g_stick.held = -1;
            if (i < 0) return 0;
            if (msg == WM_LBUTTONUP) {
                if (!on_tape(hw, p) && i < static_cast<int>(v.size())) v.erase(v.begin() + i);  // pulled off
                ReleaseCapture();
            }
            tape_edited(true);
            return 0;
        }
        case WM_RBUTTONUP:
            if (const int i = stick_under(hw, p); i >= 0 && g_stick.held < 0) v.erase(v.begin() + i), tape_edited(true);
            return 0;
        case WM_MOUSEWHEEL: {
            POINT c = p;  // (of the screen)
            ScreenToClient(hw, &c);
            const int i = g_stick.held >= 0 ? g_stick.held : stick_under(hw, c);
            if (i >= 0 && i < static_cast<int>(v.size())) v[static_cast<size_t>(i)].turn = (v[static_cast<size_t>(i)].turn + (GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 10 : 350)) % 360, tape_edited(true);
            return 0;
        }
        case WM_NCDESTROY: SetWindowLongPtrW(hw, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_tape_proc)); break;
        default: break;
    }
    return CallWindowProcW(g_tape_proc, hw, msg, wp, lp);
}
void install_big_tape(HWND hw) {
    if (hw) g_tape_proc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hw, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(big_tape_proc)));
}
// The buttons of the list, before Windows sees the message: a sticker that is pulled over the cassette is shown there, and stays when the button is let go. (Let go outside of its own button Windows makes no click of it.)
void sticker_button(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    const int id = GetDlgCtrlID(hw) - IDC_STICKER;
    if (id <= 0 || id >= static_cast<int>(stickers().size())) return;
    if (msg == WM_MOUSEMOVE && (wp & MK_LBUTTON) && GetCapture() == hw && g_card.may_wear(id) && g_draft.sticks.size() < kSticksMax) {
        HWND big = GetDlgItem(g.hwnd, IDC_TAPE_BIG2);
        POINT c{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
        MapWindowPoints(hw, big, &c, 1);
        const bool was = g_stick.over;
        g_stick.over = on_tape(big, c);
        if (g_stick.over) g_stick.ghost = stick_at(big, c.x, c.y, id, 0);
        SetCursor(LoadCursorW(nullptr, IDC_HAND));
        if (g_stick.over || was) tape_edited(false);
    }
    if (msg == WM_LBUTTONUP && g_stick.over) {
        g_stick.over = false;
        const Stick k = g_stick.ghost;
        add_sticker(k.id, &k);
    }
    if (msg == WM_CAPTURECHANGED && g_stick.over) g_stick.over = false, tape_edited(false);
}
