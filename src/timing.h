// The board's timing as this game needs it (TECHNICAL 4 "The still pictures"):
// the tile generator takes writes at its own speed, so a new picture is not
// loaded over the one on the screen; and the Real3D's ping-pong bit changes
// once a frame: at power on the game measures from it how long after the
// vblank it may still swap pictures (0xCDABC). Without the bit that time comes
// out as noise, and the slow writes drop the game to half speed. And the light
// may pass white (TECHNICAL 4 "The patient's picture too dark"), and a model its
// matrix shrinks takes less of the sun ("The group photo"), and a contour texture with graded
// alpha is not cut away ("The road under the car"), and the world's unit is 0.1 m, which
// smooth motion's limits need ("Smooth motion's faults"). Our code (MIT).
#pragma once
#include "core/board/model3.h"

namespace siren {
inline void board_timing(m3::Model3& b) {
    b.tile_wait = true;
    b.real3d_pingpong = true;
    b.real3d.light_past_white = true;
    b.real3d.shrunk_normals = true;
    b.real3d.graded_contour = true;
    b.real3d.units_per_metre = 10;
}
} // namespace siren
