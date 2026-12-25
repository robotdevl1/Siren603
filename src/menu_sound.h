// The menus' sounds, from the game's own sound program and samples: a second
// sound board of ours (no main board) plays the game's start screen tune, and
// its short effects are played once at the start, kept, and mixed over the
// tune at a level of their own. The messages: TECHNICAL 3. Our code (MIT).
#pragma once
#include "core/app/game_module.h"
#include "core/sound/sound_board.h"
#include "core/ui/frontend.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

namespace siren {

class MenuSound {
public:
    ~MenuSound() { stop(); }
    // game thread, once: the board made and the effects taken, on a thread of its own (~1 s)
    void start(const std::string& dir);
    void stop();
    // main thread: the menus' last step (FrontEnd::did); the tune's level 0..1, the effects'
    void did(ui::FrontEnd::Did d) { asked = int(d); }
    void levels(float tune, float effects) { tune_level = tune; effect_level = effects; }
    // game thread, each loop
    void run(app::Shell& sh, int mode);

private:
    enum { MOVE, EFFECTS };   // choosing and Back are silent (the maintainer)
    static constexpr int TUNE = 0x09;   // the start screen's, after the coin; it loops
    void take_effects();

    m3::SoundBoard board;
    std::array<std::vector<int16_t>, EFFECTS> effect;
    std::thread taker;
    std::atomic<bool> ready{false}, leave{false};
    std::atomic<int> asked{-1};
    std::atomic<float> tune_level{0}, effect_level{0};
    bool tune_on = false;
    int playing = -1;        // the effect heard, from `at` on
    size_t at = 0;
    std::vector<int16_t> buf;
};

} // namespace siren
