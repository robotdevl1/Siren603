// The menus' letters (look.h): the wide white capitals and digits of the BEST
// OFFICERS list, red round the edge. The list shows only the names in it, so
// on the logo run its last entries' names are written to hold every character
// the game has (A-Z, 0-9, '.', '/', '-'); each is put together from the tile
// map as the list is written (TECHNICAL 6). Small letters are the capitals made
// smaller; the signs the game lacks are drawn here in the same style, in the
// game's own colours read from its letters. Our code (MIT).
#include "backup.h"
#include "cabinet.h"
#include "look.h"
#include "timing.h"
#include "core/ui/game_font.h"
#include "core/video/tilegen.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <utility>

namespace siren {
namespace {

// the list in the backup RAM: 50 entries of 16 bytes, the name in ASCII, its
// first two letters a 16-bit value (low byte first), the third the next
// 32-bit word's second byte. The game checks it at power on (one that does
// not add up is made new), so it is written after that
constexpr size_t NAMES_AT = 0xb0, ENTRY = 16;
constexpr int ENTRIES = 50;
constexpr uint64_t WRITE_FRAME = 1000, LAST_FRAME = 5200;   // the list comes up from ~4690, its last entries first
const char* const NAMES[] = {"ABC", "DEF", "GHI", "JKL", "MNO", "PQR", "STU", "VWX", "YZ0", "123", "456", "789", "./_"};   // '_' shows as '-'
constexpr int N_NAMES = int(std::size(NAMES));

// on the list's tile layer (2): a letter is 5 x 3 tiles, its own sixteen tile
// numbers from FIRST_TILE + 16 n: A-Z 0-25, 0-9 26-35, before them the signs
constexpr int LAYER = 2, COLUMN[3] = {46, 51, 56}, TW = 5, TH = 3, FIRST_TILE = 0x7c0;
constexpr int CW = 44, CH = 24;   // a letter's cell in the sheet
constexpr int GAP = 1;            // between letters (their edges have room already)

int glyph_number(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return 26 + c - '0';
    return c == '.' ? -11 : c == '/' ? -16 : -17;   // '_'
}

struct Cell { std::array<uint32_t, size_t(CW) * CH> px{}; };

void put_cell(const Cell& c, ui::GameFont& f, uint8_t code) {
    int x0 = CW, x1 = -1;
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++)
            if (c.px[size_t(y * CW + x)] >> 24) { x0 = std::min(x0, x); x1 = std::max(x1, x); }
    if (x1 < 0) return;
    const int i = code - 0x20, gx = i % ui::GAME_FONT_COLS * CW, gy = i / ui::GAME_FONT_COLS * CH;
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++)
            f.rgba[size_t(gy + y) * size_t(f.sheet_w()) + size_t(gx + x)] = x + x0 <= x1 ? c.px[size_t(y * CW + x + x0)] : 0;
    f.adv[size_t(i)] = uint8_t(x1 - x0 + 1 + GAP);
}
Cell get_cell(const ui::GameFont& f, uint8_t code) {
    const int i = code - 0x20, gx = i % ui::GAME_FONT_COLS * CW, gy = i / ui::GAME_FONT_COLS * CH;
    Cell c;
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) c.px[size_t(y * CW + x)] = f.rgba[size_t(gy + y) * size_t(f.sheet_w()) + size_t(gx + x)];
    return c;
}

int ch(uint32_t p, int i) { return int(p >> (8 * i)) & 0xff; }
bool bright(uint32_t p) { return (p >> 24) && ch(p, 1) >= 0xa0; }   // the white body (its edge has no green)

