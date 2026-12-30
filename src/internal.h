// Helpers shared by game.cpp and map.cpp.
#pragma once
#include "cc.h"

bool touchesSnake(const CCView &view, CCPos position);
int foodIndex(const CCView &view, CCPos position);
int buildMap(CCView &view);
bool placeFood(CCGame &game, FoodKind kind);
void applyItem(CCView &view, ItemKind item);
bool nextCell(const CCView &view, CCPos from, int direction, CCPos &to);
bool chooseEscape(CCGame &game);
void recoverFromHit(CCGame &game);
