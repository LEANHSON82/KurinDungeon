#include <raylib.h>
#include "menuScreen.h"
#include "gameConfig.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float firstButtonY = 575.0f;
const float menuLogoY = 290.0f;
const float menuLogoWidth = 800.0f;
const float menuLogoHeight = 400.0f;
const float buttonGap = 92.0f;
const float menuButtonWidth = 360.0f;

static Rectangle GetMenuButton(int row)
{
    return CenteredRect(firstButtonY + row * buttonGap, menuButtonWidth, buttonHeight);
}

ScreenAction UpdateMenuScreen(bool hasSave)
{
    int first = hasSave ? 1 : 0;
    if (hasSave && (IsKeyPressed(KEY_ENTER) || IsClicked(GetMenuButton(0))))
    {
        return ScreenAction::ContinuePressed;
    }
    if ((!hasSave && IsKeyPressed(KEY_ENTER)) || IsClicked(GetMenuButton(first)))
    {
        return ScreenAction::StartPressed;
    }
    if (IsClicked(GetMenuButton(first + 1)))
    {
        return ScreenAction::HelpPressed;
    }
    if (IsClicked(GetMenuButton(first + 2)))
    {
        return ScreenAction::SettingsPressed;
    }
    if (IsClicked(GetMenuButton(first + 3)))
    {
        return ScreenAction::QuitPressed;
    }
    return ScreenAction::None;
}

void DrawMenuScreen(bool hasSave, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.forest, 110);
    DrawLogo(assets, {screenWidth / 2.0f, menuLogoY}, menuLogoWidth, menuLogoHeight, 1.0f);
    DrawTextOutlined(assets.font, "A dungeon deckbuilder", {screenWidth / 2.0f, 470.0f}, bigText, peachColor);
    int first = hasSave ? 1 : 0;
    if (hasSave)
    {
        DrawButton(assets, GetMenuButton(0), "Continue", true);
    }
    DrawButton(assets, GetMenuButton(first), hasSave ? "New game" : "Play", !hasSave);
    DrawButton(assets, GetMenuButton(first + 1), "How to play", false);
    DrawButton(assets, GetMenuButton(first + 2), "Settings", false);
    DrawButton(assets, GetMenuButton(first + 3), "Exit", false);
}
