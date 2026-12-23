#include <algorithm>
#include <sstream>
#include <string>
#include <raylib.h>
#include "helpScreen.h"
#include "combat/enemies/enemy.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/battle/intentView.h"
#include "cards/cardDatabase.h"
#include "screen/cardView.h"
#include "screen/ui/healthBar.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int helpPageCount = 10;
const float boardWidth = 1524.0f;
const float boardHeight = 864.0f;
const float boardY = 130.0f;
const float firstLineY = 118.0f;
const float lineGap = 54.0f;
const float iconX = 110.0f;
const float textX = 170.0f;
const float helpIconScale = 3.0f;
const float textMargin = 60.0f;
const float buttonsY = 706.0f;
const float pageNumberY = 670.0f;
const unsigned char helpShade = 200;
const Rectangle helpButton{1602.0f, 8.0f, 100.0f, 100.0f};
const float helpButtonScale = 2.0f;

const float pictureLeft = 70.0f;
const float pictureTop = 124.0f;
const float pictureWidth = 600.0f;
const float pictureHeight = 520.0f;
const float pictureShade = 0.6f;
const float pictureEdge = 3.0f;
const float stepLeft = 720.0f;
const float stepNumberWidth = 56.0f;
const float stepText = 36.0f;
const float stepLine = 44.0f;
const float stepGap = 30.0f;
const float stepRight = 64.0f;

const float tileScale = 4.0f;
const float tileDieScale = 2.0f;
const float tileDieOut = 6.0f;
const float tileDieNumber = 22.0f;
const float tilePipDown = 26.0f;
const float tileRangeDown = 40.0f;
const float slotWidth = 96.0f;
const float slotHeight = 112.0f;
const float slotStep = 116.0f;
const float lineWidth = 5.0f;
const float lineEdge = 2.0f;
const float lineRise = 110.0f;
const float bigDieScale = 6.0f;
const float pointerScale = 8.0f;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

bool IsHelpRequested()
{
    return IsKeyPressed(KEY_H) || IsClicked(helpButton);
}

void DrawHelpButton(const Assets &assets)
{
    Vector2 center{helpButton.x + helpButton.width / 2.0f, helpButton.y + helpButton.height / 2.0f};
    DrawIcon(assets.scrollProp, center, helpButtonScale, WHITE);
    DrawTextOutlined(assets.font, "?", {center.x + smallText / 2.0f, center.y + smallText}, smallText, IsHovered(helpButton) ? goldColor : textColor);
}

ScreenAction UpdateHelpScreen(int &page)
{
    if (UpdatePageButtons(boardY + buttonsY, page, helpPageCount) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_H))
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
        DrawIcon(icon, {board.x + iconX, y + smallText / 2.0f}, helpIconScale, WHITE);
    }
    DrawTextLeftFit(assets.font, text, {board.x + textX, y}, smallText, boardWidth - textX - textMargin, textColor);
}

static float DrawWrapped(const Font &font, const char *text, Vector2 topLeft, float maxWidth)
{
    std::istringstream words(Tr(text));
    std::string word;
    std::string line;
    float y = topLeft.y;
    while (words >> word)
    {
        std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureTextEx(font, longer.c_str(), stepText, 0.0f).x > maxWidth)
        {
            DrawTextEx(font, line.c_str(), {topLeft.x, y}, stepText, 0.0f, textColor);
            y += stepLine;
            line = word;
        }
        else
        {
            line = longer;
        }
    }
    DrawTextEx(font, line.c_str(), {topLeft.x, y}, stepText, 0.0f, textColor);
    return y + stepLine - topLeft.y;
}

static void DrawSteps(const Assets &assets, const char *const steps[], int count)
{
    Rectangle board = GetBoard();
    float x = board.x + stepLeft;
    float y = board.y + pictureTop;
    for (int i = 0; i < count; i++)
    {
        DrawTextEx(assets.font, TextFormat("%d", i + 1), {x, y}, stepText, 0.0f, goldColor);
        y += DrawWrapped(assets.font, steps[i], {x + stepNumberWidth, y}, boardWidth - stepLeft - stepNumberWidth - stepRight) + stepGap;
    }
}

