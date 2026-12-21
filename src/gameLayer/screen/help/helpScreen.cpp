#include <algorithm>
#include <raylib.h>
#include "helpScreen.h"
#include "gameConfig.h"
#include "screen/cardView.h"
#include "screen/ui/healthBar.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int helpPageCount = 7;
const float boardWidth = 1524.0f;
const float boardHeight = 864.0f;
const float boardY = 130.0f;
const float firstLineY = 130.0f;
const float lineGap = 68.0f;
const float iconX = 110.0f;
const float textX = 170.0f;
const float helpIconScale = 4.0f;
const float textMargin = 60.0f;
const float pictureIndent = 300.0f;
const float pictureX = 230.0f;
const float pictureTop = 160.0f;
const float pipsBelowCard = 48.0f;
const float pipGap = 72.0f;
const float pipScale = 5.0f;
const float enemyFeetY = 390.0f;
const float enemyBarY = 46.0f;
const float enemyBarWidth = 192.0f;
const float enemyBarHeight = 36.0f;
const float intentAboveFeet = 150.0f;
const float buttonsY = 706.0f;
const float clashDiceUp = 60.0f;
const float clashDiceGap = 70.0f;
const float clashDiceScale = 6.0f;
const float clashSlashDown = 130.0f;
const float pageNumberY = 670.0f;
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

static void DrawLine(const Assets &assets, int row, Texture2D icon, const char *text, float indent = 0.0f)
{
    Rectangle board = GetBoard();
    float y = board.y + firstLineY + row * lineGap;
    float x = board.x + indent;
    if (icon.id != 0)
    {
        DrawIcon(icon, {x + iconX, y + smallText / 2.0f}, helpIconScale, WHITE);
    }
    DrawTextLeftFit(assets.font, text, {x + textX, y}, smallText, boardWidth - indent - textX - textMargin, textColor);
}

static void DrawTurnPicture(const Assets &assets)
{
    Rectangle board = GetBoard();
    float centerX = board.x + pictureX;
    Rectangle card{centerX - cardWidth / 2.0f, board.y + pictureTop, cardWidth, cardHeight};
    DrawSelection(assets, card);
    DrawCardFace(assets, {CardId::Strike, false}, card, WHITE, textColor);
    for (int i = 0; i < 3; i++)
    {
        DrawIcon(assets.energyFull, {centerX + (i - 1) * pipGap, card.y + card.height + pipsBelowCard}, pipScale, WHITE);
    }
}

static void DrawEnemyPicture(const Assets &assets)
{
    Rectangle board = GetBoard();
    Vector2 feet{board.x + pictureX, board.y + enemyFeetY};
    HealthBar bar;
    ResetHealthBar(bar, 20);
    DrawSprite(GetEnemySprites(assets, EnemyId::Skeleton).idle, GetLoopFrame(GetEnemySprites(assets, EnemyId::Skeleton).idle, static_cast<float>(GetTime())), feet, true, WHITE);
    DrawHealthBar(assets, bar, {feet.x, feet.y + enemyBarY}, enemyBarWidth, enemyBarHeight, 36);
    DrawIntentIcon(assets, assets.swordIcon, "4x2", {feet.x, feet.y - intentAboveFeet});
}

static void DrawTurnPage(const Assets &assets)
{
    DrawTurnPicture(assets);
    DrawLine(assets, 0, assets.walkedStep, "You start with 5 cards and 3 Energy. Each turn you draw 2 cards and get 2 Energy back. Unused Energy is kept.", pictureIndent);
    DrawLine(assets, 1, assets.walkedStep, "Click a card, then an enemy skill. Cards that only boost you play at once.", pictureIndent);
    DrawLine(assets, 2, assets.walkedStep, "Hover over a card to see its Energy cost and what it does.", pictureIndent);
    DrawLine(assets, 3, assets.walkedStep, "Attacks deal damage. Skills protect or help you. Powers last the whole battle.", pictureIndent);
    DrawLine(assets, 4, assets.walkedStep, "Press End Turn (or E) when you are done. Cards left in hand stay for the next turn.", pictureIndent);
    DrawLine(assets, 5, assets.walkedStep, "Keys: 1-9 select a card, Left/Right change target, Enter play, Esc cancel.", pictureIndent);
}

static void DrawEnemyPage(const Assets &assets)
{
    DrawEnemyPicture(assets);
    DrawLine(assets, 0, assets.walkedStep, "The pictures above each enemy are the skills it will use after you end your turn:", pictureIndent);
    DrawLine(assets, 1, assets.swordIcon, "A red die is an attack: it rolls in that range. Two dice mean two hits.", pictureIndent);
    DrawLine(assets, 2, assets.shieldIcon, "It gains that much Block.", pictureIndent);
    DrawLine(assets, 3, assets.strengthIcon, "It gains Strength and hits harder from now on.", pictureIndent);
    DrawLine(assets, 4, assets.weakIcon, "It puts a harmful status on you.", pictureIndent);
    DrawLine(assets, 5, assets.walkedStep, "Blue die: guard, its roll is taken off the enemy hit. Green die: evade, win and it stays for the next hit. Gold die: counter, kept for skills you left alone.", pictureIndent);
    DrawLine(assets, 6, assets.walkedStep, "Damage on cards and enemy intents already includes Strength, Weak and Vulnerable.", pictureIndent);
}

