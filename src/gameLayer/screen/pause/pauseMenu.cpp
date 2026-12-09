#include <raylib.h>
#include "pauseMenu.h"
#include "gameConfig.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Rectangle pauseButton{1740.0f, 20.0f, 160.0f, buttonHeight};
const float boardWidth = 640.0f;
const float boardHeight = 800.0f;
const float boardY = 140.0f;
const float firstButtonY = 210.0f;
const float buttonGap = 98.0f;
const float menuButtonWidth = 440.0f;
const float noteY = 726.0f;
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
        return ScreenAction::HelpPressed;
    }
    if (IsClicked(GetMenuButton(2)))
    {
        return ScreenAction::SettingsPressed;
    }
    if (IsClicked(GetMenuButton(3)))
    {
        return ScreenAction::ReturnToMenu;
    }
    if (IsClicked(GetMenuButton(4)))
    {
        return ScreenAction::QuitPressed;
    }
    return ScreenAction::None;
}

void DrawPauseButton(const Assets &assets)
{
    DrawButton(assets, pauseButton, "Menu", false);
}

void DrawPauseMenu(const Assets &assets)
{
    Rectangle board = GetBoard();
    float centerX = screenWidth / 2.0f;
    DrawScreenShade(pauseShade);
    DrawBoard(assets, board, "Paused");

    DrawButton(assets, GetMenuButton(0), "Resume", true);
    DrawButton(assets, GetMenuButton(1), "How to play", false);
    DrawButton(assets, GetMenuButton(2), "Settings", false);
    DrawButton(assets, GetMenuButton(3), "Main menu", false);
    DrawButton(assets, GetMenuButton(4), "Exit game", false);
    DrawTextCenter(assets.font, "Unfinished rooms are not saved.", {centerX, board.y + noteY}, smallText, peachColor);
}
