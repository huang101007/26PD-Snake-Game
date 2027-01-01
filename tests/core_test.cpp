#include "internal.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

static void run(CCGame &g, int ticks)
{
    while (ticks--) cc_step(g);
}

static void fixture(CCGame &g)
{
    assert(cc_reset(g, {9, 7, 3, true}, 42));
    std::fill_n(g.view.wall, CC_N, 0);
    g.view.foodCount = 0;
    run(g, 189);
}

static void snake(CCPlayerView &p, CCPos head, CCPos neck, CCPos tail, int dir)
{
    p.body[0] = head;
    p.body[1] = neck;
    p.body[2] = tail;
    p.dir = dir;
}

static void scenarios(int id)
{
    CCGame g{};
    auto &v = g.view;
    auto &a = v.player[id];
    auto &b = v.player[1-id];
    fixture(g);
    snake(a,{1,2},{0,2},{0,1},CC_RIGHT);
    snake(b,{3,2},{4,2},{4,1},CC_LEFT);
    v.food[v.foodCount++] = {{2,2}, CC_CROWN};
    a.score = 2;
    cc_step(g);
    assert(!a.len && !b.len && a.score == 1 && !b.score && v.foodCount == 1);
    assert(a.deaths == 1 && a.respawn == 180 && !cc_submit(g, CC_UP, id));
    run(g,180);
    assert(a.len == 3 && b.len == 3 && a.protectTicks == 120);
    for (int i = 0; i < a.len; ++i) assert(!occupies(b,a.body[i]));

    fixture(g);
    snake(a,{2,2},{1,2},{0,2},CC_RIGHT);
    snake(b,{3,2},{4,2},{5,2},CC_LEFT);
    a.shield = true;
    cc_step(g);
    assert(a.len == 3 && !a.shield && a.body[0].x == 2 && a.protectTicks == 60 && !b.len);

    fixture(g);
    snake(a,{2,2},{1,2},{0,2},CC_RIGHT);
    snake(b,{5,2},{4,2},{3,2},CC_RIGHT);
    cc_step(g);
    assert(!a.len && b.body[0].x == 6);

    fixture(g);
    a.score = b.score = 2;
    v.food[v.foodCount++] = {{3,2},CC_CROWN};
    v.food[v.foodCount++] = {{5,4},CC_CROWN};
    cc_step(g);
    assert(v.phase == CC_END && !v.winner && a.score == 3 && b.score == 3);

    for (int shields = 0; shields < 4; ++shields)
    {
        fixture(g);
        snake(a,{2,2},{1,2},{0,2},CC_RIGHT);
        snake(b,{3,2},{4,2},{5,2},CC_LEFT);
        a.shield = shields & 1;
        b.shield = shields & 2;
        g.motion[1-id].movement = 0;
        cc_step(g);
        assert(!a.shield && !b.shield);
        assert((shields & 1) ? a.len == 3 && a.protectTicks == 60 : !a.len && a.deaths == 1);
        assert((shields & 2) ? b.len == 3 && b.protectTicks == 60 : !b.len && b.deaths == 1);
    }

    // A side impact still hurts only the moving player.
    fixture(g);
    snake(a,{2,2},{1,2},{0,2},CC_RIGHT);
    snake(b,{3,2},{3,3},{3,4},CC_UP);
    g.motion[1-id].movement = 0;
    cc_step(g);
    assert(!a.len && b.len == 3);
    snake(b,{2,2},{1,2},{0,2},CC_RIGHT);
    for (int i = 0; i < 180; ++i)
    {
        g.motion[1-id].movement = 0;
        assert(!a.len);
        cc_step(g);
    }
    assert(a.len == 3 && a.body[0].x == 2 && a.body[0].y == 1 && a.protectTicks == 120);

    fixture(g);
    v.food[v.foodCount++] = {{3,2},CC_CROWN};
    v.food[v.foodCount++] = {{5,4},CC_CACHE};
    cc_step(g);
    assert(v.player[0].score == 1 && !v.player[1].score && !v.foodCount);
    cc_step(g);
    assert(v.foodCount == 1 && v.food[0].kind == CC_CROWN);

    // Both pickups stay on the board throughout protection.
    fixture(g);
    a.len = 0;
    snake(b,{2,6},{1,6},{0,6},CC_RIGHT);
    a.lastHead = {4,3};
    a.respawn = 1;
    cc_step(g);
    assert(a.protectTicks == 120 && a.dir == CC_UP);
    v.food[v.foodCount++] = {{4,2},CC_CROWN};
    v.food[v.foodCount++] = {{4,1},CC_CACHE};
    run(g,10);
    assert(!a.score && a.len == 3 && a.protectTicks == 110 && v.foodCount == 2);
    a.protectTicks = 45;
    run(g,10);
    assert(!a.score && a.lastItem == CC_NO_ITEM && a.protectTicks == 35 && v.foodCount == 2);
    a.protectTicks = 10;
    v.food[v.foodCount++] = {{4,0},CC_CROWN};
    run(g,10);
    assert(!a.protectTicks && a.score == 1 && a.len == 4 && v.foodCount == 2);

    fixture(g);
    a.shield = true;
    snake(a,{2,2},{1,2},{0,2},CC_RIGHT);
    v.wall[2*v.cfg.w+3] = 1;
    cc_step(g);
    assert(!a.shield && a.protectTicks == 60);
    v.food[v.foodCount++] = {{2,1},CC_CROWN};
    assert(cc_submit(g, CC_UP, id));
    run(g,10);
    assert(a.body[0].y == 1 && !a.score && a.len == 3 && a.protectTicks == 50 && v.foodCount == 1);
    v.food[v.foodCount++] = {{2,0},CC_CACHE};
    run(g,10);
    assert(a.lastItem == CC_NO_ITEM && !a.score && a.protectTicks == 40 && v.foodCount == 2);
    a.protectTicks = 10;
    assert(cc_submit(g, CC_RIGHT, id));
    v.food[v.foodCount++] = {{3,0},CC_CACHE};
    run(g,10);
    assert(!a.protectTicks && a.lastItem != CC_NO_ITEM && v.foodCount == 2);

    fixture(g);
    a.len = b.len = 0;
    a.respawn = b.respawn = 1;
    a.score = 2;
    g.motion[0].diedAt = g.motion[1].diedAt = g.tick-180;
    std::fill_n(v.wall, CC_N, 1);
    cc_step(g);
    assert(a.respawn == 15 && !a.len);
    run(g,180);
    assert(v.phase == CC_COUNTDOWN && a.len == 3 && b.len == 3 && a.score == 2);
}

