// The menus' look (look.h). Our code (MIT).
#include "look.h"
#include "core/board/model3.h"
#include "core/video/tilegen.h"
#include "timing.h"
#include <algorithm>
#include <utility>

namespace siren {

void register_looks() {
    // the menus' colours: the lines in the logo's heart trace green, the chosen
    // row in its panel's green
    ui::ArcadeLook look;
    look.band_draw = draw_monitor;
    look.menu_edge = 0x28C840;
    look.menu_bar_l = 0x00703C;
    look.menu_bar_r = 0x003C20;
    look.menu_labels_small = true;
    ui::set_arcade_look("", look);   // no game made yet: the colours alone
    look.logo_frame = 900;           // the title stands still from ~680 to ~1140
    look.tile_logo = make_logo;
    // the title picture: the ambulance's jump at sunset, late in the attract
    // mode. It is at the foot of the arcade's view, so the view is drawn with
    // the road below it, and cut to put the ambulance between the logo and
    // the band. (The patient's inset, in other scenes, is of priority 2)
    look.title_frame = 8550;
    look.title_hud = 2;
    look.title_view = 0.6f;
    look.title_size = 1.6f;
    look.title_top = 0.295f;
    look.title_centre_x = 0.4625f;
    look.logo_version = 2;   // 2: this title picture (1: the lake's, frame 2700)
    font_look(look);
    ui::set_arcade_look("eca", look);
}

ui::LogoBoard logo_board() {
    ui::LogoBoard lb;   // the rest at the run's first frame (menu_font.cpp font_step); no first boot needed
    lb.attach = [](m3::Model3& b) { board_timing(b); };
    return lb;
}

bool make_logo(const m3::Model3& b, std::vector<uint32_t>& rgba, int& w, int& h) {
    const int W = m3::TileGen::W, H = m3::TileGen::H;
    std::vector<uint32_t> px(size_t(W) * H, 0);
    m3::TileGen::draw_one(b, 2, px.data(), W, 2);
    // the game leaves the layer lightened on this screen (TECHNICAL 4 "The
    // condition texts, and the logo's colours"): red, green, blue from the top byte
    for (uint32_t& p : px)
        if (p >> 24)
            for (int i = 0; i < 3; i++) {
                const int c = int(p >> (8 * i) & 0xff) + int(int8_t(uint8_t(b.layer_mod2 >> (24 - 8 * i)))) * 255 / 124;
                p = (p & ~(0xffu << (8 * i))) | uint32_t(std::clamp(c, 0, 255)) << (8 * i);
            }
    const auto at = [&](int x, int y) -> uint32_t& { return px[size_t(y) * W + size_t(x)]; };
    // the sheet it lies on: white, joined to the screen's edge
    const uint32_t paper = at(W - 1, H - 1);
    if (!(paper >> 24) || (paper & 0xf0f0f0) != 0xf0f0f0) return false;
    std::vector<uint8_t> out(px.size(), 0);
    std::vector<std::pair<int, int>> todo{{W - 1, H - 1}, {0, 0}, {W - 1, 0}, {0, H - 1}};
    while (!todo.empty()) {
        const auto [x, y] = todo.back();
        todo.pop_back();
        if (x < 0 || y < 0 || x >= W || y >= H || out[size_t(y) * W + size_t(x)] || at(x, y) != paper) continue;
        out[size_t(y) * W + size_t(x)] = 1;
        todo.insert(todo.end(), {{x + 1, y}, {x - 1, y}, {x, y + 1}, {x, y - 1}});
    }
    // the largest piece on it (the small TM beside it left out), 8-neighbours
    std::vector<int> piece(px.size(), 0);
    int best = 0, n = 0;
    size_t most = 0;
    for (int y0 = 0; y0 < H; y0++)
        for (int x0 = 0; x0 < W; x0++) {
            if (out[size_t(y0) * W + size_t(x0)] || piece[size_t(y0) * W + size_t(x0)]) continue;
            size_t count = 0;
            n++;
            todo.assign(1, {x0, y0});
            while (!todo.empty()) {
                const auto [x, y] = todo.back();
                todo.pop_back();
                if (x < 0 || y < 0 || x >= W || y >= H) continue;
                const size_t i = size_t(y) * W + size_t(x);
                if (out[i] || piece[i]) continue;
                piece[i] = n;
                count++;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) todo.push_back({x + dx, y + dy});
            }
            if (count > most) { most = count; best = n; }
        }
    int x0 = W, y0 = H, x1 = -1, y1 = -1;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if (piece[size_t(y) * W + size_t(x)] == best && best) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    if (x1 - x0 < 300 || y1 - y0 < 180 || x1 - x0 > 480 || y1 - y0 > 340) return false;   // (it is ~433 x 275)
    // a thin white outline round it, its corners rounded
    const int R = 2;
    w = x1 - x0 + 1 + 2 * R;
    h = y1 - y0 + 1 + 2 * R;
    rgba.assign(size_t(w) * size_t(h), 0x00ffffffu);
    const auto logo = [&](int x, int y) { return x >= x0 && x <= x1 && y >= y0 && y <= y1 && piece[size_t(y) * W + size_t(x)] == best; };
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const int sx = x + x0 - R, sy = y + y0 - R;
            uint32_t& p = rgba[size_t(y) * size_t(w) + size_t(x)];
            if (logo(sx, sy)) { p = at(sx, sy) | 0xff000000u; continue; }
            for (int dy = -R; dy <= R; dy++)
                for (int dx = -R; dx <= R; dx++)
                    if (dx * dx + dy * dy <= R * R + 1 && logo(sx + dx, sy + dy)) p = 0xffffffffu;
        }
    return true;
}

} // namespace siren
