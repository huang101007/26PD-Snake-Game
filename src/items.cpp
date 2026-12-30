#include "internal.h"
#include <algorithm>

// 吃箱子時已加分並成長一格。道具只調整目前的狀態。
void applyItem(CCView &view, ItemKind item)
{
    view.lastItem = item;
    view.itemTicks = ItemNoticeTicks;
    switch (item)
    {
    case CC_NO_ITEM:
        break;
    case CC_SPEED:
        // Repeated boosts refresh the timer without increasing the speed.
        view.boostTicks = BoostTicks;
        break;
    case CC_SHRINK:
        // 縮短有效長度後，陣列尾端的舊座標就不會參與繪圖或碰撞。
        view.player.len = std::max(int(StartLength), view.player.len - ShrinkAmount);
        break;
    case CC_SHIELD:
        // Extra Life is a single shield. Picking it up again cannot stack it.
        view.shield = true;
        break;
    }
}

// Try the requested direction, then left and right. If a requested turn was
// blocked too, the opposite side may be the only exit. Never enter the neck.
bool chooseEscape(CCGame &game)
{
    // 方向按順時針編號。偏移量 3 是左轉，1 是右轉，2 是反方向。
    for (int offset : {0, 3, 1, 2})
    {
        int direction = (game.view.player.dir + offset) % 4;
        CCPos next;
        if (nextCell(game.view, game.view.player.body[0], direction, next) && !touchesSnake(game.view, next))
        {
            // 自動改向後，舊佇列中的方向是依原路線驗證的，需要清掉。
            if (offset != 0)
                game.turnCount = 0;
            game.view.player.dir = direction;
            return true;
        }
    }
    return false;
}

// Build a replacement body from a candidate head. Reserve its forward exit,
// extend backwards and bend around obstacles without revisiting any cell.
static int traceBody(const CCGame &game, CCPos head, int direction, CCPos body[])
{
    CCPos exit;
    if (!nextCell(game.view, head, direction, exit) || foodIndex(game.view, head) >= 0)
        return 0;
    bool used[CC_N]{};
    int width = game.view.cfg.w;
    // 預留頭前面的出口，避免稍後排蛇身時把出口占滿。
    used[exit.y * width + exit.x] = true;
    body[0] = head;
    int count = 1;
    int back = (direction + 2) % 4;
    // 從頭往尾延伸。每一步依序試直走、右轉、左轉，卡住就回傳目前長度。
    while (count < game.view.player.len)
    {
        CCPos last = body[count - 1];
        used[last.y * width + last.x] = true;
        bool extended = false;
        for (int offset : {0, 1, 3})
        {
            CCPos next;
            int turn = (back + offset) % 4;
            if (!nextCell(game.view, last, turn, next))
                continue;
            if (used[next.y * width + next.x] || foodIndex(game.view, next) >= 0)
                continue;
            body[count++] = next;
            back = turn;
            extended = true;
            break;
        }
        if (!extended)
            break;
    }
    return count;
}

// Flood-fill from the trapped head, keeping the nearest longest valid layout.
// The moving body is replaced, so only walls and pickups constrain placement.
static void relocate(CCGame &game)
{
    CCPos queue[CC_N];
    bool seen[CC_N]{};
    int width = game.view.cfg.w;
    queue[0] = game.view.player.body[0];
    seen[queue[0].y * width + queue[0].x] = true;
    int count = 1;
    int best = 0;
    // BFS 先看離原頭近的格。對每個候選位置試四種朝向。
    for (int i = 0; i < count; ++i)
    {
        for (int direction = 0; direction < 4; ++direction)
        {
            CCPos next;
            if (!nextCell(game.view, queue[i], direction, next))
                continue;
            int index = next.y * width + next.x;
            if (!seen[index])
            {
                seen[index] = true;
                queue[count++] = next;
            }
            CCPos body[CC_N];
            int length = traceBody(game, queue[i], direction, body);
            // 找到完整長度就結束。若只找到較短的布局，保留目前最長且至少三格的一條。
            if (length >= StartLength && length > best)
            {
                best = length;
                std::copy_n(body, best, game.view.player.body);
                game.view.player.dir = direction;
                if (best == game.view.player.len)
                    return;
            }
        }
    }
    if (best >= StartLength)
        game.view.player.len = best;
}

// Cancel a protected collision. Wait until the next move for a player turn.
// A trapped head cannot steer out, so relocate it immediately without scoring.
void recoverFromHit(CCGame &game)
{
    // 有盾時才啟動新一輪保護。保護期內再撞到障礙不會刷新計時。
    if (game.view.shield)
    {
        game.view.shield = false;
        game.view.protectTicks = ProtectionTicks;
    }
    for (int direction = 0; direction < 4; ++direction)
    {
        CCPos next;
        if (nextCell(game.view, game.view.player.body[0], direction, next) && !touchesSnake(game.view, next))
        {
            // 保留原地，等下一次 move 先採用玩家輸入，再由 chooseEscape 檢查。
            game.reroute = true;
            return;
        }
    }
    game.turnCount = 0;
    game.reroute = false;
    relocate(game);
}
