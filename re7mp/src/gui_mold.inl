// (13.143) THE DARK LOOK of three places: Play, the rank card (all its tabs) and a player's profile. Included by gui_look.inl. The owner: "to not look so cartoonish", "gritty and detailed", then on the pictures
// shown: the third one "without as much rust and go for more mold look", the mold "reduce slightly as its a bit overdesigned", "I like the mold on rank".
// The surfaces (paint, plates, scratches, mold) are ready-made pictures: tools/mold, data/mold, resources 310 and up. Behind everything lies Steam's own picture of the game from the player's PC (banner_art).
// The other pages keep the evidence tapes until these three are liked.
constexpr uint32_t kMoldInk = 0xE8796E, kMoldSoft = 0xBDB7AB, kGold = 0xE9BA3C;  // light red for words, grey for notes, a creator's gold
uint32_t title_ink(int kind) { return kind == kPassTester ? 0xC9D3DC : kGold; }  // (13.152) a tester's silver
enum MoldPic { kPicWindow = 310, kPicStart, kPicPlate, kPicCard, kPicRed, kPicBrush, kPicBlob, kPicRank0, kPicFrost = 322, kPicGold, kPicGoldBrush, kPicRime };  // kPicRank0 .. + 4; the last four: Resident Evil 8

struct Layer {  // a picture in screen pixels: 0xAARRGGBB, the colours already multiplied by A
    int w = 0, h = 0;
    std::vector<uint32_t> px;
    uint32_t at(int x, int y) const { return px[static_cast<size_t>(y) * w + x]; }
};
// Part (0, top, art.w, th) of a surface at the size w x h: each pixel is the middle of what lies under it (never less than one pixel of the surface, so enlarging is soft).
Layer scaled(const BannerArt& a, int top, int th, int w, int h) {
    Layer out;
    if (!a.ok() || w <= 0 || h <= 0) return out;
    out.w = w, out.h = h, out.px.resize(static_cast<size_t>(w) * h);
    struct Span { int from; std::vector<double> part; };
    const auto spans = [](int n, int size) {
        std::vector<Span> v(static_cast<size_t>(n));
        const double step = static_cast<double>(size) / n, wide = std::max(1.0, step);
        for (int i = 0; i < n; ++i) {
            const double l = std::max(0.0, (i + 0.5) * step - wide / 2), r = std::min<double>(size, (i + 0.5) * step + wide / 2);
            v[i].from = std::min(size - 1, static_cast<int>(l));
            for (int k = v[i].from; k < size && k < r; ++k) v[i].part.push_back((std::min(r, k + 1.0) - std::max<double>(l, k)) / (r - l));
        }
        return v;
    };
    const auto sx = spans(w, a.w), sy = spans(h, th);
    std::vector<float> rows(static_cast<size_t>(w) * th * 4);
    for (int y = 0; y < th; ++y) for (int x = 0; x < w; ++x) {
        double c[4] = {};
        for (size_t k = 0; k < sx[x].part.size(); ++k) { const uint32_t p = a.px[static_cast<size_t>(top + y) * a.w + sx[x].from + k]; for (int n = 0; n < 4; ++n) c[n] += sx[x].part[k] * ((p >> (8 * n)) & 255); }
        for (int n = 0; n < 4; ++n) rows[(static_cast<size_t>(y) * w + x) * 4 + n] = static_cast<float>(c[n]);
    }
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        double c[4] = {};
        for (size_t k = 0; k < sy[y].part.size(); ++k) for (int n = 0; n < 4; ++n) c[n] += sy[y].part[k] * rows[(static_cast<size_t>(sy[y].from + static_cast<int>(k)) * w + x) * 4 + n];
        uint32_t p = 0;
        for (int n = 0; n < 4; ++n) p |= static_cast<uint32_t>(std::clamp(std::lround(c[n]), 0L, 255L)) << (8 * n);
        out.px[static_cast<size_t>(y) * w + x] = p;
    }
    return out;
}
const Layer& surface(int id, int w, int h, int row = 0, int rows = 1) {  // one of the ready-made pictures (one of its rows) at this size, kept
    static std::map<int, BannerArt> art;
    static std::map<std::tuple<int, int, int, int>, Layer> made;
    auto it = art.find(id);
    if (it == art.end()) {
        const std::string png = load_resource(id);
        it = art.emplace(id, png.empty() ? BannerArt{} : load_banner_art(png.data(), png.size(), true)).first;
    }
    if (made.size() > 60) made.clear();  // (another scaling of the screen)
    const auto key = std::make_tuple(id, row, w, h);
    const auto old = made.find(key);
    return old != made.end() ? old->second : made[key] = scaled(it->second, it->second.h / rows * row, it->second.h / rows, w, h);
}
uint32_t over(uint32_t low, uint32_t top, int part = 256) {  // part of 256: how much of `top`
    const uint32_t a = 255 - ((top >> 24) * static_cast<uint32_t>(part) >> 8);
    uint32_t out = 0;
    for (int s = 0; s < 24; s += 8) out |= std::min(255u, (((top >> s) & 255u) * static_cast<uint32_t>(part) >> 8) + (((low >> s) & 255u) * a + 127) / 255) << s;
    return out;
}
// From a surface that is bigger (or smaller) than the place: the left part from its left edge, the right part from its right edge; they fade into each other in the middle. `both`: top and bottom too.
Layer from_edges(const Layer& s, int w, int h, bool both) {
    Layer out;
    if (s.w == 0) return out;
    out.w = w, out.h = h, out.px.resize(static_cast<size_t>(w) * h);
    const auto split = [both](int i, int n, int size, int& a, int& b) {  // the two places, and how much of 256 comes from b
        const int half = size / 2;
        const auto fold = [&](int v) { const int q = std::max(1, half / 2); v %= 2 * q; return v < q ? v : 2 * q - v; };  // wider than the surface: its inner part, there and back again ...
        b = size - n + i;
        a = i < half ? i : both ? half : half - 1 - fold(i - half);  // ... but nothing is doubled in the middle of a window or a photo
        if (b < half) b = both ? half : half + fold(half - b);
        a = std::clamp(a, 0, size - 1), b = std::clamp(b, 0, size - 1);
        const int band = std::max(1, std::min(n, size) / 8);
        return std::clamp((2 * i - n) * 128 / band + 128, 0, 256);
    };
    std::vector<std::array<int, 3>> xs(static_cast<size_t>(w));
    for (int x = 0; x < w; ++x) xs[x][2] = split(x, w, s.w, xs[x][0], xs[x][1]);
    const auto mix = [](uint32_t p, uint32_t q, int t) {
        if (t <= 0) return p;
        if (t >= 256) return q;
        uint32_t o = 0;
        for (int k = 0; k < 32; k += 8) o |= (((p >> k) & 255u) * static_cast<uint32_t>(256 - t) + ((q >> k) & 255u) * static_cast<uint32_t>(t)) / 256 << k;
        return o;
    };
    for (int y = 0; y < h; ++y) {
        int ya = std::min(y, s.h - 1), yb = ya, t = 0;
        if (both) t = split(y, h, s.h, ya, yb);
        for (int x = 0; x < w; ++x) {
            const auto& c = xs[x];
            const auto line = [&](int row) { return c[2] <= 0 ? s.at(c[0], row) : c[2] >= 256 ? s.at(c[1], row) : mix(s.at(c[0], row), s.at(c[1], row), c[2]); };
            out.px[static_cast<size_t>(y) * w + x] = t <= 0 ? line(ya) : t >= 256 ? line(yb) : mix(line(ya), line(yb), t);
        }
    }
    return out;
}
double px_per_unit() { return S(1000) / 1000.0; }
int units(double v) { return std::max(1, static_cast<int>(std::lround(v * px_per_unit()))); }
void lay(HDC dc, int x, int y, const Layer& l, int part = 256, double light = 1.0) {  // light: brighter or darker than it is
    if (l.w == 0) return;
    Pixels p(dc, x, y, l.w, l.h);
    if (!p.px) return;
    for (size_t i = 0; i < l.px.size(); ++i) {
        uint32_t c = l.px[i];
        if (!(c >> 24)) continue;
        if (light != 1.0) { uint32_t o = c & 0xFF000000u; for (int s = 0; s < 24; s += 8) o |= std::min<uint32_t>(c >> 24, static_cast<uint32_t>(((c >> s) & 255u) * light)) << s; c = o; }
        p.px[i] = over(p.px[i], c, part);
    }
}
void lay_plate(HDC dc, int x, int y, int w, int h, int which, double light = 1.0, int part = 256) {  // a grey plate of worn paint
    const bool tall = h > S(50);
    lay(dc, x, y, from_edges(surface(tall ? kPicCard : kPicPlate, units(tall ? 300 : 1100), h, which % 3, 3), w, h, false), part, light);
}
void lay_red(HDC dc, int x, int y, int w, int h) {  // a strip of the red paint, from the part without mold
    const Layer& s = surface(kPicStart, units(1400), units(54));
    if (s.w == 0 || w <= 0 || h <= 0) return;
    Layer l;
    l.w = w, l.h = h;
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) l.px.push_back(s.at(units(420) + i % units(540), units(8) + j % units(38)));
    lay(dc, x, y, l, 256, 1.35);
}
void lay_shade(HDC dc, int x, int y, int w, int h, uint32_t c, int part) {  // a dark glass
    Layer l;
    l.w = w, l.h = h, l.px.assign(static_cast<size_t>(std::max(0, w)) * std::max(0, h), 0xFF000000u | c);
    if (w > 0 && h > 0) lay(dc, x, y, l, part);
}

