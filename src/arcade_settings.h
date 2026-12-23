// The game's own settings (its TEST menu's GAME ASSIGNMENTS and free play),
// kept in settings.ini and written into the board's EEPROM before it powers
// on (TECHNICAL 2 "The game's settings"). Found by changing them one at a time
// in the TEST menu. As in Daytona USA 2 (../Cab603's d2_eeprom.h, ours): bytes
// 0-5 "M3SEGA", 6-7 a CRC-16 of bytes 12-69, 12-69 the record, 70-127 again.
// Our code (MIT).
#pragma once
#include "core/board/devices.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace siren {

struct ArcadeSettings {
    int difficulty = 2;       // 0 very easy .. 4 very hard
    bool miles = false;       // the distance and speed in feet / mph
    bool four_speed = false;  // GEAR LEVER: UP/DOWN or 4-SPEED
    int steering = 4;         // STEERING REACTION: 0 off .. 7
    bool advertise = true;    // sound in the attract mode
    int coin_setting = 1;     // COIN/CREDIT SETTING #1..#27
    static constexpr int FREE_PLAY = 27;
    bool free_play() const { return coin_setting == FREE_PLAY; }
};

namespace eeprom {
enum { REC = 12, REC_LEN = 58, COIN = 11, ADVERTISE = 21, LEVER = 22, MILES = 26, STEERING = 28, DIFFICULTY = 29 };   // in the record
inline uint8_t get(const m3::Eeprom93C46& e, int i) { return uint8_t(i & 1 ? e.mem[i >> 1] & 0xff : e.mem[i >> 1] >> 8); }
inline void put(m3::Eeprom93C46& e, int i, uint8_t v) {
    uint16_t& w = e.mem[i >> 1];
    w = uint16_t(i & 1 ? (w & 0xff00) | v : (w & 0x00ff) | (v << 8));
}
inline uint16_t crc(const m3::Eeprom93C46& e) {
    uint16_t c = 0;
    for (int i = REC; i < REC + REC_LEN; i++) {
        c ^= uint16_t(get(e, i) << 8);
        for (int b = 0; b < 8; b++) c = uint16_t(c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1);
    }
    return c;
}
inline bool valid(const m3::Eeprom93C46& e) {
    for (int i = 0; i < 6; i++) if (get(e, i) != uint8_t("M3SEGA"[i])) return false;
    return (get(e, 6) << 8 | get(e, 7)) == crc(e);
}
} // namespace eeprom

// false: no settings there yet (a new one: the game writes its own at its first power on)
inline bool arcade_get(const m3::Eeprom93C46& e, ArcadeSettings& s) {
    using namespace eeprom;
    if (!valid(e)) return false;
    auto at = [&](int o) { return int(get(e, REC + o)); };
    s.difficulty = std::clamp(at(DIFFICULTY), 0, 4);
    s.miles = at(MILES) != 0;
    s.four_speed = at(LEVER) != 0;
    s.steering = std::clamp(at(STEERING), 0, 7);
    s.advertise = at(ADVERTISE) != 0;
    s.coin_setting = std::clamp(at(COIN), 1, 27);
    return true;
}

inline bool arcade_put(m3::Eeprom93C46& e, const ArcadeSettings& s) {
    using namespace eeprom;
    if (!valid(e)) return false;
    auto set = [&](int o, int v) { put(e, REC + o, uint8_t(v)); put(e, REC + REC_LEN + o, uint8_t(v)); };
    set(DIFFICULTY, s.difficulty);
    set(MILES, s.miles);
    set(LEVER, s.four_speed);
    set(STEERING, s.steering);
    set(ADVERTISE, s.advertise);
    set(COIN, s.coin_setting);
    const uint16_t c = crc(e);
    put(e, 6, uint8_t(c >> 8));
    put(e, 7, uint8_t(c));
    return true;
}

// settings.ini's lines; false: not one of them
inline bool arcade_line(const char* key, int v, ArcadeSettings& s) {
    if (!strcmp(key, "difficulty")) s.difficulty = std::clamp(v, 0, 4);
    else if (!strcmp(key, "miles")) s.miles = v != 0;
    else if (!strcmp(key, "four_speed_lever")) s.four_speed = v != 0;
    else if (!strcmp(key, "steering_reaction")) s.steering = std::clamp(v, 0, 7);
    else if (!strcmp(key, "attract_sound")) s.advertise = v != 0;
    else if (!strcmp(key, "coin_setting")) s.coin_setting = std::clamp(v, 1, 27);
    else return false;
    return true;
}

inline void arcade_save(FILE* f, const ArcadeSettings& s) {
    fprintf(f, "# the arcade's own settings (written into its EEPROM when the board starts): difficulty 0 very easy .. 4 very hard;\n"
               "# miles 1 feet and mph; four_speed_lever 0 up / down, 1 a gate of four; steering_reaction 0 off .. 7;\n"
               "# coin_setting 1..26 (the TEST menu's #), 27 free play\n"
               "difficulty = %d\nmiles = %d\nfour_speed_lever = %d\nsteering_reaction = %d\nattract_sound = %d\ncoin_setting = %d\n",
            s.difficulty, s.miles, s.four_speed, s.steering, s.advertise, s.coin_setting);
}

} // namespace siren
