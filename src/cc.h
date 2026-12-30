// 定義遊戲資料
#pragma once
#include <stdint.h>

enum
{
    CC_W = 60,
    CC_H = 40,
    CC_N = CC_W * CC_H,
    CC_FOODS = 12
};
enum
{
    CC_UP = 0,
    CC_RIGHT = 1,
    CC_DOWN = 2,
    CC_LEFT = 3
};
enum
{
    StartLength = 3,
    CC_HZ = 60,
    NormalSpeed = 6,
    StartSeconds = 3,
    WallPercent = 6,
    CellsPerFood = 80,
    RefillSeconds = 1
};

enum
{
    MinWidth = 5,
    MinHeight = 5,
    MinTarget = 3,
    MaxTarget = 30
};

enum RoundPhase
{
    CC_COUNTDOWN,
    CC_PLAY,
    CC_END
};
enum Collision
{
    CC_NO_HIT,
    CC_BOUNDARY,
    CC_WALL,
    CC_BODY
};

struct CCPos
{
    uint8_t x, y;
};

struct CCConfig
{
    uint8_t w, h;
    int target;
};

struct CCPlayerView
{
    uint16_t len;
    CCPos body[CC_N];
    uint8_t dir;
};

// A view contains the board dimensions and the cells drawn this frame
struct CCView
{
    CCConfig cfg;
    CCPlayerView player;
    uint8_t wall[CC_N];
    RoundPhase phase;
    Collision collision;
    int countdown;
    int score;
    CCPos food[CC_FOODS];
    int foodCount;
};

// 畫面只讀 view，核心另外保存方向佇列與移動累加值。
struct CCGame
{
    CCView view;
    uint8_t turns[2];
    int turnCount;
    int movement;
    uint32_t tick;
    uint32_t refillAt[CC_FOODS];
    int waiting;
    int foodLimit;
};

bool cc_reset(CCGame &game, CCConfig cfg, unsigned int seed);
bool cc_submit(CCGame &game, int direction);
void cc_step(CCGame &game);
