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
bool occupies(const CCPlayerView &player, CCPos position)
{
    for (int i = 0; i < player.len; ++i)
    {
        if (player.body[i].x == position.x && player.body[i].y == position.y)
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
    queue[0] = view.player[0].body[0];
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

// Commit a rectangle and its rotated partner only if the floor stays connected.
int buildMap(CCView &view)
{
    int w = view.cfg.w, h = view.cfg.h;
    int floor = w * h;
    int remaining = w < 12 || h < 10 ? 1 : floor * WallPercent / 100;
    for (int attempt = 0; remaining && attempt < 50; ++attempt)
    {
        int a = 1 + std::rand() % 4, b = 1 + std::rand() % 4;
        int copies = remaining >= 2 ? 2 : 1;
        if (a * b * copies > remaining)
            a = b = 1;
        int x = std::rand() % (w - a + 1), y = std::rand() % (h - b + 1);
        int cells[32], n = 0;
        for (int j = y; j < y+b; ++j)
            for (int i = x; i < x+a; ++i)
                for (int k = 0; k < copies; ++k)
                {
                    int col = k ? w-1-i : i, row = k ? h-1-j : j;
                    int index = row*w + col;
                    if (view.wall[index] || (row == h/3 && col <= 3) ||
                        (view.cfg.duel && row == h-1-h/3 && col >= w-4))
                        continue;
                    cells[n++] = index;
                    view.wall[index] = 1;
                }
        if (n == a*b*copies && countReachable(view) == floor-n)
        {
            floor -= n;
            remaining -= n;
        }
        else
            while (n) view.wall[cells[--n]] = 0;
    }
    return floor;
}

// Divide the board into three columns and two rows of resource zones.
static int zone(CCConfig cfg, CCPos position)
{
    // 前半段取得欄 0..2，後半段把下半部的區域編號加 3。
    return 3 * position.x / cfg.w + 3 * (2 * position.y / cfg.h);
}

// Pick a least-populated nonempty zone, then a free square within it.
// Bounded scans also handle a nearly full board without random retry loops.
bool placeFood(CCGame &game, FoodKind kind, int preferred)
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
            if (view.wall[y * view.cfg.w + x] || occupies(view.player[0], pos) ||
                occupies(view.player[1], pos) ||
                (view.player[0].respawn && view.player[0].lastHead == pos) ||
                (view.player[1].respawn && view.player[1].lastHead == pos))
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
    int selected = preferred >= 0 && available[preferred] ? preferred : choices[std::rand() % choiceCount];
    // Keep opening crowns within a few moves of each spawn on large boards.
    if (preferred >= 0)
    {
        CCPos head = view.player[preferred == 5].body[0];
        CCPos nearby[CC_N];
        int count = 0;
        for (int i = 0; i < total; ++i)
        {
            CCPos pos = candidates[i];
            if (zone(view.cfg, pos) == selected &&
                std::abs(pos.x-head.x) + std::abs(pos.y-head.y) <= 5)
                nearby[count++] = pos;
        }
        if (count)
        {
            view.food[view.foodCount++] = {nearby[std::rand()%count], kind};
            return true;
        }
    }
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
