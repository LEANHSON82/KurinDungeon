#include <raylib.h>
#include "creditsScreen.h"
#include "gameConfig.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float boardWidth = 1740.0f;
const float boardHeight = 930.0f;
const float boardY = 90.0f;
const float firstRowY = 84.0f;
const float rowGap = 48.0f;
const float groupX = 60.0f;
const float packX = 310.0f;
const float makerX = 960.0f;
const float packWidth = 630.0f;
const float makerWidth = 720.0f;
const float backY = 826.0f;
const float backWidth = 270.0f;
const unsigned char creditsShade = 200;

struct Credit
{
    const char *group;
    const char *pack;
    const char *maker;
};

static const Credit credits[] = {
    {"Pictures", "Battle Backgrounds Pack 1", "ansimuz"},
    {"", "Tiny RPG Character Asset Pack 01, 02", "Zerie"},
    {"", "Pixel Art Castle Backgrounds", "Eder Muniz"},
    {"", "Fantasy RPG UI Pack, Icon Pack", "Franuka (franuka.itch.io)"},
    {"Music", "16-Bit Fantasy & Adventure Music", "Original music by Marllon Silva (xDeviruchi)"},
    {"", "Minifantasy Forgotten Plains", "Leohpaz"},
    {"Sound", "Minifantasy Dungeon, RPG Essentials", "Leohpaz"},
    {"", "Free Fantasy 200 SFX Pack", "TomMusic"},
    {"", "Alchemy & Card Game SFX", "Margaritana"},
    {"", "Rolling Dice", "Halfwits & Failed Crits"},
    {"", "RPG Audio", "Kenney"},
    {"Font", "Jersey 10", "Sarah Cadigan-Fried"},
    {"Code", "raylib", "Ramon Santamaria"},
    {"", "JSON for Modern C++", "Niels Lohmann"},
};

static Rectangle GetBackButton()
{
    return CenteredRect(boardY + backY, backWidth, buttonHeight);
}

ScreenAction UpdateCreditsScreen()
{
    bool leaves = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsClicked(GetBackButton());
    return leaves ? ScreenAction::BackPressed : ScreenAction::None;
}

void DrawCreditsScreen(const Assets &assets)
{
    Rectangle board = CenteredRect(boardY, boardWidth, boardHeight);
    DrawScreenShade(creditsShade);
    DrawBoard(assets, board, "Credits");

    float y = board.y + firstRowY;
    for (const Credit &credit : credits)
    {
        DrawTextLeft(assets.font, credit.group, {board.x + groupX, y}, smallText, goldColor);
        DrawTextLeftFit(assets.font, credit.pack, {board.x + packX, y}, smallText, packWidth, textColor);
        DrawTextLeftFit(assets.font, credit.maker, {board.x + makerX, y}, smallText, makerWidth, peachColor);
        y += rowGap;
    }
    DrawButton(assets, GetBackButton(), "Back", true);
}
