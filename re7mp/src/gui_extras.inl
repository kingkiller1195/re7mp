// (13.131, docs/BADGES.md) WHAT POINTS UNLOCK, drawn: the finishes of a cassette, the stickers, and the figure of the chosen character. Included by gui_card.inl. No pictures of the games are in here: everything
// is plain shapes; only the player's own picture of a character (the folder "portraits") takes the figure's place, on their own screen.

// The plastic's colour under a finish (the names beside the reels and the glass are matched to it)
uint32_t finish_base(int finish, uint32_t body, uint32_t behind) {
    return finish == 2 ? mix_colour(body, behind, 130) : finish == 4 ? mix_colour(0x6E4526, body, 40) : finish == 6 ? 0xCB9C36 : body;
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
        default: break;
    }
    RestoreDC(big, keep);
}

// The simple shapes in a square of 100 x 100 units, for the stickers and the figures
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

// ---- THE FIGURE: head and shoulders of a character, cut out of white paper
enum FigureHair { kBald, kShort, kLong, kCap, kHood, kHelmet, kBeret, kMolded };
enum FigureMore : unsigned { kGlasses = 1, kBeard = 2, kGasMask = 4, kVest = 8, kBig = 16, kBladeArm = 32, kDirt = 64, kAsk = 128 };
struct Figure { const char* key; int hair; uint32_t hair_c, skin, clothes; unsigned more; };
const Figure& figure_of(const std::string& key) {
    static const Figure all[] = {
        {"auto", kBald, 0, 0x7C828C, 0x565B64, kAsk},
        {"ethan", kShort, 0x6B5138, 0xE3B998, 0xB9A888, 0}, {"mia", kLong, 0x2A201B, 0xE6C0A4, 0x4C5A52, 0}, {"clancy", kCap, 0x2D3A4A, 0xD9AE8C, 0x5B6B3A, kBeard}, {"pete", kShort, 0x8A6A44, 0xE3B998, 0x3F5F87, kGlasses},
        {"andre", kShort, 0x2B211C, 0xD2A27E, 0x7C3B32, kBeard}, {"chris", kShort, 0x3A2B20, 0xD9AE8C, 0x2E3B34, kVest}, {"zoe", kShort, 0x2E211B, 0xE0B596, 0x8C8B7E, 0}, {"joe", kShort, 0xB9B5AB, 0xCF9F7C, 0x5C4A35, kBeard},
        {"jack", kBald, 0xA9A59B, 0xD8AA88, 0xC2A24E, kGlasses | kBeard}, {"marguerite", kLong, 0x3B332E, 0xD9B79E, 0x8A5A5F, 0}, {"zoe_infected", kLong, 0xD9DBD5, 0xC6C9C0, 0x8E938A, kDirt}, {"eveline", kLong, 0xC9C7C0, 0xD5BFAE, 0x5A5566, kGlasses},
        {"lucas", kHood, 0x6E6A58, 0xDDB496, 0x6E6A58, 0}, {"alan", kShort, 0x4B3A2B, 0xE3B998, 0x35404C, kVest}, {"deputy", kCap, 0x4A3F2C, 0xDDB08E, 0xA58D5A, 0}, {"jack_saw", kBald, 0xA9A59B, 0xC79A7C, 0x9A7A38, kGlasses | kBeard | kDirt},
        {"beret", kBeret, 0xA3242A, 0xD9AE8C, 0x3C4336, 0}, {"worker", kHelmet, 0xE0B02E, 0x3A3D42, 0x59636E, kGasMask}, {"crew", kShort, 0x3A2B20, 0xDDB08E, 0xD9742B, 0}, {"crew_dirty", kShort, 0x2B211C, 0xB98F70, 0x8E5226, kDirt},
        {"soldier", kHelmet, 0x23272C, 0x2B2F35, 0x2F353C, kGasMask | kVest}, {"molded", kMolded, 0, 0x14160F, 0x1D2018, 0}, {"molded_blade", kMolded, 0, 0x14160F, 0x1D2018, kBladeArm}, {"molded_fat", kMolded, 0, 0x191B12, 0x23261B, kBig}};
    for (const auto& f : all) if (key == f.key) return f;
    return all[0];
}
void draw_figure(HDC big, int left, int top, int side, const std::string& key) {
    if (side < 4) return;
    const BannerArt* art = key == "auto" ? nullptr : &portrait(key);
    if (art && art->ok()) {  // the player's own picture, on a white card
        const int e = std::max(1, side / 20), in = side - 2 * e, cut = std::min(art->w, art->h), sx = (art->w - cut) / 2, sy = (art->h - cut) / 5;
        fill_box(big, left, top, left + side, top + side, 0xFFFFFF);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER), bi.bmiHeader.biWidth = art->w, bi.bmiHeader.biHeight = -art->h, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
        const double s = static_cast<double>(in) / cut;
        const int keep = SaveDC(big);
        IntersectClipRect(big, left + e, top + e, left + e + in, top + e + in);
        SetStretchBltMode(big, HALFTONE);
        StretchDIBits(big, left + e - static_cast<int>(sx * s), top + e - static_cast<int>(sy * s), static_cast<int>(art->w * s), static_cast<int>(art->h * s), 0, 0, art->w, art->h, art->px.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
        RestoreDC(big, keep);
        return;
    }
    const Figure& f = figure_of(key);
    const Pen100 p{big, left, top, side / 100.0};
    for (const bool paper : {true, false}) {  // first all of it a little bigger in white: the paper it is cut from
        const double g0 = paper ? 5 : 0;
        const auto c = [&](uint32_t col) { return paper ? 0xFFFFFFu : col; };
        const double wide = f.more & kBig ? 46 : 36, hx = f.more & kBig ? 20 : 18;
        if (f.hair == kLong) p.round(28 - g0, 14 - g0, 72 + g0, 72 + g0, 40, c(f.hair_c));
        if (f.hair == kHood) p.round(25 - g0, 9 - g0, 75 + g0, 74 + g0, 48, c(f.hair_c));
        if (f.more & kBladeArm) p.shape({{18, 88}, {4, 30}, {16, 22}, {32, 70}}, c(0x2B2E22), g0);
        p.round(50 - wide - g0, 64 - g0, 50 + wide + g0, 112, 34, c(f.clothes));  // shoulders
        p.round(42 - g0, 50, 58 + g0, 72, 8, c(shade(f.skin, -22)));              // neck
        p.disc(50, 38, hx + g0, 23 + g0, c(f.skin));
        if (f.hair == kMolded) for (const auto& q : {std::array<double, 3>{34, 26, 8}, {62, 22, 9}, {67, 44, 7}, {38, 54, 8}, {24, 72, 9}, {76, 72, 10}}) p.disc(q[0], q[1], q[2] + g0, q[2] * 0.8 + g0, c(0x23271B));
        if (f.hair == kCap) p.round(30 - g0, 12 - g0, 70 + g0, 32 + g0, 24, c(f.hair_c)), p.round(27 - g0, 26 - g0, 73 + g0, 32 + g0, 6, c(shade(f.hair_c, -20)));
        if (f.hair == kHelmet) p.round(28 - g0, 9 - g0, 72 + g0, 38 + g0, 38, c(f.hair_c));
        if (f.hair == kBeret) p.shape({{30, 26}, {36, 13}, {62, 11}, {79, 21}, {76, 28}}, c(f.hair_c), std::max(g0, 1.0));
        if (f.hair == kShort) p.round(31 - g0, 12 - g0, 69 + g0, 31 + g0, 26, c(f.hair_c));
        if (paper) continue;
        if (f.hair == kLong) p.round(33, 14, 67, 28, 20, f.hair_c);
        if (f.hair == kShort) p.disc(32, 34, 3, 9, f.hair_c), p.disc(68, 34, 3, 9, f.hair_c);
        if (f.hair == kBald && !(f.more & kAsk)) p.disc(32, 38, 3, 9, f.hair_c), p.disc(68, 38, 3, 9, f.hair_c);
        if (f.more & kBeard) p.round(37, 48, 63, 62, 18, key == "jack" || key == "jack_saw" ? 0x8E8A80 : f.hair_c), p.round(43, 50, 57, 53, 3, shade(f.skin, -50));
        if (f.more & kVest) p.round(30, 74, 70, 112, 10, shade(f.clothes, -20)), p.line(37, 68, 37, 100, 4, shade(f.clothes, 26)), p.line(63, 68, 63, 100, 4, shade(f.clothes, 26));
        else if (f.hair != kMolded) p.shape({{42, 66}, {58, 66}, {50, 78}}, shade(f.skin, -8));
        if (f.more & kAsk) { p.line(43, 32, 50, 26, 5, 0xFFFFFF), p.line(50, 26, 57, 32, 5, 0xFFFFFF), p.line(57, 32, 50, 42, 5, 0xFFFFFF), p.disc(50, 51, 3, 3, 0xFFFFFF); continue; }
        if (f.more & kGasMask) { p.round(35, 34, 65, 60, 18, 0x15171A), p.disc(42, 39, 6, 6, 0x9FB4BD), p.disc(58, 39, 6, 6, 0x9FB4BD), p.disc(50, 55, 8, 8, 0x4B5058), p.disc(50, 55, 4, 4, 0x24272C); continue; }
        if (f.hair == kMolded) { p.round(38, 42, 62, 57, 12, 0x3A0F10); for (int i = 0; i < 5; ++i) p.shape({{39 + i * 4.6, 42}, {43 + i * 4.6, 42}, {41 + i * 4.6, 50}}, 0xD9D3BE); continue; }
        p.disc(42, 38, 2.6, 3, 0x1C1A17), p.disc(58, 38, 2.6, 3, 0x1C1A17);
        if (!(f.more & kBeard)) p.line(45, 51, 55, 51, 2, shade(f.skin, -70));
        if (f.more & kGlasses) for (const int at : {42, 58}) { p.line(at - 6, 34, at + 6, 34, 2, 0x2A2A2A), p.line(at - 6, 43, at + 6, 43, 2, 0x2A2A2A), p.line(at - 6, 34, at - 6, 43, 2, 0x2A2A2A), p.line(at + 6, 34, at + 6, 43, 2, 0x2A2A2A); }
        if (f.more & kDirt) p.disc(60, 48, 5, 3, shade(f.skin, -50)), p.disc(40, 28, 4, 3, shade(f.skin, -44)), p.disc(34, 82, 9, 5, shade(f.clothes, -40)), p.disc(64, 90, 10, 5, shade(f.clothes, -44));
        if (key == "marguerite") p.line(33, 28, 67, 28, 3, 0xC7B08A);
    }
}
