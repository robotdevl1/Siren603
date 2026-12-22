// Siren603's window (app::run). Our code (MIT).
#include "game_module.h"
#include <SDL3/SDL_main.h>   // Windows: WinMain calls our main; Android: SDL's activity calls it

int main(int argc, char** argv) {
    siren::Module& game = *new siren::Module;   // never freed, as a game's (its threads may outlive run)
    return app::run(game, argc, argv);
}
