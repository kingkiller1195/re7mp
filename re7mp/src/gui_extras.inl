// (13.131, docs/BADGES.md) WHAT POINTS UNLOCK, drawn: the finishes of a cassette, the stickers, and the characters' pictures. Included by gui_card.inl.

// The plastic's colour under a finish (the names beside the reels and the glass are matched to it)
uint32_t finish_base(int finish, uint32_t body, uint32_t behind) {
    return finish == 2 ? mix_colour(body, behind, 130) : finish == 4 ? mix_colour(0x6E4526, body, 40) : finish == 6 ? 0xCB9C36 : finish == kFinishMaster ? 0x141013 : body;
}
// Over the plastic, w x h of the enlarged picture; k = how much it is enlarged; `b` = finish_base
void paint_finish(HDC big, int finish, int w, int h, int k, double u, uint32_t b) {
    if (finish <= 0) return;
    const int keep = SaveDC(big), rad = static_cast<int>(12 * u * k), unit = std::max(1, static_cast<int>(std::lround(u * k)));
    HRGN rgn = CreateRoundRectRgn(k, k, w - k + 1, h - k + 1, rad, rad);
    SelectClipRgn(big, rgn);
    DeleteObject(rgn);
    const auto rnd = [](int a, int c) { return static_cast<double>(noise_at(a * 37 + 11, c * 53 + 7)) / 255.0; };
    switch (finish) {
        case 1:  // the snow of an empty channel
            for (int y = 0, r = 0; y < h; y += 2 * unit, ++r) {
                fill_box(big, 0, y, w, y + unit, shade(b, rnd(r, 1) * 46 - 14));
                for (int i = 0; i < 5; ++i) {
                    const int x = static_cast<int>(rnd(r, 10 + i) * w), l = static_cast<int>(rnd(r, 20 + i) * 16 + 2) * unit;
                    fill_box(big, x, y, x + l, y + unit, shade(b, rnd(r, 30 + i) * 150));
                }
            }
            break;
        case 2: {  // see-through plastic: two bands of light
            for (const auto& s : {std::pair<double, double>{0.08, 0.16}, {0.30, 0.05}}) {
                POINT p[4] = {{static_cast<int>(w * s.first), 0}, {static_cast<int>(w * (s.first + s.second)), 0}, {static_cast<int>(w * (s.first + s.second) - h * 0.6), h}, {static_cast<int>(w * s.first - h * 0.6), h}};
                HBRUSH br = CreateSolidBrush(rgb_of(shade(b, 34)));
                HGDIOBJ ob = SelectObject(big, br), op = SelectObject(big, GetStockObject(NULL_PEN));
                Polygon(big, p, 4);
                SelectObject(big, op);
                SelectObject(big, ob);
                DeleteObject(br);
            }
            fill_box(big, 0, 0, w, 3 * unit, shade(b, 50)), fill_box(big, 0, h - 3 * unit, w, h, shade(b, 30));
            break;
        }
        case 3:  // rust, more of it at the bottom and the edges
            for (int i = 0; i < 90; ++i) {
                const double x = rnd(i, 1), y = 1 - rnd(i, 2) * rnd(i, 3), r = (2 + rnd(i, 4) * 9) * unit;
                const uint32_t c = i % 3 == 0 ? 0x5C2C14 : i % 3 == 1 ? 0x8E4A20 : 0xB4672C;
                fill_ellipse(big, static_cast<int>(x * w - r), static_cast<int>(y * h - r * 0.6), static_cast<int>(x * w + r), static_cast<int>(y * h + r * 0.6), mix_colour(c, b, 40));
            }
            break;
        case 4:  // wood
            for (int y = 0; y < h; y += unit) fill_box(big, 0, y, w, y + unit, shade(b, soft_noise(3.1, y / (7.0 * unit)) * 34 - 17 + (y / unit % 4 == 0 ? -9 : 0)));
            for (int i = 0; i < 9; ++i) {
                int x = 0, y = static_cast<int>(rnd(i, 5) * h);
                while (x < w) {
                    const int nx = x + 9 * unit, ny = y + static_cast<int>((rnd(i, 40 + x / unit) - 0.5) * 5 * unit);
                    stroke_line(big, x, y, nx, ny, std::max(1, unit / 2), shade(b, -34));
                    x = nx, y = ny;
                }
            }
            break;
        case 5:  // the black mold, grown in from the edges
            for (int i = 0; i < 22; ++i) {
                double x = i % 2 ? rnd(i, 1) * w : (i % 4 ? 0 : w), y = i % 2 ? (i % 4 == 1 ? 0 : h) : rnd(i, 2) * h, a = std::atan2(h / 2.0 - y, w / 2.0 - x) + (rnd(i, 3) - 0.5) * 1.6;
                for (int s = 0; s < 14; ++s) {
                    a += (rnd(i, 50 + s) - 0.5) * 1.3;
                    const double nx = x + std::cos(a) * 6 * unit, ny = y + std::sin(a) * 6 * unit;
                    stroke_line(big, static_cast<int>(x), static_cast<int>(y), static_cast<int>(nx), static_cast<int>(ny), std::max(1, (15 - s) * unit / 2), s % 5 == 4 ? 0x2B3325 : 0x0C0F0B);
                    x = nx, y = ny;
                }
            }
            break;
        case 6:  // gold: brushed, with a shine across
            for (int x = 0; x < w; x += unit) {
                const double t = static_cast<double>(x) / w;
                fill_box(big, x, 0, x + unit, h, shade(b, 46 * std::cos((t - 0.32) * 9.0) + rnd(x / unit, 1) * 12 - 6));
            }
            fill_box(big, 0, 0, w, 2 * unit, 0xF6DC8C), fill_box(big, 0, h - 2 * unit, w, h, 0x8A651C);
            break;
        case kFinishMaster: {  // (13.133) the creator's: black glass, a red glow from below, gold rays from the reels and a gold edge
            for (int y = 0; y < h; y += unit) { const double t = static_cast<double>(y) / h; fill_box(big, 0, y, w, y + unit, mix_colour(b, 0xA3121C, static_cast<int>(200 * t * t))); }
            const int cx = w / 2, cy = h * 3 / 4;
            for (int i = 0; i < 26; ++i) {
                const double a = i * 6.28319 / 26 + 0.12, r0 = h * 0.16, r1 = w * (i % 2 ? 0.75 : 0.42);
                stroke_line(big, cx + static_cast<int>(std::cos(a) * r0), cy + static_cast<int>(std::sin(a) * r0), cx + static_cast<int>(std::cos(a) * r1), cy + static_cast<int>(std::sin(a) * r1), std::max(1, i % 2 ? unit / 2 : unit), i % 2 ? 0x8A651C : 0xE9BA3C);
            }
            fill_box(big, 0, 0, w, 3 * unit, 0xE9BA3C), fill_box(big, 0, h - 3 * unit, w, h, 0xCB9C36), fill_box(big, 0, 0, 3 * unit, h, 0xE9BA3C), fill_box(big, w - 3 * unit, 0, w, h, 0xCB9C36);
            break;
        }
        default: break;
    }
    RestoreDC(big, keep);
}

