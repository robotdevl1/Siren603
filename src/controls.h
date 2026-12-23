// The ambulance's cabinet (TECHNICAL 2 "The lever, VIEW and the wheel's
// force"): the player's controls into the board's inputs, and the force the
// game sends its wheel into the core's motor (ui/force.h: wheels and pads).
// The set has no program of the cabinet's board: the decoding is from what
// the game sends. Our code (MIT).
#pragma once
#include "core/board/model3.h"
#include "core/ui/bindings.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace siren {

enum Action { LEFT, RIGHT, GAS, BRAKE, UP, DOWN, GEAR1, GEAR2, GEAR3, GEAR4, VIEW, START, COIN, TEST, SERVICE };

// the names are the driving cabinet's, so a settings.ini from before keeps its keys
inline const ui::ActionSet& action_set() {
    static const ui::ActionSet set = [] {
        enum { DRIVING, LEVER, CABINET };
        ui::ActionSet s;
        s.sections = {"Driving", "Gear lever (MT)", "Cabinet"};
        s.actions = {
            {"steer_left", "Steer left", "Left", "leftx-", DRIVING, true},
            {"steer_right", "Steer right", "Right", "leftx+", DRIVING, true},
            {"accel", "Accelerate", "Up", "righttrigger", DRIVING},
            {"brake", "Brake", "Down", "lefttrigger", DRIVING},
            {"shift_up", "Shift up", "A", "rightshoulder", LEVER},
            {"shift_down", "Shift down", "Z", "leftshoulder", LEVER},
            {"gear1", "Gear 1 (4-speed)", "", "", LEVER},
            {"gear2", "Gear 2 (4-speed)", "", "", LEVER},
            {"gear3", "Gear 3 (4-speed)", "", "", LEVER},
            {"gear4", "Gear 4 (4-speed)", "", "", LEVER},
            {"view", "Change view", "V", "y", CABINET},
            {"start", "Start", "1", "", CABINET},
            {"coin", "Insert a coin", "5", "back", CABINET},
            {"test", "Test menu", "F2", "", CABINET},
            {"service", "Service", "F3", "", CABINET},
        };
        s.start = START;
        s.left = LEFT; s.right = RIGHT;
        s.force_help = "How hard a wheel pushes back, with the force the game works out for its cabinet: the weight in the turns, the jolts of a crash. Wheel force (Game options) still counts.";
        return s;
    }();
    return set;
}

// the lever's place, for the game's 4-SPEED setting (UP/DOWN: two switches)
struct Cabinet {
    int gear = 1;
    // four_speed: how the running game reads the lever (LEVER_SETTING)
    void inputs(const ui::ActionState& a, m3::Inputs& in, bool four_speed) {
        in.analog[0] = uint8_t(std::clamp(int(std::lround(128 + a.steer * 127)), 0, 255));
        in.analog[1] = uint8_t(std::lround(a.val[GAS] * 255));
        in.analog[2] = uint8_t(std::lround(a.val[BRAKE] * 255));
        in.in0 = in.in2 = 0xff;
        if (a.on[COIN]) in.in0 &= uint8_t(~0x01);
        if (a.on[TEST]) in.in0 &= uint8_t(~0x04);
        if (a.on[SERVICE]) in.in0 &= uint8_t(~0x08);
        if (a.on[START]) in.in0 &= uint8_t(~0x10);
        if (a.on[VIEW]) in.in2 &= uint8_t(~0x01);
        // kept in either way, so the lever is somewhere when the setting changes
        if (a.pressed[UP]) gear = std::min(4, gear + 1);
        if (a.pressed[DOWN]) gear = std::max(1, gear - 1);
        for (int g = 0; g < 4; g++) if (a.pressed[GEAR1 + g]) gear = g + 1;
        static constexpr uint8_t GATE[5] = {0, 0x50, 0x60, 0x10, 0x20};
        if (four_speed) in.in2 &= uint8_t(~GATE[gear]);
        else if (a.on[UP]) in.in2 &= uint8_t(~0x10);
        else if (a.on[DOWN]) in.in2 &= uint8_t(~0x20);
    }
};

constexpr uint32_t LEVER_SETTING = 0x1e0132;   // 0 UP/DOWN, 1 4-SPEED

// the game's byte to its wheel (port E): bit 6 the side (set: to the right),
// bits 0-5 how hard, 0 none; -58..58 as the game counts it. Its own limit is
// 6 (STEERING REACTION 1) .. 18 (4, as it comes) .. 30 (7)
inline int wheel_force(uint8_t sent) {
    if (sent & 0x80) return 0;   // not a force
    const int low = sent & 0x3f, n = low < 5 ? low : low < 9 ? 3 : low - 5;
    return sent & 0x40 ? n : -n;
}

// a frame's force as the core's motor (+ to the right). Its full strength
// is the game's strongest setting's; how strong the real motor was is not known
struct Wheel {
    static constexpr float FULL = 30;
    static constexpr uint32_t STATE = 0x2ac160, WHICH = 0x1f0398, SHAKE = 0x95c;   // the car's state, which of its copies is drawn, a crash's shake
    static int shake(const m3::Model3& b) {
        auto word = [&](uint32_t a) { return int32_t(uint32_t(b.ram[a]) << 24 | uint32_t(b.ram[a + 1]) << 16 | uint32_t(b.ram[a + 2]) << 8 | b.ram[a + 3]); };
        return word(STATE + (uint32_t(word(WHICH)) & 3) * 0x1000 + SHAKE);
    }
    // pads rumble with a crash: its shake (1, 2.. for a few frames), then
    // fading over JOLT frames. The force alone does not tell one: a quick
    // turn of the wheel swings it as fast (8 a frame, the game's limit)
    static constexpr int JOLT = 14;
    float jolt = 0;
    void frame(m3::Model3& b, bool driving) {
        m3::DriveBoard::Motor m;
        jolt = driving ? std::max(std::min(1.0f, 0.4f * float(std::max(0, shake(b)))), jolt - 1.0f / JOLT) : 0;
        if (driving) {
            m.on = true;
            m.gain = 1;
            m.torque = std::clamp(float(wheel_force(b.io.port_value[4])) / FULL, -1.0f, 1.0f);
            m.peak = m.torque + std::max(0.0f, jolt);   // (ui/force.cpp: the pads' motor from their difference)
        }
        b.drive.motor = m;
    }
};

} // namespace siren
