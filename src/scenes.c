#include "scenes.h"
#include "enemies.h"
#include "raylib.h"

static Vector2 GetCenter(void)
{
    return (Vector2){ GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f };
}

static Rectangle MenuButtonRect(int index, int total)
{
    Vector2 c = GetCenter();
    float totalH = total * MENU_BTN_H + (total - 1) * MENU_BTN_GAP;
    float startY = c.y - totalH * 0.5f + 24.0f;
    return (Rectangle){ c.x - MENU_BTN_W * 0.5f,
                        startY + index * (MENU_BTN_H + MENU_BTN_GAP),
                        MENU_BTN_W, MENU_BTN_H };
}

static bool DrawButton(Rectangle rect, const char *label)
{
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, rect);
    Color bg = hovered ? (Color){ 64, 64, 82, 255 } : (Color){ 36, 36, 48, 255 };

    DrawRectangleRec(rect, bg);
    DrawRectangleLinesEx(rect, 2.0f, hovered ? RAYWHITE : GRAY);

    int textW = MeasureText(label, MENU_FONT_SIZE);
    int textX = (int)(rect.x + (rect.width - textW) * 0.5f);
    int textY = (int)(rect.y + (rect.height - MENU_FONT_SIZE) * 0.5f);
    DrawText(label, textX, textY, MENU_FONT_SIZE, RAYWHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static float DrawCurrencyItem(float rightX, int y, int value, bool isDiamond)
{
    const int fontSize = 28;
    const char *text = TextFormat("%d", value);
    int textW = MeasureText(text, fontSize);
    float iconR = fontSize * 0.4f;
    Vector2 iconPos = { rightX - iconR, y + fontSize * 0.5f };

    if (isDiamond)
        DrawPoly(iconPos, 4, iconR * 1.25f, 0.0f, DIAMOND_COLOR);
    else
        DrawCircleV(iconPos, iconR, CIRCLE_COLOR);

    float textX = rightX - iconR * 2.0f - 8.0f - (float)textW;
    DrawText(text, (int)textX, y, fontSize, RAYWHITE);
    return textX;
}

static bool DrawUpgradeNode(Rectangle rect, const char *title, const char *info,
                            bool unlocked, bool maxed, bool canAfford)
{
    Vector2 mouse = GetMousePosition();
    bool clickable = unlocked && !maxed && canAfford;
    bool hovered = clickable && CheckCollisionPointRec(mouse, rect);

    Color bg = (Color){ 32, 32, 42, 255 };
    Color border = GRAY;

    if (maxed) {
        bg = (Color){ 36, 72, 48, 255 };
        border = (Color){ 90, 210, 120, 255 };
    } else if (!unlocked) {
        bg = (Color){ 24, 24, 30, 255 };
        border = (Color){ 75, 75, 88, 255 };
    } else if (hovered) {
        bg = (Color){ 64, 64, 86, 255 };
        border = RAYWHITE;
    } else if (canAfford) {
        bg = (Color){ 44, 44, 62, 255 };
        border = RAYWHITE;
    }

    DrawRectangleRec(rect, bg);
    DrawRectangleLinesEx(rect, 2.0f, border);

    Color textCol = unlocked || maxed ? RAYWHITE : GRAY;
    int titleW = MeasureText(title, 22);
    int infoW = MeasureText(info, 18);
    DrawText(title, (int)(rect.x + (rect.width - titleW) * 0.5f),
             (int)(rect.y + 12.0f), 22, textCol);
    DrawText(info, (int)(rect.x + (rect.width - infoW) * 0.5f),
             (int)(rect.y + 42.0f), 18, maxed ? border : textCol);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

ScreenAction ScreensDrawMenu(void)
{
    Vector2 c = GetCenter();
    const char *title = "Game?";
    int titleW = MeasureText(title, 48);
    DrawText(title, (int)(c.x - titleW * 0.5f),
             (int)(MenuButtonRect(0, 4).y - 84.0f), 48, RAYWHITE);

    if (DrawButton(MenuButtonRect(0, 4), "Start"))        return ACTION_START;
    if (DrawButton(MenuButtonRect(1, 4), "New Game"))     return ACTION_NEW_GAME;
    if (DrawButton(MenuButtonRect(2, 4), "Upgrade Tree")) return ACTION_UPGRADES;
    if (DrawButton(MenuButtonRect(3, 4), "Quit"))         return ACTION_QUIT;

    return ACTION_NONE;
}

ScreenAction ScreensDrawUpgrades(int currency, int diamondCount, bool showDiamonds,
                                 int speedLv1, int speedLv2)
{
    float x = (float)GetScreenWidth() - 24.0f;
    int hudY = 20;

    if (showDiamonds)
        x = DrawCurrencyItem(x, hudY, diamondCount, true) - 28.0f;

    DrawCurrencyItem(x, hudY, currency, false);

    Vector2 c = GetCenter();
    const char *title = "Upgrade Tree";
    int titleW = MeasureText(title, 40);
    DrawText(title, (int)(c.x - titleW * 0.5f), (int)(c.y - 210.0f), 40, RAYWHITE);

    const float nodeW = 280.0f;
    const float nodeH = 74.0f;
    Rectangle node1 = { c.x - nodeW * 0.5f, c.y - 130.0f, nodeW, nodeH };
    Rectangle node2 = { c.x - nodeW * 0.5f, c.y - 10.0f,  nodeW, nodeH };

    bool node1Max = (speedLv1 >= SPEED_1_MAX_LV);
    bool node2Unlocked = node1Max;
    bool node2Max = (speedLv2 >= SPEED_2_MAX_LV);

    Color linkColor = node2Unlocked ? (Color){ 90, 210, 120, 255 } : (Color){ 75, 75, 88, 255 };
    DrawLineEx((Vector2){ c.x, node1.y + node1.height },
               (Vector2){ c.x, node2.y },
               4.0f, linkColor);

    const char *info1 = node1Max ? "Purchased"
                                 : TextFormat("Cost: %d circles", SPEED_1_COST);
    if (DrawUpgradeNode(node1, "Speed I (+75 px/s)", info1,
                        true, node1Max, currency >= SPEED_1_COST))
        return ACTION_BUY_SPEED_1;

    const char *info2 = node2Max ? "Purchased"
                      : node2Unlocked ? TextFormat("Cost: %d circles", SPEED_2_COST)
                                      : "Requires Speed I";
    if (DrawUpgradeNode(node2, "Speed II (+75 px/s)", info2,
                        node2Unlocked, node2Max, currency >= SPEED_2_COST))
        return ACTION_BUY_SPEED_2;

    Rectangle backBtn = { c.x - MENU_BTN_W * 0.5f, c.y + 115.0f,
                          MENU_BTN_W, MENU_BTN_H };
    if (DrawButton(backBtn, "Back"))
        return ACTION_BACK_TO_MENU;

    return ACTION_NONE;
}

ScreenAction ScreensDrawPause(void)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  (Color){ 10, 10, 16, 170 });

    Vector2 c = GetCenter();
    const char *title = "Paused";
    int titleW = MeasureText(title, 48);
    DrawText(title, (int)(c.x - titleW * 0.5f),
             (int)(MenuButtonRect(0, 2).y - 84.0f), 48, RAYWHITE);

    if (DrawButton(MenuButtonRect(0, 2), "Resume"))    return ACTION_RESUME;
    if (DrawButton(MenuButtonRect(1, 2), "Main Menu")) return ACTION_BACK_TO_MENU;

    return ACTION_NONE;
}
