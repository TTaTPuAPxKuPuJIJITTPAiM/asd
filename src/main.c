#include "raylib.h"
#include "enemies.h"
#include <math.h>
#include <stdio.h>
#include <time.h>
#include "scenes.h"

#define START_WINDOW_W 1920
#define START_WINDOW_H 1080

#define HUD_FONT_SIZE     28
#define HUD_MARGIN        10
#define HUD_COUNTER_GAP   28.0f
#define PLAYER_BASE_SPEED 150.0f

typedef struct {
    Vector2 size;
    float   border;
} Arena;

typedef struct {
    Vector2 offset;
    float   size;
    float   speed;
    float   pickupRadius;
} Player;

typedef struct {
    Arena       arena;
    Player      player;
    Enemies     enemies;
    Diamonds    diamonds;
    Vector2     lastCenter;
    ScreenState screen;

    float       runTime;
    int         runCurrency;
    int         runDiamonds;
    int         currency;
    int         diamondCount;
    bool        diamondCounterShown;
    int         speedUpgrade1;
    int         speedUpgrade2;
} Game;

static float ClampF(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static Vector2 ScreenCenter(void)
{
    return (Vector2){ GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f };
}

static void ShiftWorldOnResize(Game *g)
{
    Vector2 c = ScreenCenter();
    float dx = c.x - g->lastCenter.x;
    float dy = c.y - g->lastCenter.y;
    if (dx == 0.0f && dy == 0.0f) return;

    for (int i = 0; i < MAX_CIRCLES; i++) {
        if (g->enemies.items[i].active) {
            g->enemies.items[i].pos.x += dx;
            g->enemies.items[i].pos.y += dy;
        }
    }
    for (int i = 0; i < MAX_DIAMONDS; i++) {
        if (g->diamonds.items[i].active) {
            g->diamonds.items[i].pos.x += dx;
            g->diamonds.items[i].pos.y += dy;
        }
    }
    g->lastCenter = c;
}

static Rectangle ArenaRect(const Arena *a)
{
    Vector2 c = ScreenCenter();
    return (Rectangle){ c.x - a->size.x * 0.5f, c.y - a->size.y * 0.5f,
                        a->size.x, a->size.y };
}

static Rectangle PlayerRect(const Player *p)
{
    Vector2 c = ScreenCenter();
    return (Rectangle){ c.x + p->offset.x - p->size * 0.5f,
                        c.y + p->offset.y - p->size * 0.5f,
                        p->size, p->size };
}

static void ResetRun(Game *g)
{
    EnemiesReset(&g->enemies);
    g->enemies.spawnRate = CIRCLE_SPAWN_RATE;
    DiamondsReset(&g->diamonds);
    g->player.offset = (Vector2){ 0.0f, 0.0f };
    g->runTime = 0.0f;
    g->runCurrency = 0;
    g->runDiamonds = 0;
}

static const char *SaveFilePath(void)
{
    return TextFormat("%ssave.txt", GetApplicationDirectory());
}

static void ApplyUpgrades(Game *g)
{
    g->player.speed = PLAYER_BASE_SPEED
                    + (float)g->speedUpgrade1 * SPEED_1_BONUS
                    + (float)g->speedUpgrade2 * SPEED_2_BONUS;
}

static void SaveProgress(const Game *g)
{
    FILE *f = fopen(SaveFilePath(), "w");
    if (f == NULL) return;

    fprintf(f, "%d %d %d %d %d\n",
            g->currency,
            g->diamondCount,
            g->diamondCounterShown ? 1 : 0,
            g->speedUpgrade1,
            g->speedUpgrade2);
    fclose(f);
}

static void LoadProgress(Game *g)
{
    FILE *f = fopen(SaveFilePath(), "r");
    if (f == NULL) return;

    int currency = 0;
    int diamonds = 0;
    int shown = 0;
    int spd1 = 0;
    int spd2 = 0;
    int read = fscanf(f, "%d %d %d %d %d", &currency, &diamonds, &shown, &spd1, &spd2);
    if (read >= 3) {
        if (currency >= 0) g->currency = currency;
        if (diamonds >= 0) g->diamondCount = diamonds;
        g->diamondCounterShown = (shown != 0);
        if (read >= 4 && spd1 >= 0 && spd1 <= SPEED_1_MAX_LV) g->speedUpgrade1 = spd1;
        if (read >= 5 && spd2 >= 0 && spd2 <= SPEED_2_MAX_LV) g->speedUpgrade2 = spd2;
    }
    fclose(f);
    ApplyUpgrades(g);
}

static void InitGame(Game *g)
{
    g->arena = (Arena){ .size = { 400.0f, 400.0f }, .border = 4.0f };
    g->player = (Player){ .offset = { 0.0f, 0.0f }, .size = 96.0f,
                          .speed = PLAYER_BASE_SPEED,
                          .pickupRadius = DIAMOND_PICKUP_RADIUS };

    EnemiesInit(&g->enemies);
    DiamondsInit(&g->diamonds, g->player.size, g->player.pickupRadius);

    g->lastCenter = ScreenCenter();
    g->currency = 0;
    g->diamondCount = 0;
    g->diamondCounterShown = false;
    g->speedUpgrade1 = 0;
    g->speedUpgrade2 = 0;
    g->screen = SCREEN_MENU;
    ResetRun(g);
    LoadProgress(g);
}

static Vector2 ReadMoveInput(void)
{
    Vector2 d = { 0.0f, 0.0f };

    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) d.x += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  d.x -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  d.y += 1.0f;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    d.y -= 1.0f;

    float len = sqrtf(d.x * d.x + d.y * d.y);
    if (len > 0.0f) {
        d.x /= len;
        d.y /= len;
    }
    return d;
}

