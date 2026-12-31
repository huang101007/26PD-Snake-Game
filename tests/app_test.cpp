#include "app.h"
#include <cassert>
#include <cstdio>

int main()
{
    App app;
    handleKey(app, KEY_DOWN);
    handleKey(app, KEY_ENTER);
    assert(app.duel && app.page == Page::Setup);
    handleKey(app, KEY_DELETE);
    handleKey(app, KEY_ENTER);
    assert(!app.error.empty() && app.page == Page::Setup);
    handleMouse(app, {679,240}, true, true, true);
    assert(app.fields[0] == "60");
    handleKey(app, KEY_TWO);
    handleKey(app, KEY_EIGHT);
    handleKey(app, KEY_ENTER);
    for (int round = 0; round < 3; ++round)
    {
        assert(app.page == Page::Preview && !app.ready[0] && !app.ready[1]);
        assert(app.game.view.cfg.w == 28 && !app.game.tick);
        handleKey(app, KEY_UP);
        assert(app.page == Page::Preview && app.ready[1]);
        handleKey(app, KEY_W);
        assert(app.page == Page::Playing);
        updateGame(app, 3);
        handleKey(app, KEY_SPACE);
        assert(app.page == Page::Playing);
        handleKey(app, KEY_S);
        handleKey(app, KEY_UP);
        assert(app.game.motion[0].turns[0] == CC_DOWN && app.game.motion[1].turns[0] == CC_UP);
        handleKey(app, KEY_ESCAPE);
        updateGame(app, 0.1);
        assert(app.page == Page::Paused && app.game.tick == 186);
        handleKey(app, KEY_ESCAPE);
        auto &v = app.game.view;
        v.player[round%2].score = v.cfg.target;
        updateGame(app, 0.05);
        assert(app.page == Page::Result && v.winner == round%2+1);
        handleKey(app, KEY_ENTER);
    }
    std::puts("PASS: settings, ready, controls, live exit menu and three rematch cycles");
}
