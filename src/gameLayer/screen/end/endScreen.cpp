#include <raylib.h>
#include "language/language.h"
#include "endScreen.h"
#include "gameConfig.h"
#include "screen/stage.h"
#include "screen/teamView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Vector2 moonCenter{960.0f, 420.0f};
const float titleY = 120.0f;
const Vector2 teamFeet{960.0f, 700.0f};
const float teamGap = 210.0f;
const float progressY = 870.0f;
const float buttonY = 968.0f;
const float menuButtonWidth = 330.0f;

static Rectangle GetMenuButton()
{
    return CenteredRect(buttonY, menuButtonWidth, buttonHeight);
}

ScreenAction UpdateEndScreen()
{
    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetMenuButton()))
    {
        return ScreenAction::ReturnToMenu;
    }
    return ScreenAction::None;
}

void DrawEndScreen(const RunState &run, bool won, const Assets &assets)
{
    float centerX = screenWidth / 2.0f;
    DrawSceneBackdrop(assets, won ? assets.duskField : assets.cave, 150);
    DrawIcon(won ? assets.bigMoon : assets.lockedMoon, moonCenter, uiScale, WHITE);
    DrawTeamLine(assets, run.player.heroes, teamFeet, teamGap);
    DrawFloorShade();
    if (won)
    {
        DrawFireflies(assets);
    }
    DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {centerX, titleY}, bannerText, won ? goldColor : redColor);
    DrawTextOutlined(assets.font, TextFormat(Tr("Tower %d of %d      %s"), run.tower + 1, towerCount, Tr(run.hard ? "Difficulty: Hard" : "Difficulty: Normal")), {centerX, progressY}, bigText, peachColor);
    DrawButton(assets, GetMenuButton(), "Back to menu", true);
}
