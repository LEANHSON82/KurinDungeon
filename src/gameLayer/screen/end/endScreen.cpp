#include <string>
#include <raylib.h>
#include "language/language.h"
#include "endScreen.h"
#include "gameConfig.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Vector2 moonCenter{960.0f, 420.0f};
const float titleY = 120.0f;
const float faceY = 430.0f;
const float messageY = 830.0f;
const float statsY = 884.0f;
const float statsLine = 44.0f;
const float buttonY = 968.0f;
const float menuButtonWidth = 432.0f;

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

static void DrawHero(const RunState &run, bool won, const Assets &assets)
{
    Texture2D faces = assets.heroFaces[static_cast<int>(GetSpeaker(run.player))];
    DrawFace(faces, won ? Mood::Happy : Mood::Fallen, CenteredRect(faceY, faceWindowWidth, faceWindowHeight));
}

void DrawEndScreen(const RunState &run, bool won, const Assets &assets)
{
    float centerX = screenWidth / 2.0f;
    int deckSize = static_cast<int>(run.player.masterDeck.size());
    int relicsOwned = static_cast<int>(run.relics.size());
    std::string message = won ? TextFormat(Tr("The %s has fallen."), Tr(GetEnemyDefinition(run.map.GetBoss()).name.c_str())) : Tr("Your run ends here.");

    DrawSceneBackdrop(assets, won ? assets.duskField : assets.cave, 150);
    DrawIcon(won ? assets.bigMoon : assets.lockedMoon, moonCenter, uiScale, WHITE);
    DrawHero(run, won, assets);
    DrawPlants(assets.screenPlants);
    if (won)
    {
        DrawFireflies(assets);
    }
    DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {centerX, titleY}, bannerText, won ? goldColor : redColor);
    DrawTextOutlined(assets.font, message.c_str(), {centerX, messageY}, bigText, textColor);
    DrawTextOutlined(assets.font, TextFormat(Tr("Gold %d      Relics %d      Cards %d"), run.gold, relicsOwned, deckSize), {centerX, statsY}, smallText, textColor);
    DrawTextOutlined(assets.font, TextFormat(Tr("Tower %d of %d      %s"), run.tower + 1, towerCount, Tr(run.hard ? "Difficulty: Hard" : "Difficulty: Normal")), {centerX, statsY + statsLine}, smallText, peachColor);
    DrawButton(assets, GetMenuButton(), "Back to menu", true);
}