// ---- what lies behind a whole page
void paint_mold_backdrop(uint32_t* px, int w, int h) {
    struct Kept { std::vector<uint32_t> px; int w = 0, h = 0; };  // the same on every page of a game
    static Kept both[2];
    const bool cold = winter();
    std::vector<uint32_t>& kept = both[cold].px;
    int &kw = both[cold].w, &kh = both[cold].h;
    if (g_sizing && kw > 0 && (kw != w || kh != h)) {  // the window's edge is being pulled: the last one, stretched (a sharp one took 0.25 s for each step); WM_EXITSIZEMOVE makes a new one
        g_bd_rough = true;
        std::vector<int> from(static_cast<size_t>(w));
        for (int x = 0; x < w; ++x) from[x] = static_cast<int>(static_cast<int64_t>(x) * kw / w);
        for (int y = 0; y < h; ++y) { const uint32_t* row = &kept[static_cast<size_t>(static_cast<int64_t>(y) * kh / h) * kw]; for (int x = 0; x < w; ++x) px[static_cast<size_t>(y) * w + x] = row[from[x]]; }
        return;
    }
    if (kw != w || kh != h) {
        kw = w, kh = h, kept.assign(static_cast<size_t>(w) * h, cold ? 0x090D10 : 0x0E0D0C);
        const BannerArt& art = banner_art(cold ? ui_theme::Game::Re8 : ui_theme::Game::Re7);
        std::vector<int> scrim(static_cast<size_t>(w));  // darker under the menu, a little lighter in the middle
        for (int x = 0; x < w; ++x) {
            const double u = static_cast<double>(x) / w;
            if (cold) scrim[x] = static_cast<int>(256 * (u < 0.22 ? 0.10 + 0.16 * u / 0.22 : u < 0.55 ? 0.26 + 0.34 * (u - 0.22) / 0.33 : 0.60 + 0.18 * (u - 0.55) / 0.45));  // (13.145: how much of the picture is left)
            else scrim[x] = static_cast<int>(256 * (u < 0.22 ? 0.90 - 0.18 * u / 0.22 : u < 0.6 ? 0.72 - 0.14 * (u - 0.22) / 0.38 : 0.58 + 0.07 * (u - 0.6) / 0.4));
        }
        if (art.ok()) {
            const double k = std::max(h * (cold ? 1.047 : 1.03) / art.h, static_cast<double>(w) / art.w), left = std::clamp((cold ? 0.495 : 0.549) * art.w - w / k / 2, 0.0, std::max(0.0, art.w - w / k)), top = cold ? std::min(5.0, std::max(0.0, art.h - h / k)) : std::max(0.0, (art.h - h / k) / 2);  // (the wolf's eye beside the title)
            for (int y = 0; y < h; ++y) {
                const double fy = std::min(art.h - 1.001, top + y / k);
                const double v = static_cast<double>(y) / h;
                const int light = static_cast<int>(256 * (v < 0.14 ? 1.0 : v < 0.34 ? 1.0 - 0.40 * (v - 0.14) / 0.20 : v < 0.7 ? 0.60 - 0.32 * (v - 0.34) / 0.36 : 0.28 - 0.08 * (v - 0.7) / 0.3));  // Resident Evil 8: darker where the words stand
                const int y0 = static_cast<int>(fy), wy = static_cast<int>((fy - y0) * 256);
                for (int x = 0; x < w; ++x) {
                    const double fx = std::min(art.w - 1.001, left + x / k);
                    const int x0 = static_cast<int>(fx), wx = static_cast<int>((fx - x0) * 256);
                    const uint32_t *a = &art.px[static_cast<size_t>(y0) * art.w + x0], *b = a + art.w;
                    int c[3];
                    for (int n = 0; n < 3; ++n) { const int s = 8 * n; c[n] = ((static_cast<int>((a[0] >> s) & 255) * (256 - wx) + static_cast<int>((a[1] >> s) & 255) * wx) * (256 - wy) + (static_cast<int>((b[0] >> s) & 255) * (256 - wx) + static_cast<int>((b[1] >> s) & 255) * wx) * wy) >> 16; }
                    if (cold) {  // its own colours, a little stronger (the eye is the only warm thing in it)
                        const int part = scrim[x] * light >> 8, tint[3] = {12, 9, 5};
                        uint32_t p = 0;
                        for (int n = 0; n < 3; ++n) p |= static_cast<uint32_t>((std::clamp((c[n] * 225 >> 8) - 6, 0, 255) * part + tint[n] * (256 - part)) >> 8) << (8 * n);
                        kept[static_cast<size_t>(y) * w + x] = p;
                        continue;
                    }
                    const int grey = (c[0] * 18 + c[1] * 183 + c[2] * 55) >> 8;
                    uint32_t out = 0;
                    for (int n = 0; n < 3; ++n) out |= static_cast<uint32_t>(((grey * 184 + c[n] * 72) * 110 >> 16) * (256 - scrim[x]) + 6 * scrim[x]) / 256 << (8 * n);
                    kept[static_cast<size_t>(y) * w + x] = out;
                }
            }
        }
        const Layer edge = from_edges(surface(cold ? kPicFrost : kPicWindow, units(1000), units(680)), w, h, true);
        for (size_t i = 0; i < edge.px.size(); ++i) if (edge.px[i] >> 24) kept[i] = over(kept[i], edge.px[i]);
    }
    std::copy(kept.begin(), kept.end(), px);
}