static Vector2 DrawPictureBox()
{
    Rectangle board = GetBoard();
    Rectangle box{board.x + pictureLeft, board.y + pictureTop, pictureWidth, pictureHeight};
    DrawRectangleRec(box, Fade(inkColor, pictureShade));
    DrawRectangleLinesEx(box, pictureEdge, peachColor);
    return {box.x, box.y};
}

static void DrawNumber(const Assets &assets, int number, Vector2 center)
{
    DrawTextOutlined(assets.font, TextFormat("%d", number), center, bigText, goldColor);
}

static void DrawPointer(const Assets &assets, Vector2 center, float turn)
{
    Texture2D arrow = assets.targetArrow;
    Rectangle from{0.0f, 0.0f, static_cast<float>(arrow.width), static_cast<float>(arrow.height)};
    Rectangle to{center.x, center.y, arrow.width * pointerScale, arrow.height * pointerScale};
    DrawTexturePro(arrow, from, to, {to.width / 2.0f, to.height / 2.0f}, turn, WHITE);
}

static void DrawDie(const Assets &assets, Texture2D die, Vector2 center, int value, Color color)
{
    DrawIcon(die, center, bigDieScale, WHITE);
    DrawTextCenter(assets.font, TextFormat("%d", value), center, bigText, color);
}

static Rectangle DrawSkillTile(const Assets &assets, int move, IntentType type, Vector2 center, int speed, const char *range)
{
    Texture2D picture = assets.skills[static_cast<int>(EnemyId::Skeleton)][move];
    Rectangle tile{center.x - picture.width * tileScale / 2.0f, center.y - picture.height * tileScale / 2.0f, picture.width * tileScale, picture.height * tileScale};
    DrawSkillPicture(picture, center, tileScale, type, WHITE);
    Vector2 corner{tile.x - tileDieOut + 8.0f * tileDieScale, tile.y - tileDieOut + 8.0f * tileDieScale};
    DrawIcon(assets.dieEnemy, corner, tileDieScale, WHITE);
    DrawTextCenter(assets.font, TextFormat("%d", speed), corner, tileDieNumber, textColor);
    float under = tile.y + tile.height;
    DrawIcon(type == IntentType::Defend ? assets.dieBlockPips : assets.dieEnemyPips, {center.x, under + tilePipDown}, tileDieScale, WHITE);
    DrawTextOutlined(assets.font, range, {center.x, under + tilePipDown + tileRangeDown}, smallText, textColor);
    return tile;
}

static Rectangle DrawSlot(const Assets &assets, Vector2 center, int speed, bool chosen)
{
    Rectangle slot{center.x - slotWidth / 2.0f, center.y - slotHeight / 2.0f, slotWidth, slotHeight};
    DrawRectangleRec(slot, Fade(inkColor, pictureShade));
    DrawRectangleLinesEx(slot, pictureEdge, chosen ? goldColor : peachColor);
    Vector2 corner{slot.x - tileDieOut + 8.0f * tileDieScale, slot.y - tileDieOut + 8.0f * tileDieScale};
    DrawIcon(assets.dieHero, corner, tileDieScale, WHITE);
    DrawTextCenter(assets.font, TextFormat("%d", speed), corner, tileDieNumber, inkColor);
    return slot;
}

static void DrawAimLine(Rectangle tile, Rectangle slot, Color color)
{
    Vector2 from{tile.x, tile.y + tile.height / 2.0f};
    Vector2 to{slot.x + slot.width / 2.0f, slot.y};
    Vector2 bend{(from.x + to.x) / 2.0f, std::min(from.y, to.y) - lineRise};
    DrawSplineSegmentBezierQuadratic(from, bend, to, lineWidth + lineEdge * 2.0f, inkColor);
    DrawSplineSegmentBezierQuadratic(from, bend, to, lineWidth, color);
}

static void DrawCardDie(const Assets &assets, Texture2D die, Vector2 under, const char *range)
{
    DrawIcon(die, {under.x, under.y + 30.0f}, tileDieScale, WHITE);
    DrawTextOutlined(assets.font, range, {under.x, under.y + 66.0f}, stepText, textColor);
}

