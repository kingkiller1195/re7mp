// (13.131, docs/BADGES.md) WHAT POINTS UNLOCK, drawn: the characters' pictures. (The cassette, its finishes and the stickers: gui_tape.inl, 13.147.) Included by gui_card.inl.

// The simple shapes in a square of 100 x 100 units, for the creator's star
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
