#include <raylib.h>
#include "pauseMenu.h"
#include "gameConfig.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Rectangle pauseButton{1822.0f, 8.0f, 92.0f, 100.0f};
const float boardWidth = 588.0f;
const float boardHeight = 711.0f;
const float boardY = 176.0f;
const float firstButtonY = 96.0f;
const float buttonGap = 87.0f;
const float menuButtonWidth = 330.0f;
const float noteY = 645.0f;
const unsigned char pauseShade = 170;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

static Rectangle GetMenuButton(int row)
{
    return CenteredRect(boardY + firstButtonY + row * buttonGap, menuButtonWidth, buttonHeight);
}

bool IsPauseRequested()
{
    return IsKeyPressed(KEY_ESCAPE) || IsClicked(pauseButton);
}

ScreenAction UpdatePauseMenu()
{
    if (IsKeyPressed(KEY_ESCAPE) || IsClicked(GetMenuButton(0)))
    {
        return ScreenAction::ResumePressed;
    }
    if (IsClicked(GetMenuButton(1)))
    {
        return ScreenAction::BestiaryPressed;
    }
    if (IsClicked(GetMenuButton(2)))
    {
        return ScreenAction::HelpPressed;
    }
    if (IsClicked(GetMenuButton(3)))
    {
        return ScreenAction::SettingsPressed;
    }
    if (IsClicked(GetMenuButton(4)))
    {
        return ScreenAction::ReturnToMenu;
    }
    if (IsClicked(GetMenuButton(5)))
    {
        return ScreenAction::QuitPressed;
    }
    return ScreenAction::None;
}

void DrawPauseButton(const Assets &assets)
{
    DrawCornerIcon(assets, pauseButton, assets.menuIcon, "");
}

void DrawPauseMenu(const Assets &assets)
{
    Rectangle board = GetBoard();
    float centerX = screenWidth / 2.0f;
    DrawScreenShade(pauseShade);
    DrawBoard(assets, board, "Paused");

    DrawButton(assets, GetMenuButton(0), "Resume", true);
    DrawButton(assets, GetMenuButton(1), "Bestiary", false);
    DrawButton(assets, GetMenuButton(2), "How to play", false);
    DrawButton(assets, GetMenuButton(3), "Settings", false);
    DrawButton(assets, GetMenuButton(4), "Main menu", false);
    DrawButton(assets, GetMenuButton(5), "Exit game", false);
    DrawTextCenter(assets.font, "Unfinished rooms are not saved.", {centerX, board.y + noteY}, smallText, peachColor);
}