// ---- A PLAYER: the photo, the mold of the rank over its edges, and a band in the colour of the own cassette
struct Face { double x = 0, y = 0, rx = 1, ry = 1; };
const Layer& player_photo(const std::string& key, int w, int h, int rank, int fade_from) {  // fade_from: percent of the height where it begins to get dark for the words
    static std::map<std::string, Layer> made;
    if (made.size() > 40) made.clear();
    const std::string id = key + "/" + std::to_string(w) + "/" + std::to_string(h) + "/" + std::to_string(rank) + "/" + std::to_string(fade_from);
    if (const auto it = made.find(id); it != made.end()) return it->second;
    const BannerArt& art = portrait(key);
    Layer out;
    out.w = w, out.h = h, out.px.assign(static_cast<size_t>(w) * h, 0xFF15120Fu);
    Face face{w / 2.0, h * 0.35, w * 0.25, h * 0.28};
    if (art.ok()) {
        const bool ours = art.w == 512 && art.h == 512, close = photo_is_close(key, ours);
        const double part = ours && !close ? 0.83 : 1.0, shape = static_cast<double>(w) / h;
        const double head = close ? 1.0 : 0.62;  // (13.148) how much of the photo's height her or his head needs: the infected Zoe was taken much closer than the others, and a wide place showed only her chin (seen by the owner)
        const bool wide = ours && shape > (close ? 1.05 : 1.6);  // two places in the lobby, my card: filling it would leave only a forehead over the name. All of the head at the right, fading out behind the words
        const int full = w;
        if (wide) w = std::min(w, static_cast<int>(h / head));
        double cw = wide ? head * art.h * w / h : art.w * part, ch = wide ? head * art.h : cw / shape;
        if (!wide && ch > art.h * part) ch = art.h * part, cw = ch * shape;
        const double left = (art.w - cw) / 2, top = close ? 0.0 : ours ? 0.055 * art.h : (art.h - ch) * photo_cut(key, ours), k = cw / w;
        BannerArt cut;  // the part that is shown
        cut.w = std::max(1, static_cast<int>(cw)), cut.h = std::max(1, static_cast<int>(ch));
        for (int y = 0; y < cut.h; ++y) for (int x = 0; x < cut.w; ++x) cut.px.push_back(0xFF000000u | art.px[static_cast<size_t>(std::clamp(static_cast<int>(top) + y, 0, art.h - 1)) * art.w + std::clamp(static_cast<int>(left) + x, 0, art.w - 1)]);
        out = scaled(cut, 0, cut.h, w, h);
        if (wide) {
            Layer all;
            all.w = full, all.h = h, all.px.assign(static_cast<size_t>(full) * h, 0xFF000000u);
            for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
                double in = full > w ? std::clamp(x / (w * (shape > 1.6 ? 0.42 : 0.2)), 0.0, 1.0) : 1.0;
                if (full > w && shape <= 1.6) in = std::min(in, std::clamp((w - 1 - x) / (w * 0.2), 0.0, 1.0));  // (13.148) a close photo in the middle of a place that is hardly wider
                const uint32_t p = out.at(x, y);
                uint32_t c = 0xFF000000u;
                for (int s = 0; s < 24; s += 8) c |= static_cast<uint32_t>(((p >> s) & 255u) * in * in * (3 - 2 * in)) << s;
                all.px[static_cast<size_t>(y) * full + (shape > 1.6 ? full - w : (full - w) / 2) + x] = c;
            }
            out = std::move(all);
        }
        if (ours) face = {((close ? 0.46 : 0.49) * art.w - left) / k, ((close ? 0.52 : 0.31) * art.h - top) / k, (close ? 0.27 : 0.17) * art.w / k, (close ? 0.36 : 0.22) * art.h / k};
        if (wide) face.x += shape > 1.6 ? full - w : (full - w) / 2, w = full;
    }
    // (13.146) A photo that is larger than the surface takes it enlarged: its middle row and column were repeated to fill the rest, which drew faint lines over a large photo (seen by the owner)
    const double big = std::max({1.0, static_cast<double>(w) / units(240), static_cast<double>(h) / units(330)});
    const Layer mold = from_edges(surface(kPicRank0 + std::clamp(rank, 0, 4), static_cast<int>(std::ceil(units(240) * big)), static_cast<int>(std::ceil(units(330) * big))), w, h, true);
    for (int y = 0; y < h; ++y) {
        const double down = std::clamp((100.0 * y / h - fade_from) / std::max(1, 90 - fade_from), 0.0, 1.0);
        for (int x = 0; x < w; ++x) {
            uint32_t& p = out.px[static_cast<size_t>(y) * w + x];
            const double r = (p >> 16) & 255, gr = (p >> 8) & 255, b = p & 255, grey = 0.21 * r + 0.72 * gr + 0.07 * b;
            uint32_t c = 0;
            for (const double v : {r, gr, b}) c = c << 8 | static_cast<uint32_t>(std::clamp((((grey * 0.42 + v * 0.58) * 0.86 - 127.5) * 1.12 + 127.5) * (1 - 0.93 * down) + 4 * down, 0.0, 255.0));
            if (!mold.px.empty()) {  // never over the face
                const double d = std::hypot((x - face.x) / face.rx, (y - face.y) / face.ry);
                c = over(c, mold.at(x, y), static_cast<int>(256 * std::clamp((d - 0.8) / 0.5, 0.0, 1.0)));
            }
            p = 0xFF000000u | c;
        }
    }
    return made[id] = std::move(out);
}
std::string photo_key(const Tape& t, const std::string& character) {  // the picture chosen for the card, else the character that is played
    if (!t.pic.empty()) return t.pic;
    return !character.empty() && character != "auto" && picture_at(character) >= 0 ? character : "ethan";
}
void draw_finish_strip(HDC dc, int x, int y, int w, int h, const Tape& t);
void draw_sticker(HDC dc, double cx, double cy, int size, int id, int turn, bool open);
void draw_band(HDC dc, int x, int y, int w, int h, const Tape& t) {  // the cassette's colour; with a finish (13.131) its plastic
    fill_box(dc, x, y, x + w, y + h, t.stripe);
    if (t.finish) draw_finish_strip(dc, x, y, w, h, t);
}
void draw_slot_mold(HDC dc, int w, int h, const TapeLook& f, int rank, const std::string& character) {  // a place in the lobby
    if (f.empty) {
        lay_shade(dc, 0, 0, w, h, 0x050404, 130);
        for (const RECT& r : {RECT{0, 0, w, 1}, RECT{0, h - 1, w, h}, RECT{0, 0, 1, h}, RECT{w - 1, 0, w, h}}) lay_shade(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, 0xFFFFFF, 24);
        const int cy = h / 2 - S(4);
        put_ink(dc, g_mf.name, kMoldSoft, f.name, RECT{S(4), cy - S(22), w - S(4), cy + S(2)}, DT_CENTER | DT_VCENTER, S(1));
        put_ink(dc, g_mf.tiny, 0x9C968B, f.state, RECT{S(4), cy + S(4), w - S(4), cy + S(22)}, DT_CENTER | DT_VCENTER);
        return;
    }
    const int band = S(f.t.finish ? 7 : 4), foot = h - band;
    lay(dc, 0, 0, player_photo(photo_key(f.t, character), w, h, rank, 35));
    draw_band(dc, 0, foot, w, band, f.t);
    const bool gold = !f.title.empty();
    int y = foot - S(gold ? 58 : 44), left = S(11);
    if (f.creator) draw_star(dc, left, y + S(2), S(18), kSeeThrough, f.creator == kPassTester), left += S(23);
    put_ink(dc, g_mf.name, 0xF1ECE2, f.name, RECT{left, y, w - S(8), y + S(22)}, DT_LEFT | DT_VCENTER, 1);
    int medals = w - S(5);
    if (!f.kick) for (auto it = f.worn.rbegin(); it != f.worn.rend(); ++it) medals -= S(28), draw_medal(dc, medals, foot - S(31), S(27), badge_at(*it), true, kSeeThrough, std::find(f.marks.begin(), f.marks.end(), *it) != f.marks.end());
    else medals = w - S(74);
    std::wstring state = f.state;  // "Host  /  One of the family": without the rank where there is no room for both
    if (const size_t cut = state.find(L"  /  "); cut != std::wstring::npos && S(13) + text_wide(dc, g_mf.tiny, state) > medals) state.resize(cut);
    put_ink(dc, g_mf.tiny, 0xCBC4B6, state, RECT{S(11), y + S(21), medals - S(2), y + S(38)});
    if (gold) put_ink(dc, g_mf.bold, title_ink(f.creator), f.title, RECT{S(11), y + S(36), medals - S(2), y + S(53)});
    if (!f.hours.empty()) lay_shade(dc, 0, 0, S(12) + text_wide(dc, g_mf.tiny, f.hours), S(25), 0x050404, 150), put_ink(dc, g_mf.tiny, 0xD8D2C6, f.hours, RECT{S(8), S(5), w - S(8), S(22)});  // (13.88) the hours on RE7
    if (!f.t.sticks.empty()) draw_sticker(dc, w - S(25), S(23), S(38), f.t.sticks[0].id, 8, true);  // (13.147) the first of the cassette's
}

