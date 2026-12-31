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
    RefillSeconds = 1,
    CachePercent = 25,
    MaxCaches = 2,
    BoostSpeed = 8,
    BoostTicks = 5 * CC_HZ,
    ShrinkAmount = 3,
    ItemNoticeTicks = 90,
    ProtectionTicks = CC_HZ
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

enum FoodKind { CC_NORMAL, CC_CACHE, CC_CROWN };
enum ItemKind { CC_NO_ITEM, CC_SPEED, CC_SHRINK, CC_SHIELD };

struct CCFood
{
    CCPos pos;
    FoodKind kind;
};

struct CCConfig
{
    uint8_t w, h;
    int target;
    bool duel = false;
};

struct CCPlayerView
{
    uint16_t len;
    CCPos body[CC_N];
    uint8_t dir;
    int score, deaths, respawn;
    CCPos lastHead;
    int boostTicks, itemTicks, protectTicks;
    ItemKind lastItem;
    bool shield;
};

struct CCView
{
    CCConfig cfg;
    CCPlayerView player[2];
    uint8_t wall[CC_N];
    RoundPhase phase;
    Collision collision;
    int countdown;
    int winner; // 0 for draw, otherwise 1 or 2
    CCFood food[CC_FOODS];
    int foodCount;
};

struct Motion
{
    uint8_t turns[2];
    int turnCount, movement;
    bool reroute;
    uint32_t diedAt;
};

struct CCGame
{
    CCView view;
    Motion motion[2];
    uint32_t tick;
    uint32_t refillAt[CC_FOODS];
    int waiting, foodLimit, floorCount;
};

inline bool operator==(CCPos a, CCPos b) { return a.x == b.x && a.y == b.y; }
bool cc_reset(CCGame &game, CCConfig cfg, unsigned int seed);
bool cc_submit(CCGame &game, int direction, int id = 0);
void cc_step(CCGame &game);
