#pragma once
// (13.66, 23 Dec, the owner: "maybe put a progress bar for the bug report files getting sent and for the biorand zip downloading", "and one for updating the launcher") ONE PROGRESS BAR FOR ALL
// OF THEM, without the window: what it says and how full it is. gui_win.cpp draws it (draw_bar), the text inside the bar. Plain numbers and words, so it is tested (tests/core_tests.cpp).
#include <algorithm>
#include <cstdint>
#include <string>

namespace re7mp {

struct BarView {
    bool bar = false;   // false: only the text, no bar around it
    int percent = -1;   // -1 = the end is not known: it moves to and fro
    std::string text;
    bool operator==(const BarView& o) const { return bar == o.bar && percent == o.percent && text == o.text; }
};

inline std::string bar_size(uint64_t bytes) {  // "0.4 MB", "12 MB"
    const uint64_t tenths = (bytes * 10 + 512 * 1024) / (1024 * 1024);
    if (tenths < 100) return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + " MB";
    return std::to_string((tenths + 5) / 10) + " MB";
}
// "Downloading v0.13: 42%, 12 of 29 MB, about 1 min left". total 0 = not known: "Downloading v0.13: 12 MB so far", a moving bar. `left` = seed_time_left(), may be empty.
inline BarView bar_of(const std::string& what, uint64_t done, uint64_t total, const std::string& left = "") {
    BarView v;
    v.bar = true;
    if (total == 0) {
        v.text = what + (done ? ": " + bar_size(done) + " so far" : "...");
        return v;
    }
    done = std::min(done, total);
    v.percent = static_cast<int>(done * 100 / total);
    std::string a = bar_size(done);
    const std::string b = bar_size(total);
    if (total * 10 >= 100ull * 1024 * 1024) a.resize(a.size() - 3);  // "12 of 29 MB"
    v.text = what + ": " + std::to_string(v.percent) + "%, " + a + " of " + b + (left.empty() ? "" : ", " + left + " left");
    return v;
}
inline BarView bar_moving(const std::string& what) { return BarView{true, -1, what}; }
inline BarView bar_text(const std::string& text) { return BarView{false, 0, text}; }

// The filled stretch of a bar `width` wide: from the left, or for a moving one a fifth of it that goes to and fro once in 2.4 s.
struct BarFill { int from, to; };
inline BarFill bar_fill(int percent, int width, uint64_t ms) {
    if (percent >= 0) return {0, static_cast<int>(static_cast<int64_t>(width) * std::min(percent, 100) / 100)};
    const int piece = std::max(1, width / 5), way = width - piece;
    const int t = static_cast<int>(ms % 2400), at = t < 1200 ? way * t / 1200 : way * (2400 - t) / 1200;
    return {at, at + piece};
}

}  // namespace re7mp
