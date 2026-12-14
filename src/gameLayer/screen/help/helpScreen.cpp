#include <algorithm>
#include <raylib.h>
#include "helpScreen.h"
#include "gameConfig.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int helpPageCount = 6;
const float boardWidth = 1500.0f;
const float boardHeight = 880.0f;
const float boardY = 100.0f;
const float firstLineY = 215.0f;
const float lineGap = 68.0f;
const float helpText = 42.0f;
const float iconX = 110.0f;
const float textX = 170.0f;
const float helpIconScale = 3.0f;
const float buttonsY = 770.0f;
const float pageNumberY = 726.0f;
const unsigned char helpShade = 200;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

ScreenAction UpdateHelpScreen(int &page)
{
    if (UpdatePageButtons(boardY + buttonsY, page, helpPageCount) || IsKeyPressed(KEY_ESCAPE))
    {
        return ScreenAction::BackPressed;
    }
    return ScreenAction::None;
}

static void DrawLine(const Assets &assets, int row, Texture2D icon, const char *text)
{
    Rectangle board = GetBoard();
    float y = board.y + firstLineY + row * lineGap;
    if (icon.id != 0)
    {
        DrawIcon(icon, {board.x + iconX, y + helpText / 2.0f}, helpIconScale, WHITE);
    }
    DrawTextLeft(assets.font, text, {board.x + textX, y}, helpText, textColor);
}

static void DrawTurnPage(const Assets &assets)
{
    const Texture2D noIcon{};
    DrawLine(assets, 0, assets.starIcon, "Each turn you draw 5 cards and get 3 Energy.");
    DrawLine(assets, 1, assets.swordIcon, "Click a card to select it, then click an enemy. Cards for yourself play at once.");
    DrawLine(assets, 2, noIcon, "The gold number on a card is its Energy cost.");
    DrawLine(assets, 3, noIcon, "Attacks deal damage. Skills protect or help you. Powers last the whole battle.");
    DrawLine(assets, 4, noIcon, "Press End Turn (or E) when you are done. Cards left in hand are discarded.");
    DrawLine(assets, 5, noIcon, "Keys: 1-9 select a card, Left/Right change target, Enter play, Esc cancel.");
    DrawLine(assets, 6, noIcon, "Damage on cards and enemy intents already includes Strength, Weak and Vulnerable.");
}

static void DrawEnemyPage(const Assets &assets)
{
    const Texture2D noIcon{};
    DrawLine(assets, 0, assets.shieldIcon, "Block stops damage. Your Block is removed at the start of your next turn.");
    DrawLine(assets, 1, noIcon, "The box under each enemy shows what it will do after you end your turn:");
    DrawLine(assets, 2, assets.swordIcon, "It attacks for that much damage. 4x2 means two hits of 4.");
    DrawLine(assets, 3, assets.shieldIcon, "It gains that much Block.");
    DrawLine(assets, 4, assets.strengthIcon, "It gains Strength and hits harder from now on.");
    DrawLine(assets, 5, assets.weakIcon, "It puts a harmful status on you.");
    DrawLine(assets, 6, noIcon, "Hover over an enemy or your hero to read the details.");
}

static void DrawStatusPage(const Assets &assets)
{
    const Texture2D noIcon{};
    DrawLine(assets, 0, assets.strengthIcon, "Strength: every attack deals 1 more damage for each point.");
    DrawLine(assets, 1, assets.weakIcon, "Weak: deals 25% less damage. The number is how many turns are left.");
    DrawLine(assets, 2, assets.vulnerableIcon, "Vulnerable: takes 50% more damage. The number is how many turns are left.");
    DrawLine(assets, 3, assets.poisonIcon, "Poison: loses that much HP each turn, then 1 less. Archer cards add it.");
    DrawLine(assets, 4, assets.burnIcon, "Burn: loses that much HP each turn, then it is halved. Wizard cards add it.");
    DrawLine(assets, 5, assets.thornsIcon, "Thorns: every enemy hit on you hurts the attacker. Knight cards add it.");
    DrawLine(assets, 6, noIcon, "Exhaust: the card is removed from your deck until the battle ends.");
}

static void DrawMapPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.combatRoom, "Battle: win to earn gold and pick one new card.");
    DrawLine(assets, 1, assets.eliteRoom, "Elite: a harder battle that also gives a relic.");
    DrawLine(assets, 2, assets.restRoom, "Campfire: heal 20 HP or upgrade a card.");
    DrawLine(assets, 3, assets.shopRoom, "Shop: spend gold on cards and a relic.");
    DrawLine(assets, 4, assets.eventRoom, "Event: make a choice for a reward or a price.");
    DrawLine(assets, 5, assets.treasureRoom, "Treasure: a free relic.");
    DrawLine(assets, 6, assets.bossRoom, "Boss: the last room of a tower. Beat both towers to win the run.");
}

static void DrawSpecialRoomPage(const Assets &assets)
{
    const Texture2D noIcon{};
    DrawLine(assets, 0, assets.forgeRoom, "Forge: upgrade one card for free.");
    DrawLine(assets, 1, assets.shrineRoom, "Shrine: pay HP or a card to get a relic.");
    DrawLine(assets, 2, assets.arenaRoom, "Arena: an elite battle with a special rule. It gives extra gold.");
    DrawLine(assets, 3, noIcon, "An upgraded card has a + after its name and is stronger.");
    DrawLine(assets, 4, noIcon, "X cards spend all your Energy and repeat once for each point.");
}

static void DrawRunPage(const Assets &assets)
{
    const Texture2D noIcon{};
    DrawLine(assets, 0, assets.heartIcon, "Your HP stays the same between rooms. At 0 HP the run is over.");
    DrawLine(assets, 1, assets.goldIcon, "Gold comes from battles and events. Spend it in shops.");
    DrawLine(assets, 2, assets.treasureRoom, "Relics give a bonus for the whole run. Hover over a relic to read it.");
    DrawLine(assets, 3, assets.mapHero, "On the map, click a room joined to yours to move there.");
    DrawLine(assets, 4, noIcon, "Deck (or D) shows every card you own.");
    DrawLine(assets, 5, noIcon, "The game saves after each finished room. Use Continue on the main menu.");
    DrawLine(assets, 6, noIcon, "Menu (or Esc) opens the pause menu with settings and this guide.");
}

static const char *GetPageTitle(int page)
{
    switch (page)
    {
    case 0:
        return "Your turn";
    case 1:
        return "Block and enemies";
    case 2:
        return "Statuses";
    case 3:
        return "The map";
    case 4:
        return "Special rooms";
    default:
        return "Your run";
    }
}

static void DrawPage(int page, const Assets &assets)
{
    switch (page)
    {
    case 0:
        DrawTurnPage(assets);
        break;
    case 1:
        DrawEnemyPage(assets);
        break;
    case 2:
        DrawStatusPage(assets);
        break;
    case 3:
        DrawMapPage(assets);
        break;
    case 4:
        DrawSpecialRoomPage(assets);
        break;
    default:
        DrawRunPage(assets);
        break;
    }
}

void DrawHelpScreen(int page, const Assets &assets)
{
    Rectangle board = GetBoard();
    float centerX = screenWidth / 2.0f;
    DrawScreenShade(helpShade);
    DrawBoard(assets, board, GetPageTitle(page));
    DrawPage(page, assets);

    DrawTextCenter(assets.font, TextFormat("%d / %d", page + 1, helpPageCount), {centerX, board.y + pageNumberY}, smallText, peachColor);
    DrawPageButtons(assets, boardY + buttonsY, page, helpPageCount, "Back");
}
