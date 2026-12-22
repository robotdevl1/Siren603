// The board in the moving cabinet, as far as the game asks for it at power on
// (TECHNICAL 2). The game sends bytes on port E and reads the answers on
// port D: first "is the cabinet ready", then a loop test in which each byte sent
// must come back at once. The set has no program of that board, so this is our own model from what the game checks. Our code (MIT).
#pragma once
#include "core/board/model3.h"

namespace siren {

constexpr uint8_t CABINET_READY = 0xcc;   // the game takes 0xCD-0xCF as "still moving"

// what port D reads after the game sent this byte
inline uint8_t cabinet_answer(uint8_t sent) {
    return sent >= 0xf0 ? sent : CABINET_READY;   // 0xF0-0xFF: the loop test
}

// before each frame: port D answered by the cabinet. At the read, not once a
// frame: the game sends and reads the answer within one frame. A power on
// sets the board's own callback again, so it is looked at each time.
inline void cabinet_connect(m3::Model3& board) {
    static uint8_t (*board_port_in)(void*, int) = nullptr;   // the same function for every board
    auto port_in = +[](void* user, int port) -> uint8_t {
        if (port == 3) return cabinet_answer(static_cast<m3::Model3*>(user)->io.port_value[4]);
        return board_port_in(user, port);
    };
    if (board.io.port_in_cb == port_in) return;
    board_port_in = board.io.port_in_cb;
    board.io.port_in_cb = port_in;
}

} // namespace siren