static void DrawTurnPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Rectangle card{box.x + 56.0f, box.y + 40.0f, cardWidth, cardHeight};
    DrawSelection(assets, card);
    DrawCardFace(assets, {CardId::Strike, false}, card, WHITE, textColor);
    DrawNumber(assets, 1, {card.x + card.width / 2.0f, card.y + card.height + 44.0f});
    DrawPointer(assets, {box.x + 310.0f, box.y + 150.0f}, -90.0f);
    Rectangle tile = DrawSkillTile(assets, 2, IntentType::Attack, {box.x + 440.0f, box.y + 130.0f}, 3, "2-6");
    DrawNumber(assets, 2, {tile.x + tile.width / 2.0f, card.y + card.height + 44.0f});
    DrawNumber(assets, 3, {box.x + 110.0f, box.y + 440.0f});
    DrawButton(assets, {box.x + 170.0f, box.y + 398.0f, 320.0f, buttonHeight}, "End Turn", true);

    const char *const steps[] = {
        "Click a card in your hand.",
        "Click the enemy skill you want to fight. You can place several cards.",
        "Press End Turn (or E). Both sides roll their dice and the higher roll wins.",
        "Skills you leave alone hit you directly.",
    };
    DrawSteps(assets, steps, 4);
}

static void DrawCardPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Rectangle strike{box.x + 96.0f, box.y + 36.0f, cardWidth, cardHeight};
    Rectangle defend{box.x + 336.0f, box.y + 36.0f, cardWidth, cardHeight};
    DrawCardFace(assets, {CardId::Strike, false}, strike, WHITE, textColor);
    DrawCostBadge(assets, {strike.x, strike.y}, GetCard({CardId::Strike, false}));
    DrawCardDie(assets, assets.dieHeroPips, {strike.x + 40.0f, strike.y + cardHeight}, "3-9");
    DrawCardDie(assets, assets.dieHeroPips, {strike.x + 128.0f, strike.y + cardHeight}, "2-6");
    DrawCardFace(assets, {CardId::Defend, false}, defend, WHITE, textColor);
    DrawCostBadge(assets, {defend.x, defend.y}, GetCard({CardId::Defend, false}));
    DrawCardDie(assets, assets.dieBlockPips, {defend.x + 40.0f, defend.y + cardHeight}, "3-7");
    DrawCardDie(assets, assets.dieCounterPips, {defend.x + 128.0f, defend.y + cardHeight}, "2-6");
    for (int i = 0; i < 5; i++)
    {
        DrawIcon(i < 3 ? assets.energyFull : assets.energyEmpty, {box.x + pictureWidth / 2.0f + (i - 2) * 72.0f, box.y + 450.0f}, 5.0f, WHITE);
    }

    const char *const steps[] = {
        "The flame in the corner of a card is its Energy cost. Your Energy is shown at the bottom left.",
        "White dice attack, blue dice guard, gold dice are kept until the turn ends to guard skills that act later. The two numbers are the lowest and highest roll.",
        "Dice are used from left to right, one against each die of the enemy skill.",
        "Each turn every hero draws 1 card and gets 1 Energy back for each speed die. Unused cards and Energy are kept.",
    };
    DrawSteps(assets, steps, 4);
}

static void DrawEnemyPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Vector2 feet{box.x + pictureWidth / 2.0f, box.y + 440.0f};
    const SpriteSheet &idle = GetEnemySprites(assets, EnemyId::Skeleton).idle;
    HealthBar bar;
    ResetHealthBar(bar, 21);
    DrawSprite(idle, GetLoopFrame(idle, static_cast<float>(GetTime())), feet, true, WHITE);
    DrawHealthBar(assets, bar, {feet.x, feet.y + 40.0f}, 192.0f, 36.0f, 21);
    DrawSkillTile(assets, 0, IntentType::Defend, {feet.x - 62.0f, box.y + 96.0f}, 3, "1-3");
    DrawSkillTile(assets, 2, IntentType::Attack, {feet.x + 62.0f, box.y + 96.0f}, 3, "2-6");

    const char *const steps[] = {
        "The tiles above an enemy are the skills it will use this turn.",
        "Under each tile are its dice: red attacks, blue guards. The numbers are the lowest and highest roll.",
        "The number in the corner of a tile is the speed of that skill.",
        "Move the mouse over an enemy to read its skills in words.",
    };
    DrawSteps(assets, steps, 4);
}

static void DrawClashPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    float middle = box.x + pictureWidth / 2.0f;
    DrawDie(assets, assets.dieHero, {middle - 130.0f, box.y + 120.0f}, 7, inkColor);
    DrawTextOutlined(assets.font, "VS", {middle, box.y + 120.0f}, bigText, textColor);
    DrawDie(assets, assets.dieEnemy, {middle + 130.0f, box.y + 120.0f}, 4, textColor);
    DrawPointer(assets, {middle, box.y + 250.0f}, 0.0f);
    DrawDie(assets, assets.dieHero, {middle - 130.0f, box.y + 390.0f}, 7, inkColor);
    DrawIcon(assets.slashIcon, {middle, box.y + 390.0f}, bigDieScale, WHITE);
    DrawIcon(assets.dieBroken, {middle + 130.0f, box.y + 390.0f}, bigDieScale * 2.0f, WHITE);

    const char *const steps[] = {
        "Each of your dice fights one die of the enemy skill, from left to right.",
        "The higher roll wins and takes effect. The losing die breaks. A dodge die that wins dodges the whole hit and is used again.",
        "A guard die deals no damage: its roll is taken off the enemy hit. An enemy guard die (blue) stops your hit unless you roll higher.",
        "Attack dice with nothing left to fight hit directly. Guard dice with nothing to fight are wasted.",
    };
    DrawSteps(assets, steps, 4);
}

static void DrawSpeedPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Rectangle tile = DrawSkillTile(assets, 2, IntentType::Attack, {box.x + 500.0f, box.y + 150.0f}, 3, "2-6");
    Rectangle slots[3];
    const int speeds[] = {5, 2, 1};
    for (int i = 0; i < 3; i++)
    {
        slots[i] = DrawSlot(assets, {box.x + 100.0f + i * slotStep, box.y + 360.0f}, speeds[i], i == 0);
    }
    DrawAimLine(tile, slots[2], redColor);
    DrawAimLine(tile, slots[0], goldColor);
    DrawAimLine(tile, slots[1], textColor);
    DrawTextOutlined(assets.font, "Speed", {box.x + 100.0f + slotStep, box.y + 460.0f}, smallText, peachColor);

    const char *const steps[] = {
        "Speed dice: 3 for a lone hero, 2 each in a pair, 1 each in a team of 3. Click a hero or press Tab to see their hand.",
        "The red line shows which speed die an enemy skill aims at. A card on that die always fights it.",
        "A card in a faster slot can fight the skill too (gold line). Here 5 is faster than 3.",
        "If your slot is slower and not aimed at (white line, 2 is slower than 3), your card hits directly and the skill still hits the aimed hero.",
    };
    DrawSteps(assets, steps, 4);
}

static void DrawStatusPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.strengthIcon, "Strength: the first die of every attack card rolls 1 higher for each point.");
    DrawLine(assets, 1, assets.weakIcon, "Weak: deals 25% less damage. The number is how many turns are left.");
    DrawLine(assets, 2, assets.vulnerableIcon, "Vulnerable: takes 50% more damage. The number is how many turns are left.");
    DrawLine(assets, 3, assets.poisonIcon, "Poison: loses that much HP at the end of each turn, then 1 less. Archer cards add it.");
    DrawLine(assets, 4, assets.burnIcon, "Burn: loses that much HP at the end of each turn, then it is halved. Wizard cards add it.");
    DrawLine(assets, 5, assets.thornsIcon, "Thorns: every enemy die that hits you costs that enemy HP. Knight cards add it.");
    DrawLine(assets, 6, assets.walkedStep, "Exhaust: the card is removed from your deck until the battle ends.");
}

static void DrawEnergyPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.energyFull, "Energy: each hero starts with 2 + 1 per speed die and gets 1 back per speed die each turn.");
    DrawLine(assets, 1, assets.energyFull, "X cards spend up to 3 Energy and repeat once for each point.");
    DrawLine(assets, 2, assets.dieHeroPips, "Emotion goes up each time one side wins a dice clash, even when you lose.");
    DrawLine(assets, 3, assets.energyFull, "Each Emotion level: that hero picks 1 of 3 Emotion pages, gets 1 more max Energy and refills it.");
    DrawLine(assets, 4, assets.energyFull, "Every 2 Emotion levels: 1 more Energy back each turn.");
    DrawLine(assets, 5, assets.dieHero, "A fallen hero can no longer play cards. The battle is lost only when every hero falls.");
    DrawLine(assets, 6, assets.walkedStep, "At Emotion level 3 that hero rolls 1 more speed die. Emotion starts again from 0 in every battle.");
}