// the style, read from the game's I: the body's rows, the edge's colour
struct Style { float top = 0, bottom = 0; uint32_t edge = 0; };
Style style_from(const ui::GameFont& f) {
    const Cell c = get_cell(f, 'I');
    Style s;
    int t = CH, b = -1, green = 256;
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            const uint32_t p = c.px[size_t(y * CW + x)];
            if (bright(p)) { t = std::min(t, y); b = std::max(b, y); }
            if ((p >> 24) && ch(p, 1) < green) { green = ch(p, 1); s.edge = p; }
        }
    s.top = float(t);
    s.bottom = float(b + 1);
    return s;
}

// a letter made smaller, on the same baseline: each pixel the mean of those it covers
Cell smaller(const Cell& c, float k, const Style& s) {
    constexpr int N = 6;
    Cell o;
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            float sum[4] = {};
            for (int j = 0; j < N; j++)
                for (int i = 0; i < N; i++) {
                    const int u = int(std::floor((float(x) + (float(i) + 0.5f) / N) / k));
                    const int v = int(std::floor(s.bottom + (float(y) + (float(j) + 0.5f) / N - s.bottom) / k));
                    if (u < 0 || v < 0 || u >= CW || v >= CH) continue;
                    const uint32_t p = c.px[size_t(v * CW + u)];
                    if (!(p >> 24)) continue;
                    for (int q = 0; q < 3; q++) sum[q] += float(ch(p, q));
                    sum[3] += 1;
                }
            if (sum[3] < 1) continue;
            uint32_t p = uint32_t(sum[3] * 255 / (N * N) + 0.5f) << 24;
            for (int q = 0; q < 3; q++) p |= uint32_t(sum[q] / sum[3] + 0.5f) << (8 * q);
            o.px[size_t(y * CW + x)] = p;
        }
    return o;
}

// shapes, in a grid where a capital is 26 high (y 3 to 29), as Reel603's own signs
bool rect(float x, float y, float x0, float y0, float x1, float y1) { return x >= x0 && x < x1 && y >= y0 && y < y1; }
bool disc(float x, float y, float cx, float cy, float rx, float ry) {
    const float dx = (x - cx) / rx, dy = (y - cy) / ry;
    return dx * dx + dy * dy <= 1;
}
bool poly(float x, float y, std::initializer_list<std::pair<float, float>> p) {   // convex, corners in order
    bool pos = false, neg = false;
    const auto* v = p.begin();
    for (size_t i = 0; i < p.size(); i++) {
        const auto [ax, ay] = v[i];
        const auto [bx, by] = v[(i + 1) % p.size()];
        const float c = (bx - ax) * (y - ay) - (by - ay) * (x - ax);
        pos |= c > 0;
        neg |= c < 0;
    }
    return !(pos && neg);
}

// a sign from its shape: white, the edge EDGE pixels round it, both smooth
template <class F> Cell draw(F inside, const Style& s) {
    constexpr int N = 4;
    constexpr float EDGE = 2.0f;
    const float k = (s.bottom - s.top) / 26;
    std::vector<uint8_t> in(size_t(CW * N) * size_t(CH * N));
    const auto hit = [&](int i, int j) { return i >= 0 && j >= 0 && i < CW * N && j < CH * N && in[size_t(j) * size_t(CW * N) + size_t(i)]; };
    for (int j = 0; j < CH * N; j++)
        for (int i = 0; i < CW * N; i++)
            in[size_t(j) * size_t(CW * N) + size_t(i)] = inside(((float(i) + 0.5f) / N - EDGE) / k + 2, ((float(j) + 0.5f) / N - s.top) / k + 3);
    const int R = int(EDGE * N);
    Cell c;
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            int body = 0, near = 0;
            for (int j = y * N; j < (y + 1) * N; j++)
                for (int i = x * N; i < (x + 1) * N; i++) {
                    if (hit(i, j)) { body++; near++; continue; }
                    bool n = false;
                    for (int dj = -R; dj <= R && !n; dj++)
                        for (int di = -R; di <= R && !n; di++) n = di * di + dj * dj <= R * R && hit(i + di, j + dj);
                    near += n;
                }
            if (!near) continue;
            uint32_t p = uint32_t(near * 255 / (N * N)) << 24;
            for (int q = 0; q < 3; q++) p |= uint32_t((ch(s.edge, q) * (near - body) + 255 * body) / near) << (8 * q);
            c.px[size_t(y * CW + x)] = p;
        }
    return c;
}

