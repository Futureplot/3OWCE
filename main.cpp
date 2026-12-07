#include "owce/engine.h"
#include "game/game.h"

int main() {
    if (!Engine::Init(1280, 720, "Insider")) return 1;

    Game::Init();
    Engine::Run(Game::FixedUpdate, Game::FrameUpdate, Game::Draw);
    Game::Shutdown();
    Engine::Shutdown();

    return 0;
}