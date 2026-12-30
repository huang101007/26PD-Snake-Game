// All drawing uses snapshots or UI state.
#include "app.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

// Load art relative to the executable, including when launched from a shortcut.
void loadArt(App &app)
{
    std::string folder = std::string(GetApplicationDirectory()) + "assets/";
    app.landscape = LoadTexture((folder + "valley.png").c_str());
    app.mascot = LoadTexture((folder + "snake.png").c_str());
    app.title = LoadTexture((folder + "title.png").c_str());
    app.font = LoadFontEx("C:/Windows/Fonts/segoeuib.ttf", 48, nullptr, 0);
    if (!app.font.texture.id)
        app.font = GetFontDefault();
    if (app.font.texture.id != GetFontDefault().texture.id)
    {
        SetTextureFilter(app.font.texture, TEXTURE_FILTER_BILINEAR);
    }
}

void unloadArt(App &app)
{
    UnloadTexture(app.mascot);
    UnloadTexture(app.title);
    UnloadTexture(app.landscape);
    if (app.font.texture.id != GetFontDefault().texture.id)
        UnloadFont(app.font);
}

// Center one line at the given screen coordinates.
static void label(Font font, const char *text, int x, int y, int size, Color color)
{
    Vector2 extent = MeasureTextEx(font, text, float(size), 1);
    Vector2 origin = {std::round(x - extent.x / 2), std::round(y - extent.y / 2)};
    DrawTextEx(font, text, origin, float(size), 1, color);
}

// Draw the frame around the centered board.
static void panel(int x, int y, int w, int h, Color fill, Color border)
{
    DrawRectangle(x + 5, y, w - 10, h, border);
    DrawRectangle(x, y + 5, w, h - 10, border);
    DrawRectangle(x + 6, y + 2, w - 12, h - 4, fill);
    DrawRectangle(x + 2, y + 6, w - 4, h - 12, fill);
}

