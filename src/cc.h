// 定義遊戲資料
#pragma once
#include <stdint.h>

enum
{
    CC_W = 60,
    CC_H = 40,
    CC_N = CC_W * CC_H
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
    StartLength = 3
};

struct CCPos
{
    uint8_t x, y;
};

struct CCConfig
{
    uint8_t w, h;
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
};