static void UpdatePlayer(Player *p, const Arena *a, float dt)
{
    Vector2 dir = ReadMoveInput();

    p->offset.x += dir.x * p->speed * dt;
    p->offset.y += dir.y * p->speed * dt;

    float limX = (a->size.x - p->size) * 0.5f;
    float limY = (a->size.y - p->size) * 0.5f;
    if (limX < 0.0f) limX = 0.0f;
    if (limY < 0.0f) limY = 0.0f;

    p->offset.x = ClampF(p->offset.x, -limX, limX);
    p->offset.y = ClampF(p->offset.y, -limY, limY);
}

static void DrawArena(const Arena *a)
{
    Rectangle r = ArenaRect(a);
    Rectangle outer = { r.x - a->border, r.y - a->border,
                        r.width + a->border * 2.0f, r.height + a->border * 2.0f };

    DrawRectangleLinesEx(outer, a->border, RAYWHITE);
}

static float DrawCounter(float rightX, int y, int value, bool isDiamond)
{
    const char *text = TextFormat("%d", value);
    int textW = MeasureText(text, HUD_FONT_SIZE);
    float iconR = HUD_FONT_SIZE * 0.4f;
    Vector2 iconPos = { rightX - iconR, y + HUD_FONT_SIZE * 0.5f };

    if (isDiamond)
        DrawPoly(iconPos, 4, iconR * 1.25f, 0.0f, DIAMOND_COLOR);
    else
        DrawCircleV(iconPos, iconR, CIRCLE_COLOR);

    float textX = rightX - iconR * 2.0f - 8.0f - (float)textW;
    DrawText(text, (int)textX, y, HUD_FONT_SIZE, RAYWHITE);
    return textX;
}

static void DrawHud(const Game *g)
{
    Rectangle r = ArenaRect(&g->arena);
    float b = g->arena.border;
    int y = (int)(r.y - b) - HUD_FONT_SIZE - HUD_MARGIN;

    int minutes = (int)(g->runTime / 60.0f);
    float seconds = g->runTime - minutes * 60.0f;
    DrawText(TextFormat("%02d:%05.2f", minutes, seconds),
             (int)(r.x - b), y, HUD_FONT_SIZE, RAYWHITE);

    float x = r.x + r.width + b;

    if (g->diamondCounterShown)
        x = DrawCounter(x, y, g->runDiamonds, true) - HUD_COUNTER_GAP;

    DrawCounter(x, y, g->runCurrency, false);
}

