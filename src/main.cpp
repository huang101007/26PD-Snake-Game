#include "app.h"

// The window owns one App. Only updateGame advances simulation time.
int main()
{
    // 來自Raylib的功能
    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(ScreenWidth, ScreenHeight, "Coil Clash");
    if (!IsWindowReady())
        return 1;
    SetExitKey(KEY_NULL);
    SetTargetFPS(CC_HZ);
    App app;
    loadArt(app);

    // 核心控制循環
    while (!WindowShouldClose() && !app.quit)
    {
        bool wasPlaying = app.page == Page::Playing || (app.duel && app.page == Page::Paused);
        int key = GetKeyPressed();
        while (key != 0)
        {
            handleKey(app, key);
            key = GetKeyPressed();
        }
        Vector2 delta = GetMouseDelta();
        handleMouse(app, GetMousePosition(), delta.x != 0 || delta.y != 0,
                    IsMouseButtonPressed(MOUSE_BUTTON_LEFT), IsMouseButtonDown(MOUSE_BUTTON_LEFT));
        if (wasPlaying)
            updateGame(app, GetFrameTime());

        pollRoom(app, GetTime());

        BeginDrawing();
        drawApp(app);
        EndDrawing();
    }
    closeRoom(app);
    unloadArt(app);
    CloseWindow();
    return 0;
}