// The simple shapes in a square of 100 x 100 units, for the stickers
struct Pen100 {
    HDC dc;
    int left, top;
    double k;
    int X(double v) const { return left + static_cast<int>(std::lround(v * k)); }
    int Y(double v) const { return top + static_cast<int>(std::lround(v * k)); }
    void disc(double cx, double cy, double rx, double ry, uint32_t c) const { fill_ellipse(dc, X(cx - rx), Y(cy - ry), X(cx + rx), Y(cy + ry), c); }
    void round(double l, double t, double r, double b, double d, uint32_t c) const { fill_round(dc, X(l), Y(t), X(r), Y(b), static_cast<int>(d * k), c); }
    void line(double a, double b, double c, double d, double w, uint32_t col) const { stroke_line(dc, X(a), Y(b), X(c), Y(d), std::max(1, static_cast<int>(w * k)), col); }
    void shape(std::initializer_list<std::pair<double, double>> p, uint32_t c, double grow = 0) const {
        std::vector<POINT> v;
        for (const auto& q : p) v.push_back({X(q.first), Y(q.second)});
        HBRUSH br = CreateSolidBrush(rgb_of(c));
        HPEN pen = CreatePen(grow > 0 ? PS_SOLID : PS_NULL, std::max(1, static_cast<int>(2 * grow * k)), rgb_of(c));
        HGDIOBJ ob = SelectObject(dc, br), op = SelectObject(dc, pen);
        Polygon(dc, v.data(), static_cast<int>(v.size()));
        SelectObject(dc, op);
        SelectObject(dc, ob);
        DeleteObject(pen);
        DeleteObject(br);
    }
};
void draw_sticker(HDC dc, int x, int y, int size, int which, uint32_t behind, bool open = true) {
    if (which <= 0 || which >= static_cast<int>(stickers().size()) || size < 4) return;
    draw_smooth(dc, x, y, size, size, behind, [&](HDC big, int up) {
        const Pen100 p{big, 0, 0, size * up / 100.0};
        static const uint32_t ground[] = {0, 0x2F5D8C, 0xE8D3B0, 0x9DB7C6, 0x7FA046, 0xF1E9D8, 0x3A2F55, 0xD9822B, 0x17181B, 0x6A2348};
        const uint32_t g0 = open ? ground[which] : 0x3A3C42, ink = open ? 0x17181B : 0x74777F;
        const auto c = [&](uint32_t col) { return open ? col : ink; };
        p.disc(50, 50, 49, 49, open ? 0xFFFFFF : 0x595C64), p.disc(50, 50, 43, 43, g0);
        switch (which) {
            case 1: p.disc(36, 40, 15, 15, c(0xE9BA3C)), p.disc(36, 40, 7, 7, g0), p.line(45, 49, 72, 74, 8, c(0xE9BA3C)), p.line(62, 65, 70, 57, 7, c(0xE9BA3C)), p.line(70, 73, 78, 65, 7, c(0xE9BA3C)); break;
            case 2: p.line(28, 30, 72, 70, 21, c(0xC99B6A)), p.line(72, 30, 28, 70, 21, c(0xD9AE7E)), p.round(40, 40, 60, 60, 4, c(0xF3E3C4)); for (const int i : {-1, 1}) p.disc(50 + i * 4, 50, 2, 2, ink); break;
            case 3: p.disc(48, 54, 22, 14, ink), p.disc(66, 38, 11, 11, ink), p.shape({{74, 34}, {90, 41}, {74, 44}}, ink), p.shape({{34, 50}, {12, 70}, {42, 66}}, ink), p.disc(69, 36, 2.5, 2.5, c(0xFFFFFF)), p.line(46, 66, 44, 80, 3, ink), p.line(54, 66, 55, 80, 3, ink); break;
            case 4: p.disc(32, 44, 18, 10, c(0xDDE7C8)), p.disc(68, 44, 18, 10, c(0xDDE7C8)), p.disc(50, 56, 11, 21, ink), p.disc(50, 32, 10, 9, ink), p.disc(44, 30, 4, 4, c(0xB3262B)), p.disc(56, 30, 4, 4, c(0xB3262B)); break;
            case 5: p.disc(50, 62, 18, 17, c(0xA3171C)); for (const auto& f : {std::array<double, 4>{37, 54, 31, 30}, {45, 50, 43, 21}, {54, 50, 57, 21}, {62, 54, 69, 29}, {66, 66, 80, 52}}) p.line(f[0], f[1], f[2], f[3], 8.5, c(0xA3171C)); break;
            case 6: p.line(38, 34, 38, 24, 4, c(0xE9BA3C)), p.line(62, 34, 62, 24, 4, c(0xE9BA3C)), p.line(38, 23, 62, 23, 4, c(0xE9BA3C)), p.shape({{33, 34}, {67, 34}, {72, 76}, {28, 76}}, c(0xE9BA3C)), p.disc(50, 56, 11, 15, c(0xFFF3C0)); break;
            case 7: for (int i = 0; i < 12; ++i) { const double a = i * 0.5236; p.shape({{50 + 24 * std::cos(a - 0.2), 50 + 24 * std::sin(a - 0.2)}, {50 + 37 * std::cos(a), 50 + 37 * std::sin(a)}, {50 + 24 * std::cos(a + 0.35), 50 + 24 * std::sin(a + 0.35)}}, c(0xE7EAEE)); } p.disc(50, 50, 28, 28, c(0xC9CED4)), p.disc(50, 50, 7, 7, g0); break;
            case 8: p.disc(50, 43, 25, 23, c(0xF1E9D8)), p.round(37, 55, 63, 78, 8, c(0xF1E9D8)), p.disc(40, 45, 7, 8, g0), p.disc(60, 45, 7, 8, g0), p.shape({{50, 53}, {55, 62}, {45, 62}}, g0); for (const int at : {44, 50, 56}) p.line(at, 67, at, 78, 2.5, g0); break;
            default: p.shape({{24, 70}, {20, 34}, {36, 50}, {50, 26}, {64, 50}, {80, 34}, {76, 70}}, c(0xE9BA3C)), p.round(24, 66, 76, 76, 4, c(0xF6DC8C)); for (const auto& j : {std::pair<double, double>{20, 34}, {50, 26}, {80, 34}}) p.disc(j.first, j.second, 5, 5, c(0xF6DC8C)); break;
        }
    });
}

