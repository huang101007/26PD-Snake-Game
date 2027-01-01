#include "internal.h"
#include <algorithm>
#include <cstdlib>

static void spawn(CCView &v)
{
    for (int id = 0; id <= v.cfg.duel; ++id)
    {
        auto &p = v.player[id];
        int score = p.score, deaths = p.deaths;
        p = {};
        p.score = score;
        p.deaths = deaths;
        p.len = StartLength;
        p.dir = id ? CC_LEFT : CC_RIGHT;
        for (int i = 0; i < StartLength; ++i)
            p.body[i] = {uint8_t(id ? v.cfg.w-3+i : 2-i),
                         uint8_t(id ? v.cfg.h-1-v.cfg.h/3 : v.cfg.h/3)};
    }
    v.phase = CC_COUNTDOWN;
    v.countdown = StartSeconds * CC_HZ;
}

static void stock(CCGame &g)
{
    auto &v = g.view;
    v.foodCount = g.waiting = 0;
    if (v.cfg.duel)
    {
        placeFood(g, CC_CROWN, 0);
        placeFood(g, CC_CROWN, 5);
    }
    placeFood(g, CC_CACHE);
    while (v.foodCount < g.foodLimit)
        if (!placeFood(g, v.cfg.duel ? CC_CROWN : CC_NORMAL)) break;
}

bool cc_reset(CCGame &g, CCConfig cfg, unsigned seed)
{
    g = {};
    if (cfg.w < MinWidth || cfg.w > CC_W || cfg.h < MinHeight || cfg.h > CC_H ||
        cfg.target < MinTarget || cfg.target > MaxTarget)
        return false;
    cfg.seed = seed;
    g.view.cfg = cfg;
    spawn(g.view);
    std::srand(seed);
    g.floorCount = buildMap(g.view);
    if (!cfg.duel && cfg.target > g.floorCount - StartLength)
        return false;
    g.foodLimit = std::clamp((g.floorCount + CellsPerFood - 1) / CellsPerFood, 3, int(CC_FOODS));
    stock(g);
    return true;
}

bool cc_submit(CCGame &g, int direction, int id)
{
    if (id < 0 || id > g.view.cfg.duel || g.view.phase != CC_PLAY ||
        direction < CC_UP || direction > CC_LEFT || !g.view.player[id].len)
        return false;
    auto &m = g.motion[id];
    int previous = m.turnCount ? m.turns[m.turnCount-1] : g.view.player[id].dir;
    if (m.turnCount == 2 || direction % 2 == previous % 2)
        return false;
    m.turns[m.turnCount++] = uint8_t(direction);
    return true;
}

static void refill(CCGame &g, bool hadCrown)
{
    auto &v = g.view;
    int caches = 0;
    for (int i = 0; i < v.foodCount; ++i)
        caches += v.food[i].kind == CC_CACHE;
    while (g.waiting)
    {
        bool urgent = v.cfg.duel && caches == v.foodCount;
        if (urgent && hadCrown)
            return;
        if (!urgent && g.refillAt[0] > g.tick)
            return;
        FoodKind kind = v.cfg.duel ? CC_CROWN : CC_NORMAL;
        if (!urgent && caches < MaxCaches && std::rand()%100 < (v.cfg.duel ? 20 : CachePercent))
            kind = CC_CACHE;
        if (!placeFood(g, kind)) return;
        caches += kind == CC_CACHE;
        --g.waiting;
        for (int i = 0; i < g.waiting; ++i)
            g.refillAt[i] = g.refillAt[i+1];
    }
}

static bool overlaps(const CCPlayerView &a, const CCPlayerView &b)
{
    for (int i = 0; i < a.len; ++i)
        if (occupies(b, a.body[i])) return true;
    return false;
}

// Resolve simultaneous respawns in age order, alternating ties by tick.
static bool timers(CCGame &g)
{
    auto &v = g.view;
    int first = g.motion[0].diedAt == g.motion[1].diedAt ?
                int(g.tick % 2) : int(g.motion[1].diedAt < g.motion[0].diedAt);
    for (int id : {first, 1-first})
    {
        auto &p = v.player[id];
        auto &m = g.motion[id];
        if (p.boostTicks) --p.boostTicks;
        if (p.itemTicks && !--p.itemTicks) p.lastItem = CC_NO_ITEM;
        if (p.protectTicks && !--p.protectTicks)
        {
            m.reroute = false;
            if (overlaps(p, v.player[1-id]))
            {
                if (!relocate(g, id)) return false;
                m = {};
            }
        }
        if (p.respawn && !--p.respawn)
        {
            if (relocate(g, id))
            {
                m = {};
                p.protectTicks = 2 * CC_HZ;
            }
            else if (g.tick - m.diedAt >= 6 * CC_HZ)
                return false;
            else
                p.respawn = CC_HZ / 4;
        }
    }
    return true;
}

struct Intent
{
    bool moving;
    CCPos next;
    Collision hit;
};

