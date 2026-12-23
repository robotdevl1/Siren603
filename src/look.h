// The menus in the game's own look (TECHNICAL 6): the logo, the letters and
// the title picture, all made on the player's machine from their own ROMs on
// the core's logo run (core/ui/logo.h). Our code (MIT).
#pragma once
#include "core/ui/arcade_look.h"
#include "core/ui/logo.h"

namespace siren {

void register_looks();
// what the logo run's board needs of this game (cabinet, counters, timing)
ui::LogoBoard logo_board();
// the logo from the title screen's layer 2
bool make_logo(const m3::Model3& b, std::vector<uint32_t>& rgba, int& w, int& h);
// the band across the menus: an old heart monitor, its beat moving (menu_band.cpp)
void draw_monitor(ui::Canvas& c, float y, float name_w, float time, float alpha);
// the menus' letters, the BEST OFFICERS list's (menu_font.cpp)
void font_look(ui::ArcadeLook& look);

} // namespace siren
