#include "enemies.h"
#include <math.h>
#include <stddef.h>

static float ClampF(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float RandFloat(float lo, float hi)
{
    float t = (float)GetRandomValue(0, 10000) / 10000.0f;
    return lo + (hi - lo) * t;
}

static Vector2 RandomEdgePoint(float margin)
{
    float w = (float)GetScreenWidth();
    float h = (float)GetScreenHeight();
    int side = GetRandomValue(0, 3);

    switch (side) {
        case 0:  return (Vector2){ RandFloat(0.0f, w), -margin };
        case 1:  return (Vector2){ w + margin, RandFloat(0.0f, h) };
        case 2:  return (Vector2){ RandFloat(0.0f, w), h + margin };
        default: return (Vector2){ -margin, RandFloat(0.0f, h) };
    }
}

static float DistToRect(Vector2 p, Rectangle r)
{
    float dx = fmaxf(fmaxf(r.x - p.x, p.x - (r.x + r.width)), 0.0f);
    float dy = fmaxf(fmaxf(r.y - p.y, p.y - (r.y + r.height)), 0.0f);
    return sqrtf(dx * dx + dy * dy);
}

static void SpawnCircle(Enemies *e, Rectangle arena)
{
    Circle *c = NULL;
    for (int i = 0; i < MAX_CIRCLES; i++) {
        if (!e->items[i].active) {
            c = &e->items[i];
            break;
        }
    }
    if (c == NULL) return;

    float r = e->radius;
    Vector2 start = RandomEdgePoint(r);

    Vector2 target = { RandFloat(arena.x, arena.x + arena.width),
                       RandFloat(arena.y, arena.y + arena.height) };

    float dx = target.x - start.x;
    float dy = target.y - start.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) return;

    c->pos = start;
    c->vel = (Vector2){ dx / len * e->speed, dy / len * e->speed };
    c->radius = r;
    c->active = true;
    c->entered = false;
}

void EnemiesInit(Enemies *e)
{
    e->radius = CIRCLE_RADIUS;
    e->speed = CIRCLE_SPEED;
    e->spawnRate = ClampF(CIRCLE_SPAWN_RATE, MIN_SPAWN_RATE, MAX_SPAWN_RATE);
    EnemiesReset(e);
}

void EnemiesReset(Enemies *e)
{
    for (int i = 0; i < MAX_CIRCLES; i++)
        e->items[i].active = false;

    e->spawnTimer = 0.0f;
}

void EnemiesIncreaseSpawnRate(Enemies *e, float amount)
{
    e->spawnRate = ClampF(e->spawnRate + amount, MIN_SPAWN_RATE, MAX_SPAWN_RATE);
}

int EnemiesUpdate(Enemies *e, float dt, Rectangle arena, Rectangle player, bool *hit)
{
    int dodged = 0;
    *hit = false;

    float interval = 1.0f / e->spawnRate;

    e->spawnTimer += dt;
    while (e->spawnTimer >= interval) {
        e->spawnTimer -= interval;
        SpawnCircle(e, arena);
    }

    float w = (float)GetScreenWidth();
    float h = (float)GetScreenHeight();

    for (int i = 0; i < MAX_CIRCLES; i++) {
        Circle *c = &e->items[i];
        if (!c->active) continue;

        c->pos.x += c->vel.x * dt;
        c->pos.y += c->vel.y * dt;

        bool inside = c->pos.x > -c->radius && c->pos.x < w + c->radius &&
                      c->pos.y > -c->radius && c->pos.y < h + c->radius;

        if (inside) {
            c->entered = true;
        } else if (c->entered) {
            c->active = false;
            dodged++;
            continue;
        }

        if (CheckCollisionCircleRec(c->pos, c->radius, player))
            *hit = true;
    }

    return dodged;
}

void EnemiesDraw(const Enemies *e)
{
    for (int i = 0; i < MAX_CIRCLES; i++) {
        const Circle *c = &e->items[i];
        if (c->active)
            DrawCircleV(c->pos, c->radius, CIRCLE_COLOR);
    }
}

