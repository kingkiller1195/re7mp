#pragma once
// (13.185, 1 Jan, the owner, with a picture of a cassette of the launcher: "this is the kind of tape that should show on the main menu") A PICTURE AS COLOURED RECTANGLES: the game's script can not draw pictures, only
// rectangles. The launcher paints each player's real cassette, this packs it, CFG.titlecards draws it on RE7's title screen. No Windows in here: tests/rank_card_tests.hpp.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace re7mp {

struct PackedPicture { int w = 0, h = 0, rects = 0; std::string data; };  // data: 13 letters for each rectangle: x, y, w, h (two letters each), red, green, blue, see-through (4 letters), one letter spare
constexpr int kTitleRects = 48000;  // all cassettes together (the owner: "be wayy sharper"): with two players nearly every pixel is its own
inline int title_tape_width(int screen_high) { return std::clamp(screen_high * 145 / 1000, 184, 320); }  // (the owner: "fit 4 people under the menu title on the left") 1080: 184, 1440: 208, 2160: 313; four stand two by two
inline const char* pack_letters() { return "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_"; }

// px: 0xAARRGGBB, not multiplied by A. Neighbours whose colours are no more than `near` apart become one rectangle of their middle colour.
inline PackedPicture pack_picture_at(const std::vector<uint32_t>& px, int w, int h, int near_by) {
    PackedPicture p;
    p.w = w, p.h = h;
    std::vector<char> used(px.size(), 0);
    const auto part = [](uint32_t c, int s) { return static_cast<int>((c >> s) & 255u); };
    const auto alike = [&](uint32_t a, uint32_t b) {
        if (std::abs(part(a, 24) - part(b, 24)) > std::min(near_by, 24)) return false;
        for (int s = 0; s < 24; s += 8) if (std::abs(part(a, s) - part(b, s)) > near_by) return false;
        return true;
    };
    const auto put = [&](int v, int letters) { for (int k = letters - 1; k >= 0; --k) p.data += pack_letters()[(v >> (6 * k)) & 63]; };
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const size_t at = static_cast<size_t>(y) * w + x;
        if (used[at]) continue;
        const uint32_t c = px[at];
        if (part(c, 24) < 8) { used[at] = 1; continue; }
        const auto free_row = [&](int yy, int x1) { for (int i = x; i < x1; ++i) { const size_t q = static_cast<size_t>(yy) * w + i; if (used[q] || !alike(c, px[q])) return false; } return true; };
        int x1 = x + 1, y1 = y + 1;
        while (x1 < w && !used[static_cast<size_t>(y) * w + x1] && alike(c, px[static_cast<size_t>(y) * w + x1])) ++x1;
        while (y1 < h && free_row(y1, x1)) ++y1;
        long sum[4] = {0, 0, 0, 0}, n = 0;
        for (int j = y; j < y1; ++j) for (int i = x; i < x1; ++i) { const size_t q = static_cast<size_t>(j) * w + i; used[q] = 1, ++n; for (int k = 0; k < 4; ++k) sum[k] += part(px[q], k * 8); }
        put(x, 2), put(y, 2), put(x1 - x, 2), put(y1 - y, 2);
        put(static_cast<int>(((sum[2] / n) << 16 | (sum[1] / n) << 8 | (sum[0] / n))), 4), put(static_cast<int>(sum[3] / n) >> 2, 1);
        ++p.rects;
    }
    return p;
}
inline PackedPicture pack_picture(const std::vector<uint32_t>& px, int w, int h, int most) {  // as fine as `most` rectangles allow
    for (int near_by = 1;; near_by += near_by < 24 ? 1 : 4) {
        PackedPicture p = pack_picture_at(px, w, h, near_by);
        if (p.rects <= most || near_by >= 120) return p;
    }
}

}  // namespace re7mp
