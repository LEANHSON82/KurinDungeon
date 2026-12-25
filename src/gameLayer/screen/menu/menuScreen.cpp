#include <cmath>
#include <raylib.h>
#include <vector>
#include "menuScreen.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float menuLeft = 132.0f;
const float menuLogoWidth = 680.0f;
const float menuLogoHeight = 192.0f;
const float menuLogoY = 190.0f;
const float menuTextY = 330.0f;
const float menuNoticeY = 420.0f;
const float firstButtonY = 486.0f;
const float buttonGap = 78.0f;
const float menuButtonWidth = 480.0f;
const float arrowWidth = 54.0f;
const float menuScale = 5.0f;
const float castleMove = 2.0f;
const float cloudMove = 8.0f;
const float castleSpeed = 1.5f;
const float cloudSpeed = 0.4f;

static Rectangle GetMenuButton(int row)
{
    return {menuLeft, firstButtonY + row * buttonGap, menuButtonWidth, buttonHeight};
}

static int GetMarkedRow(int count)
{
    for (int row = 0; row < count; row++)
    {
        if (IsHovered(GetMenuButton(row)))
        {
            return row;
        }
    }
    return 0;
}

ScreenAction UpdateMenuScreen(bool hasSave)
{
    std::vector<ScreenAction> actions{ScreenAction::StartPressed, ScreenAction::TutorialPressed, ScreenAction::BestiaryPressed, ScreenAction::SettingsPressed, ScreenAction::CreditsPressed, ScreenAction::QuitPressed};
    if (hasSave)
    {
        actions.insert(actions.begin(), ScreenAction::ContinuePressed);
    }
    int row = GetMarkedRow(static_cast<int>(actions.size()));
    bool chosen = IsKeyPressed(KEY_ENTER) || IsClicked(GetMenuButton(row));
    return chosen ? actions[row] : ScreenAction::None;
}

static void DrawMenuLayer(Texture2D layer, float moveX, float moveY)
{
    Vector2 center{screenWidth / 2.0f + std::round(moveX) * menuScale, screenHeight / 2.0f + std::round(moveY) * menuScale};
    DrawIcon(layer, center, menuScale, WHITE);
}

static void DrawMenuText(const Assets &assets, const char *text, float left, float centerY, Color color)
{
    float width = MeasureTextEx(assets.font, Tr(text), bigText, 0.0f).x;
    DrawTextOutlined(assets.font, text, {left + width / 2.0f, centerY}, bigText, color);
}

static void DrawMenuButton(const Assets &assets, int row, const char *label, bool selected)
{
    Rectangle button = GetMenuButton(row);
    UpdateHover(assets, button);
    float centerY = button.y + button.height / 2.0f;
    if (selected)
    {
        DrawMenuText(assets, ">", button.x, centerY, goldColor);
        DrawMenuText(assets, label, button.x + arrowWidth, centerY, goldColor);
    }
    else
    {
        DrawMenuText(assets, label, button.x, centerY, textColor);
    }
}

void DrawMenuBackdrop(const Assets &assets)
{
    float time = static_cast<float>(GetTime());
    DrawMenuLayer(assets.menuSky, 0.0f, 0.0f);
    DrawMenuLayer(assets.menuCastle, 0.0f, std::sin(time * castleSpeed) * castleMove);
    DrawMenuLayer(assets.menuCloud, std::sin(time * cloudSpeed) * cloudMove, 0.0f);
    DrawMenuLayer(assets.menuGround, 0.0f, 0.0f);
}

void DrawMenuScreen(bool hasSave, bool saveBroken, const Assets &assets)
{
    std::vector<const char *> labels{"Play", "Tutorial", "Bestiary", "Settings", "Credits", "Exit"};
    if (hasSave)
    {
        labels = {"Continue", "New game", "Tutorial", "Bestiary", "Settings", "Credits", "Exit"};
    }
    int count = static_cast<int>(labels.size());

    int selected = GetMarkedRow(count);

    DrawMenuBackdrop(assets);
    DrawLogo(assets, {menuLeft + menuLogoWidth / 2.0f, menuLogoY}, menuLogoWidth, menuLogoHeight, 1.0f);
    DrawMenuText(assets, "A dice battle climb", menuLeft, menuTextY, textColor);
    if (saveBroken)
    {
        DrawTextLeftFit(assets.font, "The old save cannot be opened. It was kept as run-old.txt.", {menuLeft, menuNoticeY}, smallText, screenWidth - menuLeft * 2.0f, warnColor);
    }
    for (int row = 0; row < count; row++)
    {
        DrawMenuButton(assets, row, labels[row], row == selected);
    }
}