static void SpawnDiamond(Diamonds *d, Rectangle arena)
{
    Diamond *m = NULL;
    for (int i = 0; i < MAX_DIAMONDS; i++) {
        if (!d->items[i].active) {
            m = &d->items[i];
            break;
        }
    }
    if (m == NULL) return;

    float gap = RandFloat(d->stopGapMin, d->stopGapMax);

    Vector2 start = { 0 };
    bool found = false;
    for (int attempt = 0; attempt < 32; attempt++) {
        Vector2 candidate = RandomEdgePoint(d->size);
        if (DistToRect(candidate, arena) > gap) {
            start = candidate;
            found = true;
            break;
        }
    }
    if (!found) return;

    Vector2 target = { RandFloat(arena.x, arena.x + arena.width),
                       RandFloat(arena.y, arena.y + arena.height) };

    float dx = target.x - start.x;
    float dy = target.y - start.y;
    float total = sqrtf(dx * dx + dy * dy);
    if (total < 1.0f) return;

    Vector2 dir = { dx / total, dy / total };

    float lo = 0.0f;
    float hi = total;
    for (int i = 0; i < 24; i++) {
        float mid = (lo + hi) * 0.5f;
        Vector2 p = { start.x + dir.x * mid, start.y + dir.y * mid };
        if (DistToRect(p, arena) > gap)
            lo = mid;
        else
            hi = mid;
    }

    m->pos = start;
    m->dir = dir;
    m->stopDist = hi;
    m->pullSpeed = 0.0f;
    m->state = DIAMOND_FLYING;
    m->active = true;
}

void DiamondsInit(Diamonds *d, float playerSize, float pickupRadius)
{
    float halfDiag = playerSize * 0.5f * sqrtf(2.0f);
    float reach = pickupRadius + DIAMOND_SIZE - halfDiag;
    (void)reach;

    d->size = DIAMOND_SIZE;
    d->speed = DIAMOND_SPEED;
    d->spawnRate = ClampF(DIAMOND_SPAWN_RATE, MIN_SPAWN_RATE, MAX_SPAWN_RATE);
    d->stopGapMin = DIAMOND_STOP_GAP_MIN;
    d->stopGapMax = 300.0f;
    DiamondsReset(d);
}

void DiamondsReset(Diamonds *d)
{
    for (int i = 0; i < MAX_DIAMONDS; i++)
        d->items[i].active = false;

    d->spawnTimer = 0.0f;
}

int DiamondsUpdate(Diamonds *d, float dt, Rectangle arena, Rectangle player,
                   float pickupRadius, bool canSpawn)
{
    int collected = 0;

    if (canSpawn) {
        float interval = 1.0f / d->spawnRate;

        d->spawnTimer += dt;
        while (d->spawnTimer >= interval) {
            d->spawnTimer -= interval;
            SpawnDiamond(d, arena);
        }
    }

    Vector2 pc = { player.x + player.width * 0.5f, player.y + player.height * 0.5f };

    for (int i = 0; i < MAX_DIAMONDS; i++) {
        Diamond *m = &d->items[i];
        if (!m->active) continue;

        if (m->state == DIAMOND_FLYING) {
            float step = d->speed * dt;
            if (step >= m->stopDist) {
                step = m->stopDist;
                m->state = DIAMOND_IDLE;
            }
            m->pos.x += m->dir.x * step;
            m->pos.y += m->dir.y * step;
            m->stopDist -= step;
        }

        float dx = pc.x - m->pos.x;
        float dy = pc.y - m->pos.y;
        float dist = sqrtf(dx * dx + dy * dy);

        if (m->state != DIAMOND_PULLED && dist <= pickupRadius + d->size) {
            m->state = DIAMOND_PULLED;
            m->pullSpeed = DIAMOND_PULL_START_SPEED;
        }

        if (m->state == DIAMOND_PULLED && dist > 0.001f) {
            m->pullSpeed = ClampF(m->pullSpeed + DIAMOND_PULL_ACCEL * dt,
                                  0.0f, DIAMOND_PULL_MAX_SPEED);
            m->pos.x += dx / dist * m->pullSpeed * dt;
            m->pos.y += dy / dist * m->pullSpeed * dt;
        }

        if (CheckCollisionCircleRec(m->pos, d->size, player)) {
            m->active = false;
            collected++;
        }
    }

    return collected;
}

void DiamondsDraw(const Diamonds *d)
{
    for (int i = 0; i < MAX_DIAMONDS; i++) {
        const Diamond *m = &d->items[i];
        if (m->active)
            DrawPoly(m->pos, 4, d->size, 0.0f, DIAMOND_COLOR);
    }
}