// ---- the menu, the buttons, the title bar
void focus_ring(HDC dc, const DRAWITEMSTRUCT* d, int in, int w, int h) {
    if (!(d->itemState & ODS_FOCUS) || (d->itemState & ODS_NOFOCUSRECT)) return;
    RECT fr{in, in, w - in, h - in};
    DrawFocusRect(dc, &fr);
}
void draw_nav_mold(HDC dc, const DRAWITEMSTRUCT* d, int w, int h, const wchar_t* text, bool here, bool small_one) {
    const bool hot = g_hot == d->hwndItem;
    if (here) lay(dc, 0, 0, surface(winter() ? kPicGoldBrush : kPicBrush, units(186), h));
    if (small_one) put_ink(dc, g.font, hot ? 0xFFFFFF : 0xE6DDCB, text, RECT{S(16), 0, w - S(4), h});
    else put_ink(dc, here ? g_mf.nav_on : g_mf.nav, here || hot ? 0xFFFFFF : kMoldSoft, text, RECT{S(14), 0, w - S(4), h}, DT_LEFT | DT_VCENTER, S(1));
    focus_ring(dc, d, 1, w, h);
}
void draw_button_mold(HDC dc, const DRAWITEMSTRUCT* d, int w, int h, const wchar_t* text, bool chosen = false) {  // chosen: the shown tab
    const bool off = (d->itemState & ODS_DISABLED) != 0, down = (d->itemState & ODS_SELECTED) != 0, hot = g_hot == d->hwndItem && !off;
    if (d->CtlID == IDC_RE8_START && !off) {  // (13.145) gold, with a trace of snow on its upper edge
        lay(dc, 0, 0, from_edges(surface(kPicGold, units(1000), h), w, h, false), 256, down ? 0.75 : hot ? 1.25 : 1.0);
        lay(dc, 0, 0, from_edges(surface(kPicRime, units(1000), units(12)), w, units(12), false));
        put_ink(dc, g_mf.name, 0xFFF3D2, text, RECT{S(6), down ? S(1) : 0, w - S(6), h}, DT_CENTER | DT_VCENTER, S(1) + 1);
        focus_ring(dc, d, S(4), w, h);
        return;
    }
    if (chosen) lay(dc, 0, 0, from_edges(surface(kPicRed, units(130), h), w, h, false));
    else lay_plate(dc, 0, 0, w, h, static_cast<int>(d->CtlID), down ? 0.7 : hot ? 1.9 : 1.0, off ? 130 : 256);
    put_ink(dc, g.font, off ? 0x8E887D : 0xEDE8DE, text, RECT{S(6), down ? S(1) : 0, w - S(6), h}, DT_CENTER | DT_VCENTER);
    focus_ring(dc, d, S(3), w, h);
}
std::wstring start_words();
void draw_start_mold(HDC dc, const DRAWITEMSTRUCT* d, int w, int h) {
    const bool off = (d->itemState & ODS_DISABLED) != 0, down = (d->itemState & ODS_SELECTED) != 0, hot = g_hot == d->hwndItem && !off;
    const bool stops = g.ui_running && !g_lobby_first;  // (13.155)
    if (off || stops) lay_plate(dc, 0, 0, w, h, 1, down ? 0.8 : hot ? 2.0 : 1.4);  // while it runs the button stops the session: no red paint, red words
    else lay(dc, 0, 0, from_edges(surface(kPicStart, units(1400), h), w, h, false), 256, down ? 0.75 : hot ? 1.25 : 1.0);
    std::wstring t = start_words();
    CharUpperBuffW(t.data(), static_cast<DWORD>(t.size()));
    put_ink(dc, g_mf.start, off ? 0x8E887D : stops ? kMoldInk : 0xFFFFFF, t, RECT{0, down ? S(1) : 0, w, h}, DT_CENTER | DT_VCENTER, S(3));
    focus_ring(dc, d, S(4), w, h);
}
void draw_switch_mold(HDC dc, int x, int y, int w, int h, bool on, bool usable) {  // an outline, the knob bright and at the right when it is on
    const int part = usable ? (on ? 190 : 90) : 50;
    draw_smooth(dc, x, y, w, h, kSeeThrough, [&](HDC big, int k) {
        fill_round(big, 0, 0, w * k, h * k, h * k, mix_colour(0x0C0B0A, 0xFFFFFF, part));
        const int e = std::max(1, S(1)) * k;
        fill_round(big, e, e, w * k - e, h * k - e, h * k - 2 * e, 0x0C0B0A);
        const int r = (h * k) * 3 / 10, cx = on ? w * k - h * k / 2 : h * k / 2;
        fill_ellipse(big, cx - r, h * k / 2 - r, cx + r, h * k / 2 + r, on && usable && winter() ? 0xE3BC5A : mix_colour(0x0C0B0A, 0xFFFFFF, usable ? (on ? 255 : 110) : 60));
    });
}
void draw_radio_mold(HDC dc, int x, int y, int size, bool on, bool usable) {
    draw_smooth(dc, x, y, size, size, kSeeThrough, [&](HDC big, int k) {
        const int s = size * k, e = std::max(1, S(1)) * k, in = s * 3 / 10;
        fill_ellipse(big, 0, 0, s, s, mix_colour(0x0C0B0A, 0xFFFFFF, usable ? (on ? 230 : 120) : 60));
        fill_ellipse(big, e, e, s - e, s - e, 0x0C0B0A);
        if (on) fill_ellipse(big, in, in, s - in, s - in, mix_colour(0x0C0B0A, 0xFFFFFF, usable ? 255 : 110));
    });
}

