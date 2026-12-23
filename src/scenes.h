#ifndef SCREENS_H
#define SCREENS_H

#include <stdbool.h>

#define MENU_BTN_W     260.0f
#define MENU_BTN_H     54.0f
#define MENU_BTN_GAP   16.0f
#define MENU_FONT_SIZE 26

#define SPEED_1_COST   10
#define SPEED_1_MAX_LV 1
#define SPEED_1_BONUS  75.0f

#define SPEED_2_COST   25
#define SPEED_2_MAX_LV 1
#define SPEED_2_BONUS  75.0f

typedef enum {
    SCREEN_MENU,
    SCREEN_GAME,
    SCREEN_PAUSE,
    SCREEN_UPGRADES
} ScreenState;

typedef enum {
    ACTION_NONE,
    ACTION_START,
    ACTION_NEW_GAME,
    ACTION_RESUME,
    ACTION_UPGRADES,
    ACTION_BACK_TO_MENU,
    ACTION_BUY_SPEED_1,
    ACTION_BUY_SPEED_2,
    ACTION_QUIT
} ScreenAction;

ScreenAction ScreensDrawMenu(void);
ScreenAction ScreensDrawPause(void);
ScreenAction ScreensDrawUpgrades(int currency, int diamondCount, bool showDiamonds,
                                 int speedLv1, int speedLv2);

#endif