static void DrawClashPicture(const Assets &assets)
{
    Rectangle board = GetBoard();
    Vector2 center{board.x + pictureX, board.y + enemyFeetY - clashDiceUp};
    DrawIcon(assets.dieHero, {center.x - clashDiceGap, center.y}, clashDiceScale, WHITE);
    DrawTextCenter(assets.font, "9", {center.x - clashDiceGap, center.y}, bigText, inkColor);
    DrawIcon(assets.dieEnemy, {center.x + clashDiceGap, center.y}, clashDiceScale, WHITE);
    DrawTextCenter(assets.font, "6", {center.x + clashDiceGap, center.y}, bigText, textColor);
    DrawIcon(assets.slashIcon, {center.x, center.y + clashSlashDown}, clashDiceScale, WHITE);
}

static void DrawClashPage(const Assets &assets)
{
    DrawClashPicture(assets);
    DrawLine(assets, 0, assets.swordIcon, "A card can have several dice. They are used from left to right. On hit effects need that die to land.", pictureIndent);
    DrawLine(assets, 1, assets.dieHero, "Play cards to plan your turn. Nothing happens until you end the turn.", pictureIndent);
    DrawLine(assets, 2, assets.slashIcon, "Click a card, then an enemy skill. The dice clash: the higher roll wins.", pictureIndent);
    DrawLine(assets, 3, assets.dieEnemy, "Guard cards also need a skill. Cards that only boost you are free. Skills left alone hit you.", pictureIndent);
    DrawLine(assets, 4, assets.walkedStep, "The boxes beside you are your speed slots: each dice card sits in one. Every enemy skill points at one of your slots. A card in that slot always clashes with it.", pictureIndent);
    DrawLine(assets, 5, assets.strengthIcon, "A faster slot can steal a skill aimed elsewhere (gold line). If it is not faster, your card hits freely and the skill still hits you.", pictureIndent);
    DrawLine(assets, 6, assets.shieldIcon, "The turn runs from the fastest to the slowest. Extra cards on a skill hit freely. Clashes raise Emotion: each level gives 1 more max Energy and refills it.", pictureIndent);
}

static void DrawStatusPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.strengthIcon, "Strength: the first die of every attack card rolls 1 higher for each point.");
    DrawLine(assets, 1, assets.weakIcon, "Weak: deals 25% less damage. The number is how many turns are left.");
    DrawLine(assets, 2, assets.vulnerableIcon, "Vulnerable: takes 50% more damage. The number is how many turns are left.");
    DrawLine(assets, 3, assets.poisonIcon, "Poison: loses that much HP each turn, then 1 less. Archer cards add it.");
    DrawLine(assets, 4, assets.burnIcon, "Burn: loses that much HP each turn, then it is halved. Wizard cards add it.");
    DrawLine(assets, 5, assets.thornsIcon, "Thorns: every enemy hit on you hurts the attacker. Knight cards add it.");
    DrawLine(assets, 6, assets.walkedStep, "Exhaust: the card is removed from your deck until the battle ends.");
}

static void DrawMapPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.combatRoom, "Battle: win to earn gold and pick one new card.");
    DrawLine(assets, 1, assets.eliteRoom, "Elite: a harder battle that also gives a relic.");
    DrawLine(assets, 2, assets.restRoom, "Campfire: heal HP or upgrade a card.");
    DrawLine(assets, 3, assets.shopRoom, "Shop: spend gold on cards and a relic.");
    DrawLine(assets, 4, assets.eventRoom, "Event: make a choice for a reward or a price.");
    DrawLine(assets, 5, assets.treasureRoom, "Treasure: a free relic.");
    DrawLine(assets, 6, assets.bossRoom, "Boss: the last room of a tower. Beat all three towers to win the run.");
}

static void DrawSpecialRoomPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.forgeRoom, "Forge: upgrade one card for free.");
    DrawLine(assets, 1, assets.shrineRoom, "Shrine: pay HP or a card to get a relic.");
    DrawLine(assets, 2, assets.arenaRoom, "Arena: an elite battle with a special rule. It gives extra gold.");
    DrawLine(assets, 3, assets.walkedStep, "An upgraded card has a + after its name and is stronger.");
    DrawLine(assets, 4, assets.walkedStep, "X cards spend up to 3 Energy and repeat once for each point.");
}

static void DrawRunPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.heartIcon, "HP carries over between rooms and refills in a new tower. At 0 HP the run ends.");
    DrawLine(assets, 1, assets.goldIcon, "Gold comes from battles and events. Spend it in shops.");
    DrawLine(assets, 2, assets.treasureRoom, "Relics give a bonus for the whole run. Hover over a relic to read it.");
    DrawLine(assets, 3, assets.mapHero, "On the map, click a room joined to yours to move there.");
    DrawLine(assets, 4, assets.walkedStep, "Deck (or D) shows every card you own.");
    DrawLine(assets, 5, assets.walkedStep, "The game saves after each finished room. Use Continue on the main menu.");
    DrawLine(assets, 6, assets.walkedStep, "Menu (or Esc) opens the pause menu with settings and this guide.");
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
        return "Clashing";
    case 3:
        return "Statuses";
    case 4:
        return "The map";
    case 5:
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
        DrawClashPage(assets);
        break;
    case 3:
        DrawStatusPage(assets);
        break;
    case 4:
        DrawMapPage(assets);
        break;
    case 5:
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
