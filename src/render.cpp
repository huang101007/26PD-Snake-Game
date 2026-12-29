// Board drawing adapted from Coil Clash.
#include "app.h"
#include <algorithm>

// Draw the frame around the centered board.
static void panel(int x, int y, int w, int h, Color fill, Color border)
{
    DrawRectangle(x + 5, y, w - 10, h, border);
    DrawRectangle(x, y + 5, w, h - 10, border);
    DrawRectangle(x + 6, y + 2, w - 12, h - 4, fill);
    DrawRectangle(x + 2, y + 6, w - 4, h - 12, fill);
}

// Draw from the tail to the head. Eyes face the current direction.
static void drawSnake(const CCPlayerView &player, int left, int top, int size)
{
    Color color = GetColor(0x4dfad4ff);
    for (int i = player.len - 1; i >= 0; --i)
    {
        int x = left + player.body[i].x * size;
        int y = top + player.body[i].y * size;
        if (i > 0)
        {
            Color body = ColorLerp(color, GetColor(0x124571ff), 0.58f * i / player.len);
            DrawRectangle(x + 1, y + 1, size - 2, size - 2, body);
            DrawRectangle(x + 2, y + 2, size - 4, size / 7, Fade(WHITE, .25f));
            continue;
        }
        int cx = x + size / 2;
        int cy = y + size / 2;
        DrawCircle(cx, cy, size * .49f, color);
        const int dx[] = {0, 1, 0, -1};
        const int dy[] = {-1, 0, 1, 0};
        for (int side : {-1, 1})
        {
            int ex = cx + (dx[player.dir] - side * dy[player.dir]) * size / 6;
            int ey = cy + (dy[player.dir] + side * dx[player.dir]) * size / 6;
            DrawCircle(ex, ey, size * .085f, GetColor(0x0b1430ff));
        }
    }
}

// 用 Raylib 基本圖形畫普通食物，無需額外圖片。
static void drawFood(const CCView &view, int left, int top, int size)
{
    for (int i = 0; i < view.foodCount; ++i)
    {
        CCPos food = view.food[i];
        int x = left + food.x * size;
        int y = top + food.y * size;
        DrawCircle(x + size / 2, y + size / 2, size * .33f, GetColor(0xff547cff));
        DrawCircle(x + size * 2 / 5, y + size * 2 / 5, size * .10f, GetColor(0xffdaceff));
        DrawRectangle(x + size / 2, y + 1, size / 4, size / 6, GetColor(0x7dffaeff));
    }
}

static void drawStatus(const CCView &view)
{
    const char *score = TextFormat("Score %d / %d", view.score, view.cfg.target);
    DrawText(score, (ScreenWidth - MeasureText(score, 28)) / 2, 40, 28, RAYWHITE);

    const char *status = "WASD / Arrows to turn   |   ESC to quit";
    Color color = RAYWHITE;
    if (view.phase == CC_COUNTDOWN)
    {
        int seconds = (view.countdown + CC_HZ - 1) / CC_HZ;
        status = TextFormat("Starting in %d", seconds);
        color = GOLD;
    }
    else if (view.phase == CC_END && view.score >= view.cfg.target)
    {
        status = "You win!   |   ENTER to play again";
        color = GOLD;
    }
    else if (view.phase == CC_END)
    {
        const char *reason = "Hit the board edge";
        if (view.collision == CC_WALL)
            reason = "Hit an obstacle";
        else if (view.collision == CC_BODY)
            reason = "Hit your own body";
        status = TextFormat("%s   |   ENTER to retry", reason);
        color = ORANGE;
    }
    DrawText(status, (ScreenWidth - MeasureText(status, 22)) / 2, 664, 22, color);
}

// Choose one cell size for both axes to keep the tiles square.
void draw_view(const CCView &view)
{
    int size = std::min(996 / view.cfg.w, 520 / view.cfg.h);
    int width = size * view.cfg.w;
    int height = size * view.cfg.h;
    int left = (ScreenWidth - width) / 2;
    int top = 370 - height / 2;
    panel(left - 8, top - 8, width + 16, height + 16, GetColor(0x10132bff), GetColor(0x6667a1ff));
    for (int row = 0; row < view.cfg.h; ++row)
    {
        for (int col = 0; col < view.cfg.w; ++col)
        {
            int x = left + col * size, y = top + row * size;
            Color tile = GetColor((row + col) % 2 ? 0x1b2142ff : 0x1e2549ff);
            DrawRectangle(x, y, size - 1, size - 1, tile);
            if (view.wall[row * view.cfg.w + col])
                DrawRectangle(x + 1, y + 1, size - 3, size - 3, GetColor(0x606889ff));
        }
    }
    drawFood(view, left, top, size);
    drawSnake(view.player, left, top, size);
    drawStatus(view);
}
