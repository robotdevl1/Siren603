// Widescreen (the core's WideLayout; here TECHNICAL 4 "The wide picture"):
// at the wheel the HUD's pieces stand at the sides of a wide picture, the
// monitor, the spoken lines and the turn signs in the middle; the scenes'
// black bars and the fades reach across it, and the news line runs its whole
// width. Our code (MIT).
#pragma once
#include "core/video/scene.h"
#include "core/video/scene_extras.h"
#include "core/video/tilegen.h"
#include "core/video/wide_layout.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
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

// Where the news line is in its text. Tile layer 1 is its alone: the scroll goes
// 2 to 16 by 2 a frame, then the program moves the map's tiles by two columns
// (0: no news). Counted every frame, so that what has left the arcade's
// picture can be kept (Wide::news).
struct NewsPlace {
    uint64_t run = 0;   // which news: 0 none yet
    int64_t at = -1;    // the text's column at the arcade's left edge; -1: no news now
    void frame(const m3::Model3& b) {
        const uint32_t scroll = __builtin_bswap32(uint32_t(m3::TileSrc::of(b).layer_scroll[0]));
        const int x = scroll & 0x80000000u ? int(scroll & 0x1ff) : 0;
        if (!x) at = -1;
        else if (at < 0) { run++; at = 0; }
        else at += (x - last_) & 15;
        last_ = x;
    }

private:
    int last_ = 0;
};

struct Wide : m3::WideLayout {
    // shown: the news' place in the picture being drawn (set on the drawing thread before its layers)
    explicit Wide(std::shared_ptr<const NewsPlace> shown) : shown_(std::move(shown)) {}
    // always laid out here: the tile map repeats past the arcade's sides, so
    // those are cleared but where a band goes on
    bool frame(const m3::Scene& s, int) override {
        driving_ = std::any_of(s.viewports.begin(), s.viewports.end(), is_dial);
        return true;
    }
    void layers(const m3::Scene&, uint32_t* above, uint32_t*, int layer_w, const uint8_t*) override {
        const int side = (layer_w - W) / 2;
        if (side <= 0 || m3::cover_sides(above, layer_w)) return;
        if (driving_) find_words(above, layer_w);
        for (int y = 0; y < 384; y++) {
            uint32_t* row = above + size_t(y) * size_t(layer_w);
            uint32_t* mid = row + side;
            std::fill(row, mid, band(mid, 1));
            std::fill(mid + W, row + layer_w, band(mid + W - 1, -1));
            if (!driving_) continue;
            uint32_t ready[FRAME_IN - FRAME_X] = {};
            if (y >= ready_y0_ && y < ready_y1_) take_ready(mid, ready);
            for (const Box& b : HUD) {
                if (y < b.y0 || y >= b.y1) continue;
                const int x1 = b.to < 0 ? std::min(b.x1, words_[size_t(y)]) : b.x1;
                uint32_t piece[W];
                std::copy(mid + b.x0, mid + x1, piece);
                std::fill(mid + b.x0, mid + x1, 0u);
                std::copy(piece, piece + (x1 - b.x0), mid + b.x0 + b.to * side);
            }
            for (int x = FRAME_X; x < FRAME_IN; x++) if (ready[x - FRAME_X]) mid[x] = ready[x - FRAME_X];
        }
        news(above, layer_w);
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
        {332, W, 0, 146, 1},       // the patient's frame and what is written in it
        {400, W, 288, 384, 1},     // the gear and the speed, by the dial
    };
    // Words in the middle may begin left of the first box's cut (the spoken line at
    // a case's start: from x 59) and share lines with the HUD's own: a line's
    // letters are 9 columns apart at most, the HUD 19 or more from any of them.
    static constexpr int CUT = 148, MIDDLE_END = 326, WORD_GAP = 14;
    // READY's Y lies over the patient's frame, whose left side is x 332-335
    static constexpr int FRAME_X = 332, FRAME_IN = 346, FRAME_Y0 = 84, FRAME_Y1 = 136, CLEAN_Y = 79;
    // words_: per line, where the words of the middle begin (CUT: at the cut or
    // past it); ready_y0_ to ready_y1_: the lines on which one runs into
    // the frame (its Y's top stroke begins inside it, a few lines above)
    void find_words(const uint32_t* above, int layer_w) {
        const int side = (layer_w - W) / 2;
        auto mid = [&](int y) { return above + size_t(y) * size_t(layer_w) + side; };
        auto any = [&](int y, int x0, int x1) { return std::any_of(mid(y) + x0, mid(y) + x1, [](uint32_t p) { return p != 0; }); };
        words_.fill(CUT);
        ready_y0_ = ready_y1_ = 0;
        for (int y = 0; y < 384;) {
            if (!any(y, CUT, MIDDLE_END)) { y++; continue; }
            int end = y;
            bool used[MIDDLE_END] = {};
            for (; end < 384 && any(end, CUT, MIDDLE_END); end++)
                for (int x = 0; x < MIDDLE_END; x++) used[x] = used[x] || mid(end)[x];
            int first = CUT;
            for (int x = CUT + WORD_GAP; x >= 0 && first - x <= WORD_GAP; x--) if (used[x]) first = std::min(first, x);
            std::fill(words_.begin() + y, words_.begin() + end, first);
            y = end;
        }
        for (int y = FRAME_Y0; y < FRAME_Y1; y++)
            if (mid(y)[FRAME_X - 1]) { if (!ready_y0_) ready_y0_ = y - 4; ready_y1_ = y + 1; }
        if (ready_y0_) std::copy(mid(CLEAN_Y) + FRAME_X, mid(CLEAN_Y) + FRAME_IN, clean_.begin());   // before any line is moved
    }
    // the word's part of a line out of the frame, and the frame's side made good
    // from a clean line above (its columns differ by a shade from line to line)
    void take_ready(uint32_t* mid, uint32_t* ready) const {
        auto same = [](uint32_t a, uint32_t b) {
            for (int s = 0; s < 32; s += 8) if (std::abs(int(a >> s & 0xff) - int(b >> s & 0xff)) > 24) return false;
            return true;
        };
        const int inside = FRAME_X + 4;
        const bool across = mid[FRAME_X - 1] && mid[inside];
        for (int x = FRAME_X; x < FRAME_IN; x++) {
            const bool side = x < inside;
            const uint32_t clean = clean_[size_t(x - FRAME_X)];
            if (side && !across && same(mid[x], clean)) continue;
            ready[x - FRAME_X] = mid[x];
            mid[x] = side ? clean : 0;
        }
    }

