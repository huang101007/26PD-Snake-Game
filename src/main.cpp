#include "app.h"
#include <chrono>

// 用啟動新回合的時間當 seed，測試也可以直接傳入固定值。
static unsigned int roundSeed()
{
    return static_cast<unsigned int>(std::chrono::steady_clock::now().time_since_epoch().count());
}

// Map both control schemes to the same four directions.
static void handleTurn(CCGame &game, int key)
{
    switch (key)
    {
    case KEY_W:
    case KEY_UP:
        cc_submit(game, CC_UP);
        break;
    case KEY_D:
    case KEY_RIGHT:
        cc_submit(game, CC_RIGHT);
        break;
    case KEY_S:
    case KEY_DOWN:
        cc_submit(game, CC_DOWN);
        break;
    case KEY_A:
    case KEY_LEFT:
        cc_submit(game, CC_LEFT);
        break;
    }
}

int main()
{
    InitWindow(ScreenWidth, ScreenHeight, "Coil Clash");
    if (!IsWindowReady())
        return 1;
    SetTargetFPS(CC_HZ);
    CCGame game{};
    cc_reset(game, roundSeed());
    double elapsed = 0;
    while (!WindowShouldClose())
    {
        if (game.view.phase == CC_END && IsKeyPressed(KEY_ENTER))
        {
            cc_reset(game, roundSeed());
            elapsed = 0;
        }
        else if (game.view.phase != CC_END)
        {
            // Render frames can take different amounts of time. Keep partial ticks.
            elapsed += GetFrameTime() * CC_HZ;
        }
        for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed())
            handleTurn(game, key);
        while (elapsed >= 1 && game.view.phase != CC_END)
        {
            cc_step(game);
            elapsed -= 1;
        }

        BeginDrawing();
        ClearBackground(GetColor(0x0b1030ff));
        draw_view(game.view);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