// ---- (13.132) A CHARACTER'S PICTURE (data/portraits, or the player's own from the folder "portraits"), with the white edge of a photo. It fills the square; a face is near the top.
void draw_picture(HDC to, int left, int top, int side, const std::string& key, bool open = true) {
    const BannerArt& art = portrait(key);
    if (side < 4 || !art.ok()) return;
    const bool close = side < S(56) && art.w == 512 && art.h == 512 && !photo_is_close(key, true);  // ours, very small: only the face
    const int e = std::max(1, side / 22), in = side - 2 * e, cut = close ? 300 : std::min(art.w, art.h), sx = (art.w - cut) / 2, sy = close ? 34 : (art.h - cut) / 5;
    fill_box(to, left, top, left + side, top + side, open ? 0xF4F1E8 : 0x4A4D54);
    if (!open) return fill_box(to, left + e, top + e, left + e + in, top + e + in, 0x1B1C20);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER), bi.bmiHeader.biWidth = art.w, bi.bmiHeader.biHeight = -art.h, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
    const double s = static_cast<double>(in) / cut;
    const int keep = SaveDC(to);
    IntersectClipRect(to, left + e, top + e, left + e + in, top + e + in);
    SetStretchBltMode(to, HALFTONE);
    SetBrushOrgEx(to, 0, 0, nullptr);
    StretchDIBits(to, left + e - static_cast<int>(sx * s), top + e - static_cast<int>(sy * s), static_cast<int>(std::lround(art.w * s)), static_cast<int>(std::lround(art.h * s)), 0, 0, art.w, art.h, art.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
    RestoreDC(to, keep);
}
