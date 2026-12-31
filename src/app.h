// Shared by the window, input and renderer only.
#pragma once
#include "cc.h"
#include <raylib.h>
#include <string>

enum
{
    ScreenWidth = 1080,
    ScreenHeight = 720
};
enum class Page
{
    Home,
    Setup,
    Help,
    Preview,
    Playing,
    Paused,
    Result
};

struct App
{
    Page page = Page::Home;
    int selected = 0;
    std::string fields[3] = {"28", "18", "10"};
    bool replaceText = true;
    int dragging = -1;
    std::string error;
    bool duel = false;
    bool ready[2]{};
    bool quit = false;
    CCGame game{};
    double elapsed = 0;
    Font font{};
    Texture2D landscape{}, title{}, mascot{};
};

int fieldMin(int index);
int fieldMax(int index);
Rectangle sliderArea(int index);
Rectangle buttonArea(Page page, int index);
int buttonCount(Page page);
const char *buttonTitle(Page page, int index);
void handleKey(App &app, int key);
void handleMouse(App &app, Vector2 mouse, bool moved, bool clicked, bool held);
void updateGame(App &app, double seconds);
void loadArt(App &app);
void unloadArt(App &app);
void draw_view(const CCView &view);
void drawApp(const App &app);
