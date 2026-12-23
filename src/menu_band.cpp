// The menus' band (look.h): a strip of an old heart monitor. A beige bezel, a
// dark screen with a faint grid, and a trace a bright spot draws from left to
// right: two beats at the left, flat from there to the logo at the right. What
// it drew fades slowly until it comes round again. Our own drawing; nothing of
// the game's. Our code (MIT).
#include "look.h"
#include "core/ui/canvas.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace siren {
namespace {

constexpr float SWEEP = 4.0f;   // seconds from the left edge back to it
constexpr float GAP = 0.045f;   // the dark stretch before the spot (of the width)
// one beat: across in pixels at 1080 lines, up in parts of the screen's height
struct Point { float x, up; };
constexpr Point BEAT[] = {{0, 0}, {15, 0}, {22, .065f}, {30, 0}, {41, 0}, {45, -.07f}, {54, .42f}, {65, -.30f}, {72, .05f}, {77, 0}, {93, 0}, {105, .11f}, {118, 0}, {143, 0}};
constexpr int BEATS = 2;

ui::Color mix(const ui::Color& a, const ui::Color& b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t}; }

} // namespace

void draw_monitor(ui::Canvas& c, float y, float name_w, float time, float alpha) {
    using ui::Color;
    const float s = c.s(), W = c.W(), H = c.H();
    const bool title = name_w <= 0;
    const float h = std::round((title ? 58 : 90) * s), bezel = std::max(2.0f, std::round(8 * s)), px = std::max(1.0f, std::round(s));
    const float top = std::round(y - h * 0.5f - (title ? 6 * s : 0.0f)), bottom = top + h;

    // the bezel, lit from above, a dark line where the glass begins and round the outside
    c.rect_v(0, top - bezel - px, W, px, Color(0, 0, 0, 0.5f * alpha), Color(0, 0, 0, 0.5f * alpha));
    c.rect_v(0, top - bezel, W, bezel, Color::hex(0xEEE4CA, alpha), Color::hex(0xB9AB88, alpha));
    c.rect_v(0, bottom, W, bezel, Color::hex(0xD8CBA8, alpha), Color::hex(0x9C8F70, alpha));
    c.rect_v(0, bottom + bezel, W, px, Color(0, 0, 0, 0.5f * alpha), Color(0, 0, 0, 0.5f * alpha));
    // the screen and its grid
    c.rect_v(0, top, W, h * 0.5f, Color::hex(0x010302, alpha), Color::hex(0x06140B, alpha));
    c.rect_v(0, top + h * 0.5f, W, h - h * 0.5f, Color::hex(0x06140B, alpha), Color::hex(0x020604, alpha));
    const float cell = std::max(4.0f, std::round(h / 4)), base = std::round(top + h * 0.56f);
    const Color grid = Color::hex(0x0C3A1E, 0.75f * alpha);
    for (float x = cell; x < W; x += cell) c.rect_v(x, top, px, h, grid, grid);
    for (float gy = base - 2 * cell; gy < bottom; gy += cell)
        if (gy > top) c.rect_v(0, gy, W, px, grid, grid);

    // the trace: the spot at `pen` (of the width), each piece as old as the
    // spot is past it. Dimmed by its colour, not by its alpha: pieces overlap at their round ends
    const float pen = std::fmod(time, SWEEP) / SWEEP * (1 + GAP);
    const Color fresh = Color::hex(0x4CFF86), old = Color::hex(0x12703A);
    const auto lit = [&](float x) {   // 1 just drawn, 0 oldest; below 0: the dark stretch
        float age = pen - x / W;
        if (age < 0) age += 1 + GAP;
        return age > 1 ? -1.0f : std::pow(1 - age, 1.6f);
    };
    const float w = std::max(1.5f, 3.4f * s), glow = 9 * s;
    const auto piece = [&](float x0, float y0, float x1, float y1) {
        const float l = lit((x0 + x1) * 0.5f);
        if (l < 0) return;
        const Color g = mix(old, fresh, l);
        if (y0 == y1) {   // flat: its glow in bands that meet, not overlap
            const Color half = g.alpha((0.10f + 0.28f * l) * alpha), none = g.alpha(0);
            c.rect_v(x0, y0 - glow, x1 - x0, glow, none, half);
            c.rect_v(x0, y0, x1 - x0, glow, half, none);
        } else c.line(x0, y0, x1, y1, w, g.alpha((0.10f + 0.22f * l) * alpha), glow);
        c.line(x0, y0, x1, y1, w, g.alpha(alpha));
    };
    const auto run = [&](float x0, float y0, float x1, float y1) {   // in short pieces, so the fade is smooth
        const int n = std::max(1, int(std::ceil((x1 - x0) / std::max(4.0f, 14 * s))));
        for (int i = 0; i < n; i++) {
            const float a = float(i) / float(n), b = float(i + 1) / float(n);
            const auto at = [&](float t) { const float x = x0 + (x1 - x0) * t; return y0 == y1 ? std::round(x) : x; };
            piece(at(a), y0 + (y1 - y0) * a, at(b), y0 + (y1 - y0) * b);
        }
    };
    const float safe = std::min(W, H * 16 / 9);
    float at = std::round((W - safe) * 0.5f + 95 * s);   // the beats' left
    const float beat_w = BEAT[std::size(BEAT) - 1].x * s;
    run(0, base, at, base);
    for (int b = 0; b < BEATS; b++, at += beat_w)
        for (size_t i = 1; i < std::size(BEAT); i++)
            run(at + BEAT[i - 1].x * s, base - BEAT[i - 1].up * h, at + BEAT[i].x * s, base - BEAT[i].up * h);
    run(at, base, W, base);

    // the spot, on the trace
    const float spot_x = pen * W;
    float spot_y = base;
    const float left = at - BEATS * beat_w;
    if (spot_x > left && spot_x < at) {
        const float in = std::fmod(spot_x - left, beat_w) / s;
        for (size_t i = 1; i < std::size(BEAT); i++)
            if (in <= BEAT[i].x) {
                const float t = (in - BEAT[i - 1].x) / (BEAT[i].x - BEAT[i - 1].x);
                spot_y = base - (BEAT[i - 1].up + (BEAT[i].up - BEAT[i - 1].up) * t) * h;
                break;
            }
    }
    if (spot_x < W) {
        c.shadow(spot_x - 2 * s, spot_y - 2 * s, 4 * s, 4 * s, 2 * s, 13 * s, fresh.alpha(0.8f * alpha));
        c.circle(spot_x, spot_y, 4 * s, Color::hex(0xE0FFE8, alpha));
    }
    // the glass: a shade under the bezel
    c.rect_v(0, top, W, 9 * s, Color(0, 0, 0, 0.6f * alpha), Color(0, 0, 0, 0));
    // the page's name: the screen dark behind it, fading out at its sides
    if (!title) {
        const float x0 = W * 0.5f - name_w * 0.5f - 14 * s, x1 = W * 0.5f + name_w * 0.5f + 14 * s, side = 50 * s;
        const Color dark = Color::hex(0x030805, alpha), clear = dark.alpha(0);
        c.rect_h(x0 - side, top, side, h, clear, dark);
        c.rect_v(x0, top, x1 - x0, h, dark, dark);
        c.rect_h(x1, top, side, h, dark, clear);
    }
}

} // namespace siren
