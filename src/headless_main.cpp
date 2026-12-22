// Siren603's headless tool (app::headless). Our code (MIT).
#include "game_module.h"

int main(int argc, char** argv) {
    siren::Module& game = *new siren::Module;
    return app::headless(game, argc, argv);
}