static void DrawGame(const Game *g)
{
    DrawArena(&g->arena);
    EnemiesDraw(&g->enemies);
    DiamondsDraw(&g->diamonds);
    DrawRectangleRec(PlayerRect(&g->player), WHITE);
    DrawHud(g);
}

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(START_WINDOW_W, START_WINDOW_H, "Game?");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    SetRandomSeed((unsigned int)time(NULL));

    Game game = { 0 };
    InitGame(&game);
    bool shouldQuit = false;

    while (!WindowShouldClose() && !shouldQuit) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        ShiftWorldOnResize(&game);

        if (game.screen == SCREEN_GAME) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                game.screen = SCREEN_PAUSE;
            } else {
                game.runTime += dt;
                UpdatePlayer(&game.player, &game.arena, dt);

                Rectangle arena = ArenaRect(&game.arena);
                Rectangle player = PlayerRect(&game.player);

                bool hit = false;
                int dodged = EnemiesUpdate(&game.enemies, dt, arena, player, &hit);
                if (dodged > 0) {
                    game.runCurrency += dodged;
                    game.currency += dodged;
                    SaveProgress(&game);
                    EnemiesIncreaseSpawnRate(&game.enemies,
                                             (float)dodged * CIRCLE_SPAWN_PER_DODGE);
                }

                int collected = DiamondsUpdate(&game.diamonds, dt, arena, player,
                                               game.player.pickupRadius,
                                               game.runTime >= DIAMOND_SPAWN_START_TIME);
                if (collected > 0) {
                    game.runDiamonds += collected;
                    game.diamondCount += collected;
                    game.diamondCounterShown = true;
                    SaveProgress(&game);
                }

                if (hit) {
                    ResetRun(&game);
                    game.screen = SCREEN_MENU;
                }
            }
        } else if (game.screen == SCREEN_PAUSE) {
            if (IsKeyPressed(KEY_ESCAPE))
                game.screen = SCREEN_GAME;
        } else if (game.screen == SCREEN_UPGRADES) {
            if (IsKeyPressed(KEY_ESCAPE))
                game.screen = SCREEN_MENU;
        }

        BeginDrawing();
        ClearBackground((Color){ 18, 18, 24, 255 });

        if (game.screen == SCREEN_MENU) {
            ScreenAction action = ScreensDrawMenu();
            if (action == ACTION_START) {
                game.screen = SCREEN_GAME;
            } else if (action == ACTION_NEW_GAME) {
                game.currency = 0;
                game.diamondCount = 0;
                game.diamondCounterShown = false;
                game.speedUpgrade1 = 0;
                game.speedUpgrade2 = 0;
                ApplyUpgrades(&game);
                ResetRun(&game);
                SaveProgress(&game);
                game.screen = SCREEN_GAME;
            } else if (action == ACTION_UPGRADES) {
                game.screen = SCREEN_UPGRADES;
            } else if (action == ACTION_QUIT) {
                shouldQuit = true;
            }
        } else if (game.screen == SCREEN_PAUSE) {
            DrawGame(&game);
            ScreenAction action = ScreensDrawPause();
            if (action == ACTION_RESUME)
                game.screen = SCREEN_GAME;
            else if (action == ACTION_BACK_TO_MENU)
                game.screen = SCREEN_MENU;
        } else if (game.screen == SCREEN_UPGRADES) {
            ScreenAction action = ScreensDrawUpgrades(game.currency,
                                                      game.diamondCount,
                                                      game.diamondCounterShown,
                                                      game.speedUpgrade1,
                                                      game.speedUpgrade2);
            if (action == ACTION_BACK_TO_MENU) {
                game.screen = SCREEN_MENU;
            } else if (action == ACTION_BUY_SPEED_1 &&
                       game.speedUpgrade1 < SPEED_1_MAX_LV &&
                       game.currency >= SPEED_1_COST) {
                game.currency -= SPEED_1_COST;
                game.speedUpgrade1++;
                ApplyUpgrades(&game);
                SaveProgress(&game);
            } else if (action == ACTION_BUY_SPEED_2 &&
                       game.speedUpgrade1 >= SPEED_1_MAX_LV &&
                       game.speedUpgrade2 < SPEED_2_MAX_LV &&
                       game.currency >= SPEED_2_COST) {
                game.currency -= SPEED_2_COST;
                game.speedUpgrade2++;
                ApplyUpgrades(&game);
                SaveProgress(&game);
            }
        } else {
            DrawGame(&game);
            DrawText("WASD / arrows - move, Esc - pause", 10, 10, 20, GRAY);
            DrawFPS(10, 36);
        }

        EndDrawing();
    }

    SaveProgress(&game);
    CloseWindow();
    return 0;
}
