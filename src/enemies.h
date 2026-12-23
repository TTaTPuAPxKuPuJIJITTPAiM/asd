#ifndef ENEMIES_H
#define ENEMIES_H

#include "raylib.h"

#define MAX_CIRCLES  64
#define MAX_DIAMONDS 32

#define MIN_SPAWN_RATE 0.1f
#define MAX_SPAWN_RATE 10.0f

#define CIRCLE_RADIUS          14.0f
#define CIRCLE_SPEED           390.0f
#define CIRCLE_SPAWN_RATE      0.7f
#define CIRCLE_COLOR           (Color){ 235, 64, 52, 255 }
#define CIRCLE_SPAWN_PER_DODGE 0.05f

#define DIAMOND_SIZE             12.0f
#define DIAMOND_SPEED            CIRCLE_SPEED
#define DIAMOND_SPAWN_RATE       (CIRCLE_SPAWN_RATE * 0.5f)
#define DIAMOND_COLOR            (Color){ 255, 214, 0, 255 }
#define DIAMOND_PICKUP_RADIUS    128.0f
#define DIAMOND_STOP_GAP_MIN     16.0f
#define DIAMOND_PULL_START_SPEED 150.0f
#define DIAMOND_PULL_ACCEL       1500.0f
#define DIAMOND_PULL_MAX_SPEED   1400.0f
#define DIAMOND_SPAWN_START_TIME 30.0f

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float   radius;
    bool    active;
    bool    entered;
} Circle;

typedef struct {
    Circle items[MAX_CIRCLES];
    float  radius;
    float  speed;
    float  spawnRate;
    float  spawnTimer;
} Enemies;

typedef enum {
    DIAMOND_FLYING,
    DIAMOND_IDLE,
    DIAMOND_PULLED
} DiamondState;

typedef struct {
    Vector2      pos;
    Vector2      dir;
    float        stopDist;
    float        pullSpeed;
    DiamondState state;
    bool         active;
} Diamond;

typedef struct {
    Diamond items[MAX_DIAMONDS];
    float   size;
    float   speed;
    float   spawnRate;
    float   spawnTimer;
    float   stopGapMin;
    float   stopGapMax;
} Diamonds;

void EnemiesInit(Enemies *e);
void EnemiesReset(Enemies *e);
void EnemiesIncreaseSpawnRate(Enemies *e, float amount);
int  EnemiesUpdate(Enemies *e, float dt, Rectangle arena, Rectangle player, bool *hit);
void EnemiesDraw(const Enemies *e);

void DiamondsInit(Diamonds *d, float playerSize, float pickupRadius);
void DiamondsReset(Diamonds *d);
int  DiamondsUpdate(Diamonds *d, float dt, Rectangle arena, Rectangle player,
                    float pickupRadius, bool canSpawn);
void DiamondsDraw(const Diamonds *d);

#endif
