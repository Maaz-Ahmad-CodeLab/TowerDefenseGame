#include "Game.h"

// ============================================================
//  main  –  entry point
//  All we do here is create the Game object and call run().
//  Everything else lives in Game, Enemy, Tower, WaveManager.
// ============================================================
int main() {
    Game game;
    game.run();
    return 0;
}