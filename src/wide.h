// Widescreen (the core's WideLayout; here TECHNICAL 4 "The wide picture"):
// at the wheel the HUD's pieces stand at the sides of a wide picture, the
// monitor, the spoken lines and the turn signs in the middle; the scenes'
// black bars and the fades reach across it. Our code (MIT).
#pragma once
#include "core/video/scene.h"
#include "core/video/scene_extras.h"
#include "core/video/wide_layout.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace siren {

// The bars, flashes and fades are flat quads exactly as wide as the arcade's
// picture, in viewports a wide picture draws wider: made three times as wide
// (enough for 32:9; the arcade's own picture stays the same).
struct FullWidth : m3::SceneExtras {
    static constexpr float WIDER = 3;
    void built(m3::Scene& s) const override {
        for (const m3::SceneViewport& v : s.viewports) {
            if (v.x > 1 || v.x + v.w < 495) continue;
            widen(v, s.opaque, v.first_opaque, v.opaque_count);
            widen(v, s.alpha, v.first_alpha, v.alpha_count);
        }
    }

private:
    static void widen(const m3::SceneViewport& v, std::vector<m3::SceneVertex>& vs, uint32_t first, uint32_t count) {
        for (uint32_t k = first; k + 6 <= first + count; k += 6) {
            m3::SceneVertex* q = &vs[k];
            const float w = -q->pos[2];
            if ((q->flags & 1) || w <= 1e-6f) continue;   // textured, or behind the eye (where the game keeps an unused one)
            float x[6], lo = 1e9f, hi = -1e9f;
            int i = 0;
            for (; i < 6 && q[i].pos[2] == q->pos[2]; i++) {   // facing the eye squarely
                x[i] = q[i].pos[0] * v.sx * 0.5f / w + v.cx;   // -1 to 1 across the arcade's picture
                lo = std::min(lo, x[i]);
                hi = std::max(hi, x[i]);
            }
            if (i < 6 || lo > -0.99f || hi < 0.99f) continue;
            if (!std::all_of(x, x + 6, [&](float a) { return std::fabs(a - lo) < 0.01f || std::fabs(a - hi) < 0.01f; })) continue;   // upright sides
            for (i = 0; i < 6; i++) q[i].pos[0] = (x[i] * WIDER - v.cx) * 2 * w / v.sx;
        }
    }
};

struct Wide : m3::WideLayout {
    // always laid out here: the news line's text runs on past the arcade's
    // sides (the tile map repeats), so those are cleared but where a band goes on
    bool frame(const m3::Scene& s, int) override {
        driving_ = std::any_of(s.viewports.begin(), s.viewports.end(), is_dial);
        return true;
    }
    void layers(const m3::Scene&, uint32_t* above, uint32_t*, int layer_w, const uint8_t*) override {
        const int side = (layer_w - W) / 2;
        if (side <= 0 || m3::cover_sides(above, layer_w)) return;
        for (int y = 0; y < 384; y++) {
            uint32_t* row = above + size_t(y) * size_t(layer_w);
            uint32_t* mid = row + side;
            std::fill(row, mid, band(mid, 1));
            std::fill(mid + W, row + layer_w, band(mid + W - 1, -1));
            if (!driving_) continue;
            for (const Box& b : HUD) {
                if (y < b.y0 || y >= b.y1) continue;
                uint32_t piece[W];
                std::copy(mid + b.x0, mid + b.x1, piece);
                std::fill(mid + b.x0, mid + b.x1, 0u);
                std::copy(piece, piece + (b.x1 - b.x0), mid + b.x0 + b.to * side);
            }
        }
    }
    void viewport_shifts(const m3::Scene& s, float side, std::vector<float>& shift) override {
        shift.assign(s.viewports.size(), 0.0f);
        if (!driving_) return;
        for (size_t i = 0; i < shift.size(); i++)
            if (is_dial(s.viewports[i]) || is_patient(s.viewports[i])) shift[i] = side;
    }

private:
    static constexpr int W = 496;
    struct Box { int x0, x1, y0, y1, to; };   // to: -1 the left side, 1 the right
    static constexpr Box HUD[] = {
        {0, 148, 0, 384, -1},      // the health, the list of damage under it, the way to the hospital
        {326, W, 0, 146, 1},       // the patient's frame and what is written in it
        {400, W, 284, 384, 1},     // the gear and the speed, by the dial
    };
    static bool at(const m3::SceneViewport& v, float x, float y, float w, float h) {
        return std::fabs(v.x - x) < 3 && std::fabs(v.y - y) < 3 && std::fabs(v.w - w) < 3 && std::fabs(v.h - h) < 3;
    }
    // the dial is there at the wheel only: not in the attract mode's lesson, whose
    // balloons point at the HUD and lie over the patient's frame
    static bool is_dial(const m3::SceneViewport& v) { return v.priority == 3 && at(v, 373, 238, 130, 160); }
    static bool is_patient(const m3::SceneViewport& v) { return v.priority == 2 && at(v, 333, 16, 145, 121); }
    // the colour of a solid band that reaches the picture's edge (the select's
    // title: black, a white line under it); 0: none (a letter is narrower)
    static uint32_t band(const uint32_t* p, int step) {
        for (int i = 1; i < 24; i++) if (p[i * step] != *p) return 0;
        return *p >> 24 == 0xff ? *p : 0;
    }
    bool driving_ = false;
};

} // namespace siren
