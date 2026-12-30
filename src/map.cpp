#include "internal.h"
#include <algorithm>
#include <cstdlib>

// Return a walkable neighbor. Check signed coordinates before narrowing them.
bool nextCell(const CCView &view, CCPos from, int direction, CCPos &to)
{
    // 依 Up、Right、Down、Left 的 enum 順序。畫面上的 y 往下增加。
    const int dx[] = {0, 1, 0, -1};
    const int dy[] = {-1, 0, 1, 0};
    int x = from.x + dx[direction];
    int y = from.y + dy[direction];
    if (x < 0 || y < 0 || x >= view.cfg.w || y >= view.cfg.h)
        return false;
    // 一維陣列按列存放。先確認 x、y 在邊界內，才用 row * width + column 讀取。
    if (view.wall[y * view.cfg.w + x])
        return false;
    to = {uint8_t(x), uint8_t(y)};
    return true;
}

// Test the whole old body, including the tail that might move this tick.
bool touchesSnake(const CCView &view, CCPos position)
{
    for (int i = 0; i < view.player.len; ++i)
    {
        if (view.player.body[i].x == position.x && view.player.body[i].y == position.y)
            return true;
    }
    return false;
}

// Return the food slot at a cell, or -1 if the cell has no pickup.
int foodIndex(const CCView &view, CCPos position)
{
    for (int i = 0; i < view.foodCount; ++i)
    {
        CCPos food = view.food[i].pos;
        if (food.x == position.x && food.y == position.y)
            return i;
    }
    return -1;
}

// Flood-fill from spawn. Moving bodies do not affect permanent connectivity.
static int countReachable(const CCView &view)
{
    bool seen[CC_N]{};
    CCPos queue[CC_N];
    queue[0] = view.player.body[0];
    int width = view.cfg.w;
    seen[queue[0].y * width + queue[0].x] = true;
    int count = 1;
    // BFS 用 i 讀取隊首，用 count 在尾端加入新格。兩者相遇時就搜完。
    for (int i = 0; i < count; ++i)
    {
        for (int direction = 0; direction < 4; ++direction)
        {
            CCPos next;
            if (!nextCell(view, queue[i], direction, next))
                continue;
            int index = next.y * width + next.x;
            if (!seen[index])
            {
                // 入隊時立即標記。同一格可能鄰接多個已找到的格，但是只入隊一次。
                seen[index] = true;
                queue[count++] = next;
            }
        }
    }
    return count;
}

// Try one wall at a time and undo any wall that splits the floor.
// Return the actual floor area for calculating food density.
int buildMap(CCView &view)
{
    int width = view.cfg.w;
    int height = view.cfg.h;
    int cells = width * height;
    int requested = cells * WallPercent / 100;
    // 狹窄或小地圖只嘗試放一個障礙，留出轉彎空間。
    if (width < 12 || height < 10)
        requested = 1;

    int floorCount = cells;
    for (int wall = 0; wall < requested; ++wall)
    {
        bool placed = false;
        for (int attempt = 0; attempt < 50; ++attempt)
        {
            int index = std::rand() % cells;
            int x = index % width;
            int y = index / width;
            // 出生列保留蛇身與頭前一格。
            if (view.wall[index] || (y == height / 3 && x <= StartLength))
                continue;
            view.wall[index] = 1;
            // 試放後應只少一個可達格。若少了更多，代表這面牆切斷了通路。
            if (countReachable(view) == floorCount - 1)
            {
                --floorCount;
                placed = true;
                break;
            }
            view.wall[index] = 0;
        }
        // 每面牆的嘗試有上限。找不到位置就保留目前已完成的地圖。
        if (!placed)
            break;
    }
    return floorCount;
}

// Divide the board into three columns and two rows of resource zones.
static int zone(CCConfig cfg, CCPos position)
{
    // 前半段取得欄 0..2，後半段把下半部的區域編號加 3。
    return 3 * position.x / cfg.w + 3 * (2 * position.y / cfg.h);
}

// Pick a least-populated nonempty zone, then a free square within it.
// Bounded scans also handle a nearly full board without random retry loops.
bool placeFood(CCGame &game, FoodKind kind)
{
    CCView &view = game.view;
    // counts 是已有食物格數，available 是還能放的格數。
    int counts[6]{};
    for (int i = 0; i < view.foodCount; ++i)
    {
        ++counts[zone(view.cfg, view.food[i].pos)];
    }
    CCPos candidates[CC_N];
    int available[6]{};
    int total = 0;
    for (int y = 0; y < view.cfg.h; ++y)
    {
        for (int x = 0; x < view.cfg.w; ++x)
        {
            CCPos pos{uint8_t(x), uint8_t(y)};
            if (view.wall[y * view.cfg.w + x] || touchesSnake(view, pos))
                continue;
            if (foodIndex(view, pos) >= 0)
                continue;
            candidates[total++] = pos;
            ++available[zone(view.cfg, pos)];
        }
    }
    if (total == 0 || view.foodCount >= game.foodLimit)
        return false;

    int choices[6];
    int choiceCount = 0;
    int fewest = CC_FOODS + 1;
    // 收集並列最少食物的區域。遇到更少的區域就丟掉先前的選項。
    for (int z = 0; z < 6; ++z)
    {
        if (available[z] == 0 || counts[z] > fewest)
            continue;
        if (counts[z] < fewest)
        {
            fewest = counts[z];
            choiceCount = 0;
        }
        choices[choiceCount++] = z;
    }
    int selected = choices[std::rand() % choiceCount];
    // 先抽區域，再抽該區域內第幾個空格。候選清單仍保留原本的掃描順序。
    int pick = std::rand() % available[selected];
    for (int i = 0; i < total; ++i)
    {
        if (zone(view.cfg, candidates[i]) != selected)
            continue;
        if (pick == 0)
        {
            view.food[view.foodCount++] = {candidates[i], kind};
            return true;
        }
        --pick;
    }
    return false;
}