void own_signs(ui::GameFont& font, const Style& s) {
    auto put = [&](uint8_t code, auto inside) { put_cell(draw(inside, s), font, code); };
    const float T = 3, B = 29, MID = 16;
    auto dot = [](float x, float y, float cy) { return rect(x, y, 2, cy - 3, 9, cy + 3); };
    auto comma = [&](float x, float y, float cy) { return dot(x, y, cy) || poly(x, y, {{5, cy + 3}, {9, cy + 3}, {5, cy + 8}, {2, cy + 8}}); };
    auto question = [&](float x, float y, float cx) {
        const bool ring = disc(x, y, cx, 10.5f, 10, 8) && !disc(x, y, cx, 10.5f, 5, 3.5f) && !(x < cx && y > 10.5f);
        return ring || rect(x, y, cx - 3, 14, cx + 3, 21) || rect(x, y, cx - 3, 23.5f, cx + 3, B);
    };
    auto tick = [&](float x, float y, float at) { return poly(x, y, {{at, T}, {at + 6, T}, {at + 5, 12}, {at + 1, 12}}); };
    put('!', [&](float x, float y) { return poly(x, y, {{2, T}, {9, T}, {8, 20}, {3, 20}}) || rect(x, y, 2, 23.5f, 9, B); });
    put('"', [&](float x, float y) { return tick(x, y, 2) || tick(x, y, 12); });
    put('#', [&](float x, float y) {
        return rect(x, y, 7, T, 11, B) || rect(x, y, 18, T, 22, B) || rect(x, y, 2, 9.5f, 27, 13.5f) || rect(x, y, 2, 18.5f, 27, 22.5f);
    });
    put('%', [&](float x, float y) {
        const bool o1 = disc(x, y, 9, 9, 7, 6) && !disc(x, y, 9, 9, 3, 2.2f), o2 = disc(x, y, 29, 23, 7, 6) && !disc(x, y, 29, 23, 3, 2.2f);
        return o1 || o2 || poly(x, y, {{8, B}, {13, B}, {30, T}, {25, T}});
    });
    put('&', [&](float x, float y) {
        return (disc(x, y, 13, 9, 8, 6.5f) && !disc(x, y, 13, 9, 3.5f, 2.4f)) || (disc(x, y, 12, 21.5f, 10, 7.5f) && !disc(x, y, 12, 21.5f, 5, 3.3f)) ||
               poly(x, y, {{9, 12}, {15, 12}, {30, B}, {23, B}}) || poly(x, y, {{25, 16}, {30, 16}, {22, 27}, {18, 24}});
    });
    put('\'', [&](float x, float y) { return tick(x, y, 2); });
    put('(', [&](float x, float y) { return x < 12 && disc(x, y, 14, MID, 12, 14.5f) && !disc(x, y, 14, MID, 7, 10); });
    put(')', [&](float x, float y) { return x > 4 && disc(x, y, 2, MID, 12, 14.5f) && !disc(x, y, 2, MID, 7, 10); });
    put('*', [&](float x, float y) {
        return poly(x, y, {{2, 10}, {5, 7}, {20, 22}, {17, 25}}) || poly(x, y, {{17, 7}, {20, 10}, {5, 25}, {2, 22}});
    });
    put('+', [&](float x, float y) { return rect(x, y, 2, MID - 2.5f, 22, MID + 2.5f) || rect(x, y, 9, MID - 9, 15, MID + 9); });
    put(',', [&](float x, float y) { return comma(x, y, 23.5f); });
    put(':', [&](float x, float y) { return dot(x, y, 26) || dot(x, y, 13); });
    put(';', [&](float x, float y) { return comma(x, y, 23.5f) || dot(x, y, 11); });
    put('<', [&](float x, float y) { return poly(x, y, {{2, MID}, {18, 7}, {18, 13}, {9, MID}}) || poly(x, y, {{2, MID}, {9, MID}, {18, 19}, {18, 25}}); });
    put('=', [&](float x, float y) { return rect(x, y, 2, 9.5f, 22, 14) || rect(x, y, 2, 18.5f, 22, 23); });
    put('>', [&](float x, float y) { return poly(x, y, {{2, 7}, {18, MID}, {11, MID}, {2, 13}}) || poly(x, y, {{11, MID}, {18, MID}, {2, 25}, {2, 19}}); });
    put('?', [&](float x, float y) { return question(x, y, 12); });
    put('[', [&](float x, float y) { return rect(x, y, 2, T, 8, B) || rect(x, y, 2, T, 13, T + 4) || rect(x, y, 2, B - 4, 13, B); });
    put('\\', [&](float x, float y) { return poly(x, y, {{2, T}, {8, T}, {20, B}, {14, B}}); });
    put(']', [&](float x, float y) { return rect(x, y, 7, T, 13, B) || rect(x, y, 2, T, 13, T + 4) || rect(x, y, 2, B - 4, 13, B); });
    put('_', [&](float x, float y) { return rect(x, y, 2, B - 5, 24, B); });
    put('|', [&](float x, float y) { return rect(x, y, 2, T, 7, B); });
    put('~', [&](float x, float y) { return x >= 2 && x < 24 && std::fabs(y - MID - 3.5f * std::sin((x - 2) / 22 * 6.2832f)) < 3; });
    put(0x81, [&](float x, float y) { return poly(x, y, {{2, 16}, {13, 4}, {24, 16}}) || rect(x, y, 10, 15, 16, B); });    // up
    put(0x82, [&](float x, float y) { return poly(x, y, {{2, 16}, {24, 16}, {13, 28}}) || rect(x, y, 10, T, 16, 17); });   // down
    put(0x83, [&](float x, float y) { return dot(x, y, MID); });                                                            // middle dot
    put(ui::GAME_MISSING, [&](float x, float y) { return rect(x, y, 2, T, 30, B) && !(question(x, y, 16) && rect(x, y, 5, 5, 27, 27)); });
    put(ui::GAME_LEFT, [&](float x, float y) { return poly(x, y, {{2, MID}, {19, 5}, {19, 27}}); });
    put(ui::GAME_RIGHT, [&](float x, float y) { return poly(x, y, {{2, 5}, {19, MID}, {2, 27}}); });
}

