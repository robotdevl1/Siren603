// The backup RAM's coin counters on a new board (TECHNICAL 2). A blank backup
// RAM is all 0xFF, which the game takes as 9 credits (its most) and -1 coins:
// it starts a game by itself and never shows its attract mode. On the cabinet
// the operator chose BACKUP DATA CLEAR in the TEST menu; this does the same for
// the counters alone (settings and best scores are elsewhere, and the game
// writes those itself). Our code (MIT).
#pragma once
#include "core/board/model3.h"
#include <algorithm>

namespace siren {

constexpr size_t BACKUP_COUNTERS = 0x1e120;    // from here to the end
constexpr size_t BACKUP_PART_COINS = 0x1e140;  // 0xFF only if never cleared (credits, at most 9, are the next byte)

// after the backup RAM is loaded, before the game runs; also puts right a save made before this was known
inline void backup_counters_ready(m3::Model3& board) {
    auto& b = board.backup;
    if (b.size() > BACKUP_PART_COINS && b[BACKUP_PART_COINS] == 0xff)
        std::fill(b.begin() + BACKUP_COUNTERS, b.end(), uint8_t(0));
}

} // namespace siren
