// Window, input, rendering and LAN session state.
#pragma once
#include "cc.h"
#include <raylib.h>
#include <string>
#include <vector>

enum
{
    ScreenWidth = 1080,
    ScreenHeight = 720
};
enum class Page
{
    Home,
    Setup,
    Join,
    Help,
    Preview,
    Playing,
    Paused,
    Result
};

// Socket handles stay opaque here to keep Windows headers out of the renderer.
struct Room
{
    bool host = false, connecting = false, connected = false, started = false;
    bool hasSnapshot = false, rematch[2]{};
    uintptr_t listener = UINTPTR_MAX, peer = UINTPTR_MAX;
    uint32_t round = 0, seq = 0;
    double lastReceive = 0, lastPing = 0;
    std::vector<std::string> addresses;
    std::vector<uint8_t> incoming, outgoing;
};

struct App
{
    Room room;
    std::string ip = "127.0.0.1";
    bool hosting = false;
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

void showPage(App &app, Page page);
void newRound(App &app, bool preview);
void openRoom(App &app);
void closeRoom(App &app);
void pollRoom(App &app, double now);
void sendConfig(App &app);
void sendSnapshot(App &app);
void sendVote(App &app);
void sendTurn(App &app, int direction);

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