using Words = std::array<uint16_t, TW * TH>;

uint16_t map_word(const m3::Model3& b, int x, int y) {   // 64 x 64, two to a 32-bit word, the left one high
    const uint8_t* p = b.tile_ram.data() + LAYER * 0x2000 + size_t(y * 64 + (x & ~1)) * 2 + (x & 1 ? 0 : 2);
    return uint16_t(p[0] | p[1] << 8);
}

// the letter whose cell begins at (x, y) is number n and nothing else
bool letter_at(const m3::Model3& b, int x, int y, int n, Words& w) {
    int own = 0;
    for (int r = 0; r < TH; r++)
        for (int c = 0; c < TW; c++) {
            const uint16_t t = w[size_t(r * TW + c)] = map_word(b, x + c, y + r);
            if (t == 0x20) continue;
            const int d = (t & 0x7fff) - FIRST_TILE;
            if ((d >= 0 ? d / 16 : -((15 - d) / 16)) != n) return false;
            own++;
        }
    return own > 0;
}
bool blank_row(const m3::Model3& b, int y) {
    for (int x = COLUMN[0]; x < COLUMN[2] + TW; x++)
        if (map_word(b, x, y & 63) != 0x20) return false;
    return true;
}

void font_step(m3::Model3& b, uint64_t f) {
    if (f == 1) backup_counters_ready(b);
    cabinet_connect(b);
    board_timing(b);
    if (f != WRITE_FRAME) return;
    for (int i = 0; i < ENTRIES; i++) {
        const char* n = NAMES[(ENTRIES - 1 - i) % N_NAMES];
        uint8_t* e = b.backup.data() + NAMES_AT + size_t(i) * ENTRY;
        e[0] = uint8_t(n[1]);
        e[1] = uint8_t(n[0]);
        e[5] = uint8_t(n[2]);
    }
}

