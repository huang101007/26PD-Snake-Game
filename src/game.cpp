// Movement logic adapted from Coil Clash.
#include "cc.h"

// 清除上一局的蛇身、碰撞結果、倒數與方向佇列，重建固定地圖。
void cc_reset(CCGame &game)
{
    game = {};
    CCView &view = game.view;
    view.cfg = {12, 9};
    view.phase = CC_COUNTDOWN;
    view.countdown = StartSeconds * CC_HZ;
    view.player.len = StartLength;
    view.player.dir = CC_RIGHT;

    // 本階段用五格蛇，讓玩家在只有移動功能時也能轉彎撞到自己的身體。
    int row = view.cfg.h / 3;
    for (int i = 0; i < view.player.len; ++i)
    {
        view.player.body[i] = {uint8_t(StartLength - 1 - i), uint8_t(row)};
    }
    view.wall[row * view.cfg.w + 8] = 1;
}

// Compare with the last queued direction so two quick turns stay in order.
bool cc_submit(CCGame &game, int direction)
{
    if (game.view.phase != CC_PLAY || direction < CC_UP || direction > CC_LEFT ||
        game.turnCount == 2)
        return false;
    int previous = game.view.player.dir;
    if (game.turnCount > 0)
        previous = game.turns[game.turnCount - 1];

    // 方向按順時針編號，加 2 再取餘數就是反向。
    if (direction == previous || direction == (previous + 2) % 4)
        return false;
    game.turns[game.turnCount++] = uint8_t(direction);
    return true;
}

// 先用有號座標檢查邊界，再用 row * width + column 存取一維地圖。
static Collision checkCollision(const CCView &view, int x, int y)
{
    if (x < 0 || y < 0 || x >= view.cfg.w || y >= view.cfg.h)
        return CC_BOUNDARY;
    if (view.wall[y * view.cfg.w + x])
        return CC_WALL;

    // Check the old body before moving it. The current tail still counts.
    for (int i = 0; i < view.player.len; ++i)
    {
        CCPos segment = view.player.body[i];
        if (segment.x == x && segment.y == y)
            return CC_BODY;
    }
    return CC_NO_HIT;
}

// 每次走一格才消耗一筆 turn。碰撞時保留蛇身在最後的安全位置。
static void advance(CCGame &game)
{
    CCView &view = game.view;
    CCPlayerView &player = view.player;
    if (game.turnCount > 0)
    {
        player.dir = game.turns[0];
        game.turns[0] = game.turns[1];
        --game.turnCount;
    }

    const int dx[] = {0, 1, 0, -1};
    const int dy[] = {-1, 0, 1, 0};
    int x = player.body[0].x + dx[player.dir];
    int y = player.body[0].y + dy[player.dir];
    view.collision = checkCollision(view, x, y);
    if (view.collision != CC_NO_HIT)
    {
        view.phase = CC_END;
        game.turnCount = 0;
        game.movement = 0;
        return;
    }

    // Shift from tail to head so each segment can still read the old position.
    for (int i = player.len - 1; i > 0; --i)
        player.body[i] = player.body[i - 1];
    player.body[0] = {uint8_t(x), uint8_t(y)};
}

// 固定每秒 60 個 tick。每 tick 累加 6，到 60 就走一格。
void cc_step(CCGame &game)
{
    if (game.view.phase == CC_END)
        return;
    if (game.view.phase == CC_COUNTDOWN)
    {
        if (--game.view.countdown == 0)
            game.view.phase = CC_PLAY;
        return;
    }

    game.movement += NormalSpeed;
    if (game.movement >= CC_HZ)
    {
        game.movement -= CC_HZ;
        advance(game);
    }
}
