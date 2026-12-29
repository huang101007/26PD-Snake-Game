// Helpers shared by game.cpp and map.cpp.
#pragma once
#include "cc.h"

bool touchesSnake(const CCView &view, CCPos position);
int foodIndex(const CCView &view, CCPos position);
int buildMap(CCView &view);
bool placeFood(CCGame &game);
