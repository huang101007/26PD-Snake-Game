// Helpers shared by game.cpp and map.cpp.
#pragma once
#include "cc.h"

bool occupies(const CCPlayerView &player, CCPos position);
int foodIndex(const CCView &view, CCPos position);
int buildMap(CCView &view);
bool placeFood(CCGame &game, FoodKind kind, int preferred = -1);
void applyItem(CCPlayerView &view, ItemKind item);
bool nextCell(const CCView &view, CCPos from, int direction, CCPos &to);
bool chooseEscape(CCGame &game, int id);
void recoverFromHit(CCGame &game, int id);
bool relocate(CCGame &game, int id);