bool font_cut(const m3::Model3& b, uint64_t f, ui::GameFont& font) {
    static std::array<std::array<Words, 3>, N_NAMES> last;   // each name's tiles as last seen (one logo run at a time)
    static unsigned seen, done;
    if (font.rgba.empty()) {
        font.rgba.assign(size_t(font.sheet_w()) * size_t(font.sheet_h()), 0);
        font.adv.assign(size_t(ui::GAME_FONT_COLS) * size_t(font.rows), 0);
        seen = done = 0;
    }
    if (f <= WRITE_FRAME) return false;
    for (int y = 0; y + TH <= 64; y++) {
        if (!blank_row(b, y - 1) || !blank_row(b, y + TH)) continue;
        for (int k = 0; k < N_NAMES; k++) {
            if (done >> k & 1) continue;
            std::array<Words, 3> w;
            bool ok = true;
            for (int i = 0; i < 3 && ok; i++) ok = letter_at(b, COLUMN[i], y, glyph_number(NAMES[k][i]), w[size_t(i)]);
            if (!ok) continue;
            if (!(seen >> k & 1) || last[size_t(k)] != w) { last[size_t(k)] = w; seen |= 1u << k; break; }
            // the same twice: written whole. Its pixels, from the tiles
            for (int i = 0; i < 3; i++) {
                Cell c;
                int white = 0;
                for (int r = 0; r < TH; r++)
                    for (int q = 0; q < TW; q++) {
                        const uint16_t t = w[size_t(i)][size_t(r * TW + q)];
                        if (t == 0x20) continue;
                        uint32_t px[64];
                        m3::TileGen::tile_rgba(b, LAYER, t, px);
                        for (int j = 0; j < 64; j++) {
                            const uint32_t p = px[j] >> 24 ? px[j] | 0xff000000u : 0;
                            c.px[size_t((r * 8 + j / 8) * CW + q * 8 + j % 8)] = p;
                            white += bright(p);
                        }
                    }
                if (!white) { ok = false; break; }   // its colours not there yet
                put_cell(c, font, uint8_t(NAMES[k][i] == '_' ? '-' : NAMES[k][i]));
            }
            if (ok) done |= 1u << k;
            break;
        }
    }
    if (done != (1u << N_NAMES) - 1) return false;
    const Style s = style_from(font);
    constexpr float SMALL = 0.78f;
    for (char c = 'a'; c <= 'z'; c++) put_cell(smaller(get_cell(font, uint8_t(c - 'a' + 'A')), SMALL, s), font, uint8_t(c));
    own_signs(font, s);
    font.adv[0] = 12;   // the space
    printf("font: the letters made at frame %llu\n", (unsigned long long)f);
    return true;
}

} // namespace

void font_look(ui::ArcadeLook& look) {
    look.font_step = font_step;
    look.font_cut = font_cut;
    look.font_last = LAST_FRAME;
    look.font_cell_w = CW;
    look.font_cell_h = CH;
    look.font_rows = 7;   // 0x20-0x8f: ASCII, then the core's own codes (game_font.h)
    look.font_ascii = true;
    look.font_full_colour = true;
    look.font_line = 0.75f;
    look.font_narrow = 0.76f;   // rows and hints: names and values side by side; the headings as wide as the game has them
}

} // namespace siren
