#pragma once
// (12.31, 16:55) SMOOTH EDGES, without the window, so the arithmetic is tested (tests/core_tests.cpp, test_smooth_shapes).
//
// Plain GDI draws every curve with hard stair-steps (the owner saw it on the switches, the rings and the sun / moon pill: "some things need sharpening, like the corners").
// The window therefore draws a shape kK times as big into a memory bitmap and SHRINKS it by averaging every kK x kK block of pixels (box_shrink) onto the real window: soft,
// even edges with nothing but GDI itself (no library to load). The geometry of the switch is here too, so that it is the same in the picture and in the test.
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace re7mp {
namespace smooth {

constexpr int kK = 4;  // how many times bigger a shape is drawn before it is shrunk (16 levels of coverage per pixel)

// src: (w * k) x (h * k) pixels as 0x00RRGGBB, row after row. dst: w x h pixels. Every destination pixel is the average of its k x k block, per colour channel, rounded to the nearest.
inline void box_shrink(const uint32_t* src, int w, int h, int k, uint32_t* dst) {
    if (src == nullptr || dst == nullptr || w <= 0 || h <= 0 || k <= 0) return;
    const size_t src_w = static_cast<size_t>(w) * static_cast<size_t>(k);
    const uint32_t n = static_cast<uint32_t>(k) * static_cast<uint32_t>(k);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            uint32_t r = 0, g = 0, b = 0;
            for (int dy = 0; dy < k; ++dy) {
                const uint32_t* row = src + (static_cast<size_t>(y) * static_cast<size_t>(k) + static_cast<size_t>(dy)) * src_w + static_cast<size_t>(x) * static_cast<size_t>(k);
                for (int dx = 0; dx < k; ++dx) {
                    const uint32_t c = row[dx];
                    r += (c >> 16) & 255u;
                    g += (c >> 8) & 255u;
                    b += c & 255u;
                }
            }
            dst[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] = (((r + n / 2) / n) << 16) | (((g + n / 2) / n) << 8) | ((b + n / 2) / n);
        }
    }
}

// An on / off switch of w x h pixels: a pill, and a round knob that is `pad` pixels from the edge, on the right when ON and on the left when OFF (all in pixels, from the pill's top left).
struct SwitchShape {
    int w = 0, h = 0, pad = 0;
    int knob_d = 0;           // the knob's diameter
    int knob_x = 0, knob_y = 0;  // its top left
};
inline SwitchShape switch_shape(int w, int h, int pad, bool on) {
    SwitchShape s;
    s.w = w;
    s.h = h;
    s.pad = std::max(0, std::min(pad, (h - 2) / 2));  // never so big that the knob disappears
    s.knob_d = std::max(1, h - 2 * s.pad);
    s.knob_x = on ? w - s.pad - s.knob_d : s.pad;
    s.knob_y = (h - s.knob_d) / 2;
    return s;
}

// The sun / moon pill: its round thumb is one half of the pill (less `pad` all round), on the left for the sun and on the right for the moon.
inline int pill_half(int w, int pad) { return (w - 2 * pad) / 2; }
inline int pill_thumb_x(int w, int pad, bool right) { return right ? pad + pill_half(w, pad) : pad; }

}  // namespace smooth
}  // namespace re7mp
