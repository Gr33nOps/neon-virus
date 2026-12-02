#include "Game.h"
#include <cstdlib>
#include <ctime>

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    nv::Game game;
    game.run();
    return 0;
}