static Intent propose(CCGame &g, int id)
{
    auto &v = g.view;
    auto &p = v.player[id];
    auto &m = g.motion[id];
    if (!p.len || p.protectTicks == 2 * CC_HZ) return {}; // Skip the respawn tick.
    m.movement += p.boostTicks ? BoostSpeed : NormalSpeed;
    if (m.movement < CC_HZ) return {};
    m.movement -= CC_HZ;
    if (m.turnCount)
    {
        p.dir = m.turns[0];
        m.turns[0] = m.turns[1];
        --m.turnCount;
    }
    if (m.reroute)
    {
        m.reroute = false;
        chooseEscape(g, id);
    }
    int x = p.body[0].x + (p.dir == CC_RIGHT) - (p.dir == CC_LEFT);
    int y = p.body[0].y + (p.dir == CC_DOWN) - (p.dir == CC_UP);
    if (x < 0 || y < 0 || x >= v.cfg.w || y >= v.cfg.h)
        return {true, {}, CC_BOUNDARY};
    CCPos next{uint8_t(x), uint8_t(y)};
    auto &other = v.player[1-id];
    Collision hit = CC_NO_HIT;
    if (v.wall[y*v.cfg.w+x]) hit = CC_WALL;
    else if (occupies(p, next) ||
             (!p.protectTicks && !other.protectTicks && occupies(other, next)))
        hit = CC_BODY;
    return {true, next, hit};
}

static void commit(CCGame &g, int id, Intent move)
{
    auto &v = g.view;
    auto &p = v.player[id];
    if (move.hit)
    {
        if (p.shield || p.protectTicks) return; // Recover after both commits.
        if (!v.cfg.duel)
        {
            v.collision = move.hit;
            v.phase = CC_END;
            return;
        }
        p.lastHead = p.body[0];
        p.len = p.boostTicks = p.itemTicks = 0;
        p.lastItem = CC_NO_ITEM;
        p.score = std::max(0, p.score-1);
        ++p.deaths;
        p.respawn = 3 * CC_HZ;
        g.motion[id] = {};
        g.motion[id].diedAt = g.tick;
        return;
    }
    if (!move.moving) return;
    int index = p.protectTicks ? -1 : foodIndex(v, move.next);
    if (index >= 0) ++p.len;
    for (int i = p.len-1; i > 0; --i)
        p.body[i] = p.body[i-1];
    p.body[0] = move.next;
    if (index < 0) return;
    FoodKind kind = v.food[index].kind;
    v.food[index] = v.food[--v.foodCount];
    if (!v.cfg.duel || kind == CC_CROWN) ++p.score;
    if (kind == CC_CACHE)
    {
        const ItemKind items[] = {CC_SPEED, CC_SHRINK, CC_SHIELD};
        applyItem(p, items[std::rand()%3]);
    }
    g.refillAt[g.waiting++] = g.tick + CC_HZ;
}

void cc_step(CCGame &g)
{
    auto &v = g.view;
    if (v.phase == CC_END) return;
    v.tick = ++g.tick;
    if (v.phase == CC_COUNTDOWN)
    {
        if (!--v.countdown) v.phase = CC_PLAY;
        return;
    }
    if (!timers(g))
    {
        spawn(v);
        g.motion[0] = g.motion[1] = {};
        stock(g);
        return;
    }

    auto &a = v.player[0];
    auto &b = v.player[1];
    // Old bodies still include both heads and tails, covering head swaps.
    Intent moves[] = {propose(g, 0), propose(g, 1)};
    if (moves[0].moving && moves[1].moving && !a.protectTicks && !b.protectTicks &&
        moves[0].hit != CC_BOUNDARY && moves[1].hit != CC_BOUNDARY &&
        moves[0].next == moves[1].next)
        moves[0].hit = moves[1].hit = CC_BODY;
    // A head-on impact also hits the facing snake between its movement ticks.
    if (a.len && b.len && !a.protectTicks && !b.protectTicks &&
        (a.dir + 2) % 4 == b.dir &&
        ((moves[0].hit == CC_BODY && moves[0].next == b.body[0]) ||
         (moves[1].hit == CC_BODY && moves[1].next == a.body[0])))
        moves[0].hit = moves[1].hit = CC_BODY;

    bool hadCrown = false;
    for (int i = 0; i < v.foodCount; ++i)
        hadCrown |= v.food[i].kind == CC_CROWN;
    for (int i = 0; i < 2; ++i)
        commit(g, i, moves[i]);
    for (int i = 0; i < 2; ++i)
        if (moves[i].hit && (v.player[i].shield || v.player[i].protectTicks))
            recoverFromHit(g, i);

    if (a.score >= v.cfg.target || b.score >= v.cfg.target ||
        (v.cfg.duel && !v.foodCount && a.len+b.len >= g.floorCount && !overlaps(a,b)))
    {
        v.phase = CC_END;
        v.winner = a.score == b.score ? 0 : a.score > b.score ? 1 : 2;
    }
    if (v.phase == CC_PLAY) refill(g, hadCrown);
}
