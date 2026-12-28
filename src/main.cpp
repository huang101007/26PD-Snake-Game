#include "app.h"

// Open a window and draw the fixed starting position until the player exits.
int main()
{
    const int boardWidth = 12;
    const int boardHeight = 9;
    CCView view{};
    view.cfg = {boardWidth, boardHeight};
    view.player.len = StartLength;
    view.player.dir = CC_RIGHT;
    for (int i = 0; i < view.player.len; ++i)
    {
        view.player.body[i] = {uint8_t(2 - i), uint8_t(boardHeight / 3)};
    }

    InitWindow(ScreenWidth, ScreenHeight, "Coil Clash");
    if (!IsWindowReady())
        return 1;
    SetTargetFPS(60);
    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(GetColor(0x0b1030ff));
        draw_view(view);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
