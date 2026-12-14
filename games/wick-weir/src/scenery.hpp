#pragma once
#include "game.hpp"
#include "raylib.h"
namespace ww {
void buildScene(const Level& level);
void drawScene(const Game& game, Shader shader, float seconds);
void unloadScene();
}
