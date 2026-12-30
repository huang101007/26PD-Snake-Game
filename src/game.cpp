// Movement logic adapted from Coil Clash.
#include "internal.h"
#include <algorithm>
#include <cstdlib>

// 清除整局狀態，再使用 seed 產生障礙和第一批食物。
bool cc_reset(CCGame &game, CCConfig cfg, unsigned int seed)
{
    game = {};
    if (cfg.w < MinWidth || cfg.w > CC_W || cfg.h < MinHeight || cfg.h > CC_H ||
        cfg.target < MinTarget || cfg.target > MaxTarget)
        return false;

    CCView &view = game.view;
    view.cfg = cfg;
    view.phase = CC_COUNTDOWN;
    view.countdown = StartSeconds * CC_HZ;
    view.player.len = StartLength;
    view.player.dir = CC_RIGHT;

    int row = view.cfg.h / 3;
    for (int i = 0; i < view.player.len; ++i)
    {
        view.player.body[i] = {uint8_t(StartLength - 1 - i), uint8_t(row)};
    }
    std::srand(seed);
    int floorCount = buildMap(view);
    // 每吃一顆食物就多一格，目標不能超過可供成長的地板。
    if (cfg.target > floorCount - StartLength)
    {
        game = {};
        return false;
    }
    int limit = (floorCount + CellsPerFood - 1) / CellsPerFood;
    game.foodLimit = std::clamp(limit, 3, int(CC_FOODS));
    for (int i = 0; i < game.foodLimit; ++i)
    {
        if (!placeFood(game, i == 0 ? CC_CACHE : CC_NORMAL))
            break;
    }
    return true;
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
    if (touchesSnake(view, {uint8_t(x), uint8_t(y)}))
        return CC_BODY;
    return CC_NO_HIT;
}

// Remove the food, award one point, and schedule a refill while play continues.
static void collectFood(CCGame &game, int index)
{
    CCView &view = game.view;
    FoodKind kind = view.food[index].kind;
    view.food[index] = view.food[--view.foodCount];
    ++view.score;
    // A cache counts as one food even if the effect shortens the snake.
    if (kind == CC_CACHE)
    {
        const ItemKind items[] = {CC_SPEED, CC_SHRINK, CC_SHIELD};
        applyItem(view, items[std::rand() % 3]);
    }
    if (view.score >= view.cfg.target)
        view.phase = CC_END;
    else
        game.refillAt[game.waiting++] = game.tick + RefillSeconds * CC_HZ;
}

// 最早到期的補位排在索引 0。沒有空格時保留這筆，下一個 tick 再試。
static void refillFood(CCGame &game)
{
    while (game.waiting > 0 && game.refillAt[0] <= game.tick)
    {
        int caches = 0;
        for (int i = 0; i < game.view.foodCount; ++i)
        {
            if (game.view.food[i].kind == CC_CACHE)
                ++caches;
        }
        FoodKind kind = CC_NORMAL;
        if (caches < MaxCaches && std::rand() % 100 < CachePercent)
            kind = CC_CACHE;
        if (!placeFood(game, kind))
            return;
        --game.waiting;
        for (int i = 0; i < game.waiting; ++i)
            game.refillAt[i] = game.refillAt[i + 1];
    }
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

    // 先試玩家排好的方向。若仍有危險，才搜尋安全出口。
    if (game.reroute)
    {
        game.reroute = false;
        if (!chooseEscape(game))
        {
            recoverFromHit(game);
            return;
        }
    }
    const int dx[] = {0, 1, 0, -1};
    const int dy[] = {-1, 0, 1, 0};
    int x = player.body[0].x + dx[player.dir];
    int y = player.body[0].y + dy[player.dir];
    view.collision = checkCollision(view, x, y);
    if (view.collision != CC_NO_HIT)
    {
        if (view.shield || view.protectTicks > 0)
        {
            recoverFromHit(game);
            view.collision = CC_NO_HIT;
            return;
        }
        view.phase = CC_END;
        game.turnCount = 0;
        game.movement = 0;
        return;
    }

    CCPos next{uint8_t(x), uint8_t(y)};
    // 保護期內可通過食物格，但不拾取。
    int index = view.protectTicks > 0 ? -1 : foodIndex(view, next);
    // 吃到食物先加長，搬動時舊尾巴就會保留在新蛇身的最後一格。
    if (index >= 0)
        ++player.len;
    // Shift from tail to head so each segment can still read the old position.
    for (int i = player.len - 1; i > 0; --i)
        player.body[i] = player.body[i - 1];
    player.body[0] = next;
    if (index >= 0)
        collectFood(game, index);
}

// 固定每秒 60 個 tick。每 tick 累加 6，到 60 就走一格。
void cc_step(CCGame &game)
{
    if (game.view.phase == CC_END)
        return;
    ++game.tick;
    if (game.view.phase == CC_COUNTDOWN)
    {
        if (--game.view.countdown == 0)
            game.view.phase = CC_PLAY;
        return;
    }

    // 先扣舊計時器。這個 tick 吃到的新道具會保留完整時間。
    CCView &view = game.view;
    if (view.protectTicks > 0 && --view.protectTicks == 0)
        game.reroute = false;
    if (view.boostTicks > 0)
        --view.boostTicks;
    if (view.itemTicks > 0 && --view.itemTicks == 0)
        view.lastItem = CC_NO_ITEM;

    game.movement += view.boostTicks > 0 ? BoostSpeed : NormalSpeed;
    if (game.movement >= CC_HZ)
    {
        game.movement -= CC_HZ;
        advance(game);
    }
    if (game.view.phase == CC_PLAY)
        refillFood(game);
}