// Draw from the tail to the head. Eyes face the current direction.
static void drawSnake(const CCView &view, int left, int top, int size)
{
    const CCPlayerView &player = view.player;
    bool flash = view.protectTicks > 0 && (view.protectTicks / 5) % 2 == 0;
    Color color = flash ? RAYWHITE : GetColor(0x4dfad4ff);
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
        if (view.shield)
            DrawCircle(cx, cy, size * .62f, GOLD);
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

// Draw apples and question boxes using Raylib shapes.
static void drawFood(const CCView &view, int left, int top, int size)
{
    for (int i = 0; i < view.foodCount; ++i)
    {
        CCPos food = view.food[i].pos;
        int x = left + food.x * size;
        int y = top + food.y * size;
        if (view.food[i].kind == CC_CACHE)
        {
            DrawRectangle(x + 1, y + 1, size - 2, size - 2, GetColor(0xffbd47ff));
            DrawRectangle(x + 1, y + 1, size - 2, size / 6, GetColor(0xffea95ff));
            int fontSize = std::max(10, size * 4 / 5);
            DrawText("?", x + (size - MeasureText("?", fontSize)) / 2,
                     y + (size - fontSize) / 2, fontSize, GetColor(0x332345ff));
            continue;
        }
        DrawCircle(x + size / 2, y + size / 2, size * .33f, GetColor(0xff547cff));
        DrawCircle(x + size * 2 / 5, y + size * 2 / 5, size * .10f, GetColor(0xffdaceff));
        DrawRectangle(x + size / 2, y + 1, size / 4, size / 6, GetColor(0x7dffaeff));
    }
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
    drawSnake(view, left, top, size);
}

// Score and snake length come from the same read-only round view.
static void drawHud(const App &app)
{
    const CCView &view = app.game.view;
    Color mint = GetColor(0x55ffceff);
    panel(34, 16, 1012, 70, GetColor(0x10132bff), GetColor(0x47497aff));
    label(app.font, TextFormat("Food   %d / %d", view.score, view.cfg.target), 200, 39, 23, WHITE);
    DrawRectangle(128, 60, 144, 7, GetColor(0x353d65ff));
    DrawRectangle(128, 60, 144 * view.score / view.cfg.target, 7, mint);
    label(app.font, TextFormat("Length   %d", view.player.len), 375, 50, 23, WHITE);
    if (view.shield)
        label(app.font, "Shield", 520, 50, 22, GOLD);
    if (view.boostTicks > 0)
    {
        int remaining = (view.boostTicks + CC_HZ - 1) / CC_HZ;
        label(app.font, TextFormat("%d cells/s   %ds", BoostSpeed, remaining), 660, 50, 22, mint);
    }
    if (app.page == Page::Preview)
        label(app.font, TextFormat("Map   %d x %d", view.cfg.w, view.cfg.h), 910, 48, 24, mint);
    else if (view.phase == CC_COUNTDOWN)
    {
        int remaining = (view.countdown + CC_HZ - 1) / CC_HZ;
        label(app.font, TextFormat("Ready in %d", remaining), 910, 48, 28, GOLD);
    }
    else if (view.protectTicks > 0)
    {
        label(app.font, "Shield broken!", 910, 36, 23, GOLD);
        int remaining = (view.protectTicks + CC_HZ - 1) / CC_HZ;
        label(app.font, TextFormat("Protected %ds", remaining), 910, 63, 19, WHITE);
    }
    else if (view.lastItem == CC_SHIELD)
        label(app.font, "Extra Life", 910, 48, 23, GOLD);
    else if (view.lastItem == CC_SPEED)
        label(app.font, "Speed Booster", 910, 48, 23, GOLD);
    else if (view.lastItem == CC_SHRINK)
        label(app.font, "Size Reducer", 910, 48, 23, GOLD);
}

static void drawSetup(const App &app)
{
    const char *names[] = {"Width", "Height", "Target Foods"};
    Color mint = GetColor(0x55ffceff);
    label(app.font, "Classic", 540, 155, 49, WHITE);
    for (int i = 0; i < 3; ++i)
    {
        Rectangle bar = sliderArea(i);
        int y = int(bar.y) + 22;
        Color accent = app.selected == i ? mint : GetColor(0xb7bce0ff);
        label(app.font, names[i], 345, y - 9, 25, accent);
        label(app.font, TextFormat("%d - %d", fieldMin(i), fieldMax(i)), 345, y + 17, 17, WHITE);
        int value = std::atoi(app.fields[i].c_str());
        int length = int(bar.width) * (std::clamp(value, fieldMin(i), fieldMax(i)) - fieldMin(i)) / (fieldMax(i) - fieldMin(i));
        DrawRectangle(int(bar.x), y - 3, int(bar.width), 6, GetColor(0x40496bff));
        DrawRectangle(int(bar.x), y - 3, length, 6, accent);
        DrawRectangle(int(bar.x) + length - 6, y - 11, 12, 22, accent);
        panel(715, y - 22, 85, 44, GetColor(0x151d3aff), accent);
        label(app.font, app.fields[i].c_str(), 757, y, 27, WHITE);
    }
    label(app.font, app.error.c_str(), 540, 488, 21, GetColor(0xff969bff));
}

static void drawHelp(const App &app)
{
    label(app.font, "How to Play", 540, 154, 45, WHITE);
    label(app.font, "Use WASD or the arrow keys to turn.", 540, 224, 24, WHITE);
    label(app.font, "Eat the target number of foods to win.", 540, 263, 24, WHITE);
    label(app.font, "Avoid the edges, rocks and your own tail.", 540, 302, 24, WHITE);
    label(app.font, "A ? box counts as food and gives one random item.", 540, 353, 21, GOLD);
    label(app.font, TextFormat("Speed Booster     %d cells per second for %ds", BoostSpeed, BoostTicks / CC_HZ), 540, 392, 21, WHITE);
    label(app.font, TextFormat("Size Reducer     Lose %d segments after growth", ShrinkAmount),
          540, 424, 21, WHITE);
    label(app.font, TextFormat("Extra Life     Block one hit and flash for %ds", ProtectionTicks / CC_HZ), 540, 456, 21, WHITE);
    label(app.font, "Press Space to pause or resume.", 540, 497, 20, SKYBLUE);
}

// Draw menu choices last so the same focus works for mouse and keyboard.
static void drawButtons(const App &app)
{
    for (int i = 0; i < buttonCount(app.page); ++i)
    {
        Rectangle box = buttonArea(app.page, i);
        bool active = app.page == Page::Setup || i == app.selected;
        Color fill = GetColor(active ? 0x53fbcaff : 0x151934ff);
        Color edge = GetColor(active ? 0xaeffdbff : 0x7776a6ff);
        Color text = GetColor(active ? 0x0c1932ff : 0xf8f3f9ff);
        int y = int(box.y);
        panel(380, y + 5, 320, 54, GetColor(0x090d22ff), GetColor(0x090d22ff));
        panel(380, y, 320, 54, fill, edge);
        if (active)
            DrawTriangle({408, float(y + 19)}, {408, float(y + 35)}, {418, float(y + 27)}, text);
        label(app.font, buttonTitle(app.page, i), 540, y + 26, 27, text);
    }
}

void drawApp(const App &app)
{
    ClearBackground(GetColor(0x0b1030ff));
    DrawTextureEx(app.landscape, {0, 0}, 0, 3, WHITE);
    const char *hint = "";
    if (app.page == Page::Home)
    {
        DrawTextureEx(app.title, {108, 110}, 0, 3, WHITE);
        float bob = float(std::round(3 * std::sin(GetTime() * 2)));
        DrawTextureEx(app.mascot, {459, 58 + bob}, 0, 6, WHITE);
        hint = "W / S   Select          Enter   Confirm";
    }
    else if (app.page == Page::Setup || app.page == Page::Help)
    {
        panel(211, 95, 658, 520, GetColor(0x10132bff), GetColor(0x676a9fff));
        if (app.page == Page::Setup)
        {
            drawSetup(app);
            hint = "Tab   Next field       Type or drag to edit       Esc   Back";
        }
        else
        {
            drawHelp(app);
            hint = "Esc   Back";
        }
    }
    else
    {
        DrawRectangle(0, 0, ScreenWidth, ScreenHeight, GetColor(0x080b20b0));
        draw_view(app.game.view);
        drawHud(app);
        hint = "WASD / Arrows   Turn           Space / Esc   Pause";
        if (app.page == Page::Preview)
        {
            label(app.font, "Esc   Edit settings", 212, 672, 22, WHITE);
            hint = "";
        }
        if (app.page == Page::Paused || app.page == Page::Result)
        {
            DrawRectangle(0, 95, ScreenWidth, 550, GetColor(0x050a1a99));
            panel(318, 190, 444, 360, GetColor(0x10132bff), GetColor(0x7879afff));
            bool won = app.page == Page::Result && app.game.view.score >= app.game.view.cfg.target;
            const char *title = won ? "You Win!" : "Game Over";
            if (app.page == Page::Paused)
                title = "Paused";
            label(app.font, title, 540, 252, 52, won ? GOLD : WHITE);
            if (app.page == Page::Result && !won)
            {
                const char *reason = "Hit the board edge";
                if (app.game.view.collision == CC_WALL)
                    reason = "Hit an obstacle";
                if (app.game.view.collision == CC_BODY)
                    reason = "Hit your own body";
                label(app.font, reason, 540, 290, 20, LIGHTGRAY);
            }
            hint = "W / S   Select          Enter   Confirm";
        }
    }
    label(app.font, hint, 540, 672, 21, GetColor(0xd6daf4ff));
    drawButtons(app);
}