static void DrawMapPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.combatRoom, "Battle: win to earn gold and pick one new card.");
    DrawLine(assets, 1, assets.eliteRoom, "Elite: a harder battle that also gives a relic.");
    DrawLine(assets, 2, assets.arenaRoom, "Arena: an elite battle with a special rule. It gives extra gold.");
    DrawLine(assets, 3, assets.restRoom, "Campfire: heal HP or upgrade a card.");
    DrawLine(assets, 4, assets.forgeRoom, "Forge: upgrade one card for free.");
    DrawLine(assets, 5, assets.shopRoom, "Shop: spend gold on cards and a relic.");
    DrawLine(assets, 6, assets.eventRoom, "Event: make a choice for a reward or a price.");
    DrawLine(assets, 7, assets.shrineRoom, "Shrine: pay HP or a card to get a relic.");
    DrawLine(assets, 8, assets.treasureRoom, "Treasure: a free relic.");
    DrawLine(assets, 9, assets.bossRoom, "Boss: the last room of a tower. Beat all three towers to win the run.");
}

static void DrawScreenPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.dieEnemyPips, "Red die under a speed slot: how many enemy skills aim at that slot and are not answered yet.");
    DrawLine(assets, 1, assets.dieHeroPips, "After you pick a card, a panel compares your dice with the enemy dice and shows your chance to win.");
    DrawLine(assets, 2, assets.dieBlockPips, "Stored: guard dice you keep. They block the skills you left alone.");
    DrawLine(assets, 3, assets.blockBadge, "Block (shield on an enemy HP bar): it stops that much damage first.");
    DrawLine(assets, 4, assets.strengthIcon, "Icons under a character are its statuses. Move the mouse over the character to read them.");
    DrawLine(assets, 5, assets.deckIcon, "Draw, Discard, Exhaust (bottom right) are your three piles. Click one to see its cards.");
    DrawLine(assets, 6, assets.energyFull, "Each hero has their own Energy: the flame next to their HP bar. Bottom left shows the hero whose hand you see.");
}

static void DrawRunPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.heartIcon, "HP carries over between rooms and refills in a new tower. The run ends when every hero falls.");
    DrawLine(assets, 1, assets.goldIcon, "Gold comes from battles and events. Spend it in shops.");
    DrawLine(assets, 2, assets.treasureRoom, "Relics give a bonus for the whole run. Hover over a relic to read it.");
    DrawLine(assets, 3, assets.mapHero, "On the map, click a room joined to yours to move there.");
    DrawLine(assets, 4, assets.walkedStep, "Deck (or D) shows every card you own.");
    DrawLine(assets, 5, assets.walkedStep, "After each boss a new friend joins (up to 3 heroes). The game saves after each room.");
    DrawLine(assets, 6, assets.walkedStep, "Guide (or H) opens this guide. Menu (or Esc) opens the pause menu.");
    DrawLine(assets, 7, assets.walkedStep, "An upgraded card has a + after its name and is stronger.");
}

static const char *GetPageTitle(int page)
{
    switch (page)
    {
    case 0:
        return "Your turn";
    case 1:
        return "Cards";
    case 2:
        return "Enemy skills";
    case 3:
        return "Dice clash";
    case 4:
        return "Speed";
    case 5:
        return "The battle screen";
    case 6:
        return "Energy and Emotion";
    case 7:
        return "Statuses";
    case 8:
        return "The map";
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
        DrawCardPage(assets);
        break;
    case 2:
        DrawEnemyPage(assets);
        break;
    case 3:
        DrawClashPage(assets);
        break;
    case 4:
        DrawSpeedPage(assets);
        break;
    case 5:
        DrawScreenPage(assets);
        break;
    case 6:
        DrawEnergyPage(assets);
        break;
    case 7:
        DrawStatusPage(assets);
        break;
    case 8:
        DrawMapPage(assets);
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
    DrawPageButtons(assets, boardY + buttonsY, page, helpPageCount, "Close");
}
