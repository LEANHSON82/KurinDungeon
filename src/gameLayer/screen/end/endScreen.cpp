#include <string>
#include <raylib.h>
#include "language/language.h"
#include "endScreen.h"
#include "gameConfig.h"
#include "combat/enemies/enemyDatabase.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float boardWidth = 1000.0f;
const float boardHeight = 760.0f;
const float boardY = 160.0f;
const float titleY = 110.0f;
const float dividerY = 192.0f;
const float heroFeetY = 440.0f;
const float fallenLift = 30.0f;
const float messageY = 500.0f;
const float statsY = 565.0f;
const float buttonY = 630.0f;
const float menuButtonWidth = 432.0f;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

static Rectangle GetMenuButton()
{
    return CenteredRect(boardY + buttonY, menuButtonWidth, buttonHeight);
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
    const CharacterSprites &sprites = GetHeroSprites(assets, run.player.character);
    Vector2 feet{screenWidth / 2.0f, GetBoard().y + heroFeetY};
    if (won)
    {
        DrawPortrait(sprites.idle, GetLoopFrame(sprites.idle, static_cast<float>(GetTime())), feet, false);
        return;
    }
    feet.y -= fallenLift;
    DrawPortrait(sprites.death, sprites.death.frameCount - 1, feet, false);
}

void DrawEndScreen(const RunState &run, bool won, const Assets &assets)
{
    Rectangle board = GetBoard();
    float centerX = screenWidth / 2.0f;
    int deckSize = static_cast<int>(run.player.masterDeck.size());
    int relicsOwned = static_cast<int>(run.relics.size());
    std::string message = won ? TextFormat(Tr("The %s has fallen."), Tr(GetEnemyDefinition(GetTowerBoss(towerCount - 1)).name.c_str())) : Tr("Your run ends here.");

    DrawSceneBackdrop(assets, won ? assets.duskField : assets.cave, 150);
    DrawBoardPanel(assets, board);
    DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {centerX, board.y + titleY}, bannerText, won ? goldColor : redColor);
    if (!won)
    {
        DrawDivider(assets, {centerX, board.y + dividerY});
    }
    DrawHero(run, won, assets);
    DrawTextCenter(assets.font, message.c_str(), {centerX, board.y + messageY}, bigText, textColor);
    DrawTextCenter(assets.font, TextFormat(Tr("Gold %d      Relics %d      Cards %d"), run.gold, relicsOwned, deckSize), {centerX, board.y + statsY}, smallText, peachColor);
    DrawButton(assets, GetMenuButton(), "Back to menu", true);
}
