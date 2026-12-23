// The menus' sounds (see menu_sound.h).
#include "menu_sound.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace siren {
namespace {
constexpr int RATE = m3::SoundBoard::SAMPLE_RATE;
// what the program sends before its first tune (TECHNICAL 3)
const std::vector<uint8_t> SETUP = {0xa0, 0x12, 0x00, 0xa0, 0x14, 0x01, 0xa0, 0x14, 0x03, 0xa0, 0x11, 0x04, 0xa0, 0x00, 0x02, 0xa0, 0x12, 0x00};
// group and number of each effect: 1D 0C, 21 05 (the maintainer's pick; 31 00 is the voice "automatic"), 21 01
constexpr uint8_t MESSAGE[3][2] = {{0x1d, 0x0c}, {0x21, 0x05}, {0x21, 0x01}};
constexpr int EFFECT_PEAK = 7000;   // each is brought to this peak: the tune's is ~12000, its rms ~1800
}

void MenuSound::start(const std::string& dir) {
    std::string e;
    if (!board.load(dir, e)) { fprintf(stderr, "menu sounds: %s\n", e.c_str()); return; }
    taker = std::thread([this] { take_effects(); });
}

void MenuSound::stop() {
    leave = true;
    if (taker.joinable()) taker.join();
}

void MenuSound::take_effects() {
    std::vector<int16_t> pcm;
    // in short pieces: the 68000 core is shared with the game's board, under a lock
    auto run = [&](double seconds) {
        for (int n = int(seconds * RATE); n > 0 && !leave; n -= 441) board.run(std::min(n, 441), pcm);
    };
    board.start_alone(SETUP);
    run(1.75);
    for (int k = 0; k < EFFECTS && !leave; k++) {
        pcm.clear();
        for (uint8_t b : {uint8_t(0xa0), MESSAGE[k][0], MESSAGE[k][1]}) board.from_main(b);
        run(1.3);
        size_t first = 0, last = pcm.size();
        while (first < last && std::abs(int(pcm[first])) < 8) first++;
        while (last > first && std::abs(int(pcm[last - 1])) < 8) last--;
        first &= ~size_t(1);
        last = std::min(pcm.size(), (last + 1) & ~size_t(1));
        int peak = 1;
        for (size_t i = first; i < last; i++) peak = std::max(peak, std::abs(int(pcm[i])));
        for (size_t i = first; i < last; i++) effect[size_t(k)].push_back(int16_t(int(pcm[i]) * EFFECT_PEAK / peak));
    }
    if (!leave) ready = true;
}

void MenuSound::run(app::Shell& sh, int mode) {
    const bool heard = sh.has_audio && ready && (mode == app::MENU || mode == app::PAUSED);
    const int ask = asked.exchange(-1);
    if (!heard) { tune_on = false; playing = -1; return; }
    // the tune in the menus only, from its start each time; the pause menu has the effects
    const bool tune = mode == app::MENU;
    if (tune != tune_on) {
        sh.clear_audio();
        if (tune) {
            board.start_alone(SETUP);
            for (uint8_t b : {uint8_t(0xa0), uint8_t(0x10), uint8_t(TUNE)}) board.send(b);
        }
        tune_on = tune;
    }
    if (ask >= 0) {
        using Did = ui::FrontEnd::Did;
        const Did d = Did(ask);
        playing = d == Did::OPENED ? CHOOSE : d == Did::WENT_BACK ? BACK : MOVE;
        at = 0;
    }
    if (!tune && playing < 0) return;
    const int bytes = RATE * 4 * 8 / 100;   // ~80 ms kept queued
    const int queued = sh.audio_queued();
    if (queued >= bytes) return;
    const int n = (bytes - queued) / 4 + 64;
    buf.clear();
    if (tune) board.run(n, buf); else buf.assign(size_t(n) * 2, 0);
    const float g = tune_level, ge = effect_level;
    for (int16_t& v : buf) {
        float x = float(v) * g;
        if (playing >= 0) {
            const auto& e = effect[size_t(playing)];
            if (at < e.size()) x += float(e[at++]) * ge; else playing = -1;
        }
        v = int16_t(std::clamp(int(std::lround(x)), -32768, 32767));
    }
    sh.put_audio(buf);
}

} // namespace siren