    // The news line across the whole picture: its newest letters come in at the
    // wide picture's right edge, and those that have left the arcade's 496
    // columns are kept and go on to the left one. (The program writes a letter
    // only as it comes in, so the text cannot be known further ahead.)
    static constexpr int NEWS_Y0 = 356, NEWS_Y1 = 382, KEPT = 2048;
    void news(uint32_t* above, int layer_w) {
        const NewsPlace p = shown_ ? *shown_ : NewsPlace{};
        if (p.at < 0 || layer_w > KEPT - W) return;
        if (p.run != run_ || p.at > to_ || p.at + W < to_) { run_ = p.run; from_ = p.at; }   // another news, or too many frames not drawn
        to_ = p.at + W;
        from_ = std::max(from_, to_ - KEPT);
        kept_.resize(size_t(NEWS_Y1 - NEWS_Y0) * KEPT);
        for (int y = NEWS_Y0; y < NEWS_Y1; y++) {
            uint32_t* row = above + size_t(y) * size_t(layer_w);
            uint32_t* kept = &kept_[size_t(y - NEWS_Y0) * KEPT];
            const uint32_t* mid = row + (layer_w - W) / 2;
            for (int x = 0; x < W; x++) kept[(p.at + x) % KEPT] = mid[x];
            for (int x = 0; x < layer_w; x++) {
                const int64_t c = to_ - layer_w + x;
                row[x] = c >= from_ ? kept[c % KEPT] : 0;
            }
        }
    }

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
    std::array<int, 384> words_{};
    int ready_y0_ = 0, ready_y1_ = 0;
    std::array<uint32_t, FRAME_IN - FRAME_X> clean_{};   // the frame's side with no word on it
    std::shared_ptr<const NewsPlace> shown_;
    std::vector<uint32_t> kept_;   // the news' last columns, by their place in the text
    uint64_t run_ = 0;
    int64_t from_ = 0, to_ = 0;    // the columns held
};

} // namespace siren