// ---- THE RANK CARD
std::wstring clock_words(double seconds) {
    if (seconds <= 0) return L"not yet";
    const int s = static_cast<int>(seconds);
    wchar_t b[32];
    swprintf_s(b, L"%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    return b;
}
void draw_rank_bar(HDC dc, int x, int y, int w, int points, int rank) {
    const bool top = rank + 1 >= kRanks;
    const int h = S(8), low = rank_from(rank), high = top ? points : rank_from(rank + 1), in = (w - 2) * (top ? 1 : std::clamp(points - low, 0, high - low)) / (top ? 1 : std::max(1, high - low));
    fill_box(dc, x, y, x + w, y + h, 0x3A3633), fill_box(dc, x + 1, y + 1, x + w - 1, y + h - 1, 0x080707);
    if (in > 0) lay_red(dc, x + 1, y + 1, in, h - 2);
}
std::wstring points_words(int points, int rank) { return std::to_wstring(points) + (rank + 1 >= kRanks ? L" points, the highest rank" : (points == 1 ? L" point  /  next: " : L" points  /  next: ") + widen(rank_name(rank + 1)) + L", " + std::to_wstring(rank_from(rank + 1))); }
void draw_badge_mold(HDC dc, int x, int y, int size, int i, bool have, bool witnessed) {  // not earned: grey, with a little mold on it
    draw_medal(dc, x, y, size, i, have, kSeeThrough, witnessed);
    if (!have) lay(dc, x - size / 14, y - size / 14, surface(kPicBlob, size + size / 7, size + size / 7, i % 4, 4));
}
