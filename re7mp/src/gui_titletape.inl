// (13.185, 1 Jan, the owner: "can you add the full tape customisations", with a picture of a cassette of this window: "this is the kind of tape that should show on the main menu") THE LOBBY'S CASSETTES FOR RE7'S TITLE
// SCREEN. Included by gui_card.inl after card_tick. Each player's real cassette (draw_cassette: finish, label, reels, stickers, medals, star, picture) is painted here, packed into rectangles (title_tape.hpp) and written
// beside the script's files as re7mp_tapes.json; the engine puts its number into re7mp_cards.json, so the script reads the big file only when it changed.
std::vector<uint32_t> cassette_pixels(const CassetteLook& f, int w, int h) {  // painted on black and on white: the difference is what can be seen through
    std::vector<uint32_t> px(static_cast<size_t>(w) * h, 0), on[2];
    for (int k = 0; k < 2; ++k) {
        HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader), bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HBITMAP bmp = dc ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
        if (bmp && bits) {
            HGDIOBJ old = SelectObject(dc, bmp);
            const RECT all{0, 0, w, h};
            FillRect(dc, &all, static_cast<HBRUSH>(GetStockObject(k ? WHITE_BRUSH : BLACK_BRUSH)));
            draw_cassette(dc, 0, 0, w - 4, f);  // (4: its shadow)
            GdiFlush();
            on[k].assign(static_cast<uint32_t*>(bits), static_cast<uint32_t*>(bits) + px.size());
            SelectObject(dc, old);
        }
        if (bmp) DeleteObject(bmp);
        if (dc) DeleteDC(dc);
    }
    if (on[0].empty() || on[1].empty()) return {};
    for (size_t i = 0; i < px.size(); ++i) {
        const int g0 = (on[0][i] >> 8) & 255, g1 = (on[1][i] >> 8) & 255, a = std::clamp(255 - (g1 - g0), 0, 255);
        uint32_t c = static_cast<uint32_t>(a) << 24;
        for (int s = 0; a && s < 24; s += 8) c |= static_cast<uint32_t>(std::min(255, static_cast<int>((on[0][i] >> s) & 255) * 255 / a)) << s;
        px[i] = c;
    }
    return px;
}
// (the owner: "small bit sharper") Painted twice as big, made smaller, and its edges lifted a little: letters and screws stay clear at 200 pixels.
std::vector<uint32_t> crisp_pixels(const CassetteLook& f, int w, int h) {
    constexpr int kBig = 2;
    constexpr double kLift = 0.55;
    const auto big = cassette_pixels(f, w * kBig, h * kBig);
    if (big.empty()) return cassette_pixels(f, w, h);
    std::vector<double> c[4];  // blue, green, red times see-through, see-through
    for (auto& v : c) v.assign(static_cast<size_t>(w) * h, 0);
    for (int y = 0; y < h * kBig; ++y) for (int x = 0; x < w * kBig; ++x) {
        const uint32_t q = big[static_cast<size_t>(y) * w * kBig + x];
        const size_t to = static_cast<size_t>(y / kBig) * w + x / kBig;
        const double a = (q >> 24) / 255.0;
        for (int k = 0; k < 3; ++k) c[k][to] += ((q >> (8 * k)) & 255u) * a / (kBig * kBig);
        c[3][to] += a / (kBig * kBig);
    }
    std::vector<uint32_t> out(static_cast<size_t>(w) * h, 0);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const size_t at = static_cast<size_t>(y) * w + x;
        const double a = c[3][at];
        if (a < 0.03) continue;
        uint32_t o = static_cast<uint32_t>(std::lround(a * 255)) << 24;
        for (int k = 0; k < 3; ++k) {
            double v = c[k][at] / a;
            if (a > 0.99 && x > 0 && y > 0 && x + 1 < w && y + 1 < h) {
                const size_t up = at - w, down = at + w;
                if (c[3][up] > 0.99 && c[3][down] > 0.99 && c[3][at - 1] > 0.99 && c[3][at + 1] > 0.99) v += kLift * (v - (c[k][up] + c[k][down] + c[k][at - 1] + c[k][at + 1]) / 4);
            }
            o |= static_cast<uint32_t>(std::clamp(std::lround(v), 0L, 255L)) << (8 * k);
        }
        out[at] = o;
    }
    return out;
}
std::string title_tapes_text(const std::vector<CassetteLook>& looks, const std::string& id) {
    const int w = title_tape_width(GetSystemMetrics(SM_CYSCREEN)), h = tape_high(w - 4) + 4;
    std::string s = "{\"id\":\"" + id + "\",\"tapes\":[";
    for (size_t i = 0; i < looks.size(); ++i) {
        const auto px = crisp_pixels(looks[i], w, h);
        const PackedPicture p = px.empty() ? PackedPicture{} : pack_picture(px, w, h, kTitleRects / static_cast<int>(std::max<size_t>(2, looks.size())));
        s += std::string(i ? "," : "") + "{\"w\":" + std::to_string(p.w) + ",\"h\":" + std::to_string(p.h) + ",\"n\":" + std::to_string(p.rects) + ",\"d\":\"" + p.data + "\"}";
    }
    return s + "]}\n";
}
bool write_beside(const fs::path& file, const std::string& text) {  // the script never reads half of it
    std::error_code ec;
    fs::path part = file;
    part += L".part";
    { std::ofstream f(part, std::ios::binary | std::ios::trunc); f << text; if (!f.good()) return false; }
    fs::rename(part, file, ec);
    return !ec;
}
void title_tapes_tick(const Status& st) {  // about once a second
    static std::string shown;
    static fs::path where;
    if (!st.running || g_demo || st.lobby_rows.empty() || g.local_on) { shown.clear(); return; }
    std::vector<CassetteLook> looks;
    std::string key;
    for (size_t i = 0; i < st.lobby_rows.size() && i < 4; ++i) {
        CassetteLook f;
        if (static_cast<int>(i) == g_slot_mine) f = my_cassette(g_card.shown().tape), f.t.sticks = g_card.tape.sticks;
        else {
            const ShownCard c = i < g_slot_cards.size() ? g_slot_cards[i] : ShownCard{};
            const ShownProfile p = i < g_slot_profiles.size() ? g_slot_profiles[i] : ShownProfile{};
            const int creator = i < g_slot_creator.size() ? g_slot_creator[i] : 0;
            std::string name = st.lobby_rows[i].substr(0, st.lobby_rows[i].find('\t'));
            f.t = g_other_tapes ? their_tape(c, p, creator) : Tape{};
            f.name = widen(name), f.line = widen(f.t.line), f.rank = creator ? widen(pass_title(creator)) : c.have ? widen(rank_name(c.rank)) : std::wstring();
            f.character = g_other_tapes ? p.character : std::string(), f.worn = c.worn, f.marks = c.seen, f.creator = creator;
        }
        key += narrow(f.name) + "\n" + tape_colours(f.t) + f.t.line + "|" + std::to_string(f.t.finish) + "|" + f.t.pic + "|" + sticks_code(f.t.sticks) + "|" + narrow(f.rank) + "|" + f.character + "|" + std::to_string(f.creator);
        for (const auto& b : f.worn) key += b + (std::find(f.marks.begin(), f.marks.end(), b) != f.marks.end() ? "*" : ",");
        looks.push_back(std::move(f));
    }
    const std::wstring game = get_text(g.gamedir);
    if (game.empty()) return;
    const fs::path file = data_dir_for(fs::path(game)) / L"re7mp_tapes.json";
    std::error_code ec;
    if (key == shown && file == where && fs::exists(file, ec)) return;  // (gone: Stop takes it away, and a Start within the same second was not noticed here: simple tapes for good)
    g.engine.set_title_tapes("soon");
    const std::string id = sha256_hex(reinterpret_cast<const uint8_t*>(key.data()), key.size()).substr(0, 16);
    if (!write_beside(file, title_tapes_text(looks, id))) return;  // (tried again in a second)
    shown = key, where = file;
    g.engine.set_title_tapes(id);
}
// Only for a look at it in the preview (demo_tapes=<folder> in re7mp.ini): four made-up cassettes, other ones each time.
void demo_title_tapes() {
    wchar_t to[MAX_PATH] = L"";
    GetPrivateProfileStringW(L"re7mp", L"demo_tapes", L"", to, MAX_PATH, ini_path().c_str());
    if (!to[0]) return;
    std::mt19937 dice(std::random_device{}());
    const auto pick = [&](size_t n) { return static_cast<size_t>(dice() % n); };
    std::vector<CassetteLook> looks;
    for (const wchar_t* name : {L"TwinA", L"TwinB", L"Friend 3", L"Friend 4"}) {
        CassetteLook f;
        f.name = name, f.t.body = kSwatches[0][pick(6)], f.t.label = kSwatches[1][pick(6)], f.t.stripe = kSwatches[2][pick(6)], f.t.reel = kSwatches[3][pick(6)];
        f.t.finish = static_cast<int>(pick(finishes().size()));
        static const char* const lines[] = {"Welcome to the family", "Do not rewind", "Be kind", "", "Property of Lucas"};
        f.t.line = lines[pick(5)], f.line = widen(f.t.line), f.rank = widen(rank_name(static_cast<int>(pick(kRanks))));
        f.character = character_choices()[1 + pick(character_choices().size() - 1)].key;
        for (size_t n = pick(4); n > 0; --n) f.t.sticks.push_back(clean_stick(static_cast<int>(1 + pick(stickers().size() - 1)), 80 + static_cast<int>(pick(840)), 120 + static_cast<int>(pick(760)), static_cast<int>(pick(60)) - 30));
        for (size_t n = pick(4); n > 0; --n) { const Badge& b = badges()[pick(badges().size())]; if (!b.later && std::find(f.worn.begin(), f.worn.end(), b.key) == f.worn.end()) f.worn.push_back(b.key); }
        if (f.worn.size() < kWornMax && pick(2) == 0) f.worn.push_back(steam_key(static_cast<int>(1 + pick(56) + (pick(2) ? 100 : 0))));  // (13.187)
        if (pick(4) == 0) f.creator = kPassCreator;
        looks.push_back(std::move(f));
    }
    write_beside(fs::path(to) / L"re7mp_tapes.json", title_tapes_text(looks, std::to_string(dice())));
}