int main()
{
    CCGame g{};
    auto &v = g.view;
    assert(cc_reset(g,{5,5,3,true},42));
    assert(v.countdown == 180 && !g.tick);
    v.foodCount = 0;
    std::fill_n(v.wall, CC_N, 0);
    run(g,189);
    assert(v.phase == CC_PLAY && v.player[0].body[0].x == 2 && v.player[1].body[0].x == 2);
    cc_step(g);
    assert(v.player[0].body[0].x == 3 && v.player[1].body[0].x == 1);
    scenarios(0);
    scenarios(1);
    assert(!cc_reset(g,{5,5,30,false},42));
    assert(cc_reset(g,{5,5,3,false},42));
    v.foodCount = 1;
    v.food[0] = {{3,1},CC_CACHE};
    run(g,190);
    assert(v.player[0].score == 1 && !v.player[1].len);
    for (int seed = 0; seed < 60; ++seed)
    {
        assert(cc_reset(g,{uint8_t(5+seed%56),uint8_t(5+seed%36),30,true},seed));
        int boxes = 0;
        for (int i = 0; i < v.foodCount; ++i)
        {
            boxes += v.food[i].kind == CC_CACHE;
            for (auto &p : v.player) assert(!occupies(p,v.food[i].pos));
        }
        assert(boxes == 1 && v.foodCount == g.foodLimit);
        for (int t = 0; t < 2000; ++t)
        {
            if (t%17 == 0) cc_submit(g,(t/17)%4, (t/34)%2);
            cc_step(g);
            assert(v.foodCount + g.waiting == g.foodLimit);
            for (auto &p : v.player)
                assert((p.len >= 3 && !p.respawn) || (!p.len && p.respawn));
        }
    }
    std::puts("PASS: Classic, duel scenarios in both orders, 60 simulated arenas");
}
