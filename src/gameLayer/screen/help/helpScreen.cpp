#include <algorithm>
#include <sstream>
#include <string>
#include <raylib.h>
#include "helpScreen.h"
#include "combat/enemies/enemy.h"
#include "combat/energy.h"
#include "combat/skillTone.h"
#include "assets/toneImage.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/battle/dashboardView.h"
#include "screen/battle/intentView.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "screen/cardView.h"
#include "screen/heroColor.h"
#include "screen/portraitView.h"
#include "screen/stage.h"
#include "screen/typeMark.h"
#include "screen/ui/healthBar.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int helpPageCount = 12;
const float ringDown = 252.0f;
const float ringSize = 170.0f;
const float ringCell = 6.0f;
const int ringCells = 9;
const int ringHead = 4;
const float ringMarkUp = 30.0f;
const float ringNameDown = 18.0f;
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
const Rectangle helpButton{1638.0f, 8.0f, 92.0f, 100.0f};
const float helpButtonScale = 2.0f;

const float pictureLeft = 70.0f;
const float pictureTop = 124.0f;
const float pictureWidth = 600.0f;
const float pictureHeight = 520.0f;
const float pictureShade = 0.6f;
const float pictureEdge = 6.0f;
const float stepLeft = 720.0f;
const float stepNumberWidth = 56.0f;
const float stepText = 36.0f;
const float stepLine = 44.0f;
const float stepGap = 18.0f;
const float stepRight = 64.0f;

const float tileScale = 4.0f;
const float tileDieScale = 2.0f;
const float tileDieOut = 6.0f;
const float tileDieNumber = 22.0f;
const float tilePipDown = 26.0f;
const float tileRangeDown = 40.0f;
const float lineWidth = 5.0f;
const float lineEdge = 2.0f;
const float lineRise = 60.0f;
const float heroLineX = 230.0f;
const int heroRows = 5;
const float heroRowTop = 96.0f;
const float heroRowGap = 112.0f;
const float heroColumnLeft = 64.0f;
const float heroColumnGap = 704.0f;
const float heroFaceSize = 92.0f;
const float heroTextLeft = 108.0f;
const float heroTextWidth = 572.0f;
const float heroNameText = 34.0f;
const float heroPassiveText = 28.0f;
const float heroPassiveLine = 29.0f;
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

static float DrawWrapped(const Font &font, const char *text, Vector2 topLeft, float maxWidth, float size = stepText, float lineHeight = stepLine)
{
    std::istringstream words(Tr(text));
    std::string word;
    std::string line;
    float y = topLeft.y;
    while (words >> word)
    {
        std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureTextEx(font, longer.c_str(), size, 0.0f).x > maxWidth)
        {
            DrawTextEx(font, line.c_str(), {topLeft.x, y}, size, 0.0f, textColor);
            y += lineHeight;
            line = word;
        }
        else
        {
            line = longer;
        }
    }
    DrawTextEx(font, line.c_str(), {topLeft.x, y}, size, 0.0f, textColor);
    return y + lineHeight - topLeft.y;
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
    DrawRectangleLinesEx(box, pictureEdge, unplayableTint);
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

static Rectangle DrawEnemyTile(const Assets &assets, int move, IntentType type, Vector2 center, int speed, const char *range)
{
    Texture2D picture = assets.skills[static_cast<int>(EnemyId::Skeleton)][move];
    Rectangle tile{center.x - basicPicture.x * tileScale / 2.0f, center.y - basicPicture.y * tileScale / 2.0f, basicPicture.x * tileScale, basicPicture.y * tileScale};
    Intent skill;
    skill.type = type;
    DrawIntentPicture(picture, center, tileScale, GetIntentTone(skill), WHITE);
    Vector2 corner{tile.x + tile.width + tileDieOut - 8.0f * tileDieScale, tile.y - tileDieOut + 8.0f * tileDieScale};
    DrawIcon(assets.speedEnemy, corner, tileDieScale, WHITE);
    DrawTextCenter(assets.font, TextFormat("%d", speed), corner, tileDieNumber, textColor);
    float under = tile.y + tile.height;
    DrawIcon(type == IntentType::Defend ? assets.dieBlockPips : assets.dieEnemyPips, {center.x, under + tilePipDown}, tileDieScale, WHITE);
    DrawTextOutlined(assets.font, range, {center.x, under + tilePipDown + tileRangeDown}, smallText, textColor);
    return tile;
}

static void DrawAimLine(Rectangle tile, Rectangle slot, Color color)
{
    Vector2 from{tile.x + tile.width / 2.0f, tile.y};
    Vector2 to{slot.x + slot.width / 2.0f, slot.y};
    Vector2 bend{(from.x + to.x) / 2.0f, std::min(from.y, to.y) - lineRise};
    DrawSplineSegmentBezierQuadratic(from, bend, to, lineWidth + lineEdge * 2.0f, inkColor);
    DrawSplineSegmentBezierQuadratic(from, bend, to, lineWidth, color);
}

static Rectangle DrawHeroTile(const Assets &assets, CardId card, Vector2 center)
{
    DeckCard id{card, false};
    DrawSkillPicture(assets, id, center, tileScale, WHITE);
    Rectangle tile{center.x - basicPicture.x * tileScale / 2.0f, center.y - basicPicture.y * tileScale / 2.0f, basicPicture.x * tileScale, basicPicture.y * tileScale};
    DrawSkillDice(assets, GetCardChips(GetCard(id)), {center.x, tile.y + tile.height}, textColor);
    return tile;
}

static void DrawTurnPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Rectangle card = DrawHeroTile(assets, CardId::Strike, {box.x + 140.0f, box.y + 150.0f});
    DrawNumber(assets, 1, {card.x + card.width / 2.0f, box.y + 330.0f});
    DrawPointer(assets, {box.x + 300.0f, box.y + 150.0f}, -90.0f);
    Rectangle tile = DrawEnemyTile(assets, 2, IntentType::Attack, {box.x + 450.0f, box.y + 150.0f}, 3, "2-6");
    DrawNumber(assets, 2, {tile.x + tile.width / 2.0f, box.y + 330.0f});
    DrawNumber(assets, 4, {box.x + 110.0f, box.y + 440.0f});
    DrawButton(assets, {box.x + 170.0f, box.y + 398.0f, 320.0f, buttonHeight}, "End Turn", true);

    const char *const steps[] = {
        "Click 1 of the 2 skills of each hero. It aims at the best enemy skill by itself.",
        "Or drag it onto an enemy skill. Hold a skill to defend, a portrait for specials.",
        "The boxes at the top show your skill, the chance to win and the enemy skill.",
        "Press End Turn (E). The faster side acts first and the dice are rolled.",
        "Auto (A) picks basic skills for the team. Special skills are left to you.",
    };
    DrawSteps(assets, steps, 5);
}

static void DrawSkillPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    const CardId shown[] = {CardId::Strike, CardId::ShieldBash, CardId::Defend};
    for (int i = 0; i < 3; i++)
    {
        DrawHeroTile(assets, shown[i], {box.x + 120.0f + i * 180.0f, box.y + 160.0f});
    }
    DrawIcon(assets.dieHeroPips, {box.x + 60.0f, box.y + 340.0f}, tileDieScale, WHITE);
    DrawTextLeft(assets.font, "Attack: deals its roll", {box.x + 96.0f, box.y + 322.0f}, stepText, textColor);
    DrawIcon(assets.dieBlockPips, {box.x + 60.0f, box.y + 384.0f}, tileDieScale, WHITE);
    DrawTextLeft(assets.font, "Guard: takes its roll off a hit", {box.x + 96.0f, box.y + 366.0f}, stepText, textColor);
    DrawIcon(assets.dieEvadePips, {box.x + 60.0f, box.y + 428.0f}, tileDieScale, WHITE);
    DrawTextLeft(assets.font, "Dodge: avoids the whole hit", {box.x + 96.0f, box.y + 410.0f}, stepText, textColor);
    DrawIcon(assets.dieCounterPips, {box.x + 60.0f, box.y + 472.0f}, tileDieScale, WHITE);
    DrawTextLeft(assets.font, "Counter: guards and hits back", {box.x + 96.0f, box.y + 454.0f}, stepText, textColor);

    const char *const steps[] = {
        "Each hero has exactly 3 attack skills. Every turn 2 random ones come from the bag.",
        "The bag holds 3 of the first skill, 2 of the second, 1 of the strong third.",
        "Hold a skill: it turns into guard, dodge or counter. Hold again to undo.",
        "These 4 skills are fixed. They cost nothing and can only be upgraded once each.",
        "Corner sign: hit type. Colour: heart. Signs by an HP bar: weak, +50% each.",
    };
    DrawSteps(assets, steps, 5);
}

static void DrawSpecialPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    const CardId shown[] = {CardId::ShieldCharge, CardId::GuardianBlade, CardId::Execute};
    for (int i = 0; i < highestTier; i++)
    {
        Rectangle tile = DrawHeroTile(assets, shown[i], {box.x + 120.0f + i * 180.0f, box.y + 130.0f});
        DrawTextOutlined(assets.font, TextFormat("%d", GetEnergyCost(GetCard(shown[i]))), {tile.x + tile.width, tile.y}, bigText, goldColor);
    }
    DrawEnergyCells({box.x + 180.0f, box.y + 344.0f}, 8, 5);

    const char *const steps[] = {
        "Your team gets 2 energy every turn, and 1 more for each skill that wins a clash.",
        "Attack, guard, dodge and counter all count, once per skill. A free hit gives none.",
        "Special skills cost 3, 5 or 8 energy by tier. The team shares it and keeps up to 10.",
        "Hold a portrait to open them. The chosen one replaces the lower skill.",
        "A special skill works once, then it is gone. Get more in shops and events.",
    };
    DrawSteps(assets, steps, 5);
}

static void DrawRingArrow(Vector2 start, float stepX, float stepY)
{
    for (int i = 0; i < ringCells; i++)
    {
        DrawRectangleRec({start.x + stepX * i * ringCell, start.y + stepY * i * ringCell, ringCell, ringCell}, textColor);
    }
    Vector2 tip{start.x + stepX * (ringCells - 1) * ringCell, start.y + stepY * (ringCells - 1) * ringCell};
    for (int i = 1; i <= ringHead; i++)
    {
        DrawRectangleRec({tip.x - stepX * i * ringCell, tip.y, ringCell, ringCell}, textColor);
        DrawRectangleRec({tip.x, tip.y - stepY * i * ringCell, ringCell, ringCell}, textColor);
    }
}

static void DrawHeartPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Vector2 middle{box.x + pictureWidth / 2.0f, box.y + ringDown};
    const Vector2 places[heartCount] = {{0.0f, -ringSize}, {ringSize, 0.0f}, {0.0f, ringSize}, {-ringSize, 0.0f}};
    for (int i = 0; i < heartCount; i++)
    {
        Heart heart = static_cast<Heart>(i);
        Vector2 next = places[(i + 1) % heartCount];
        Vector2 center{middle.x + places[i].x, middle.y + places[i].y};
        float stepX = next.x > places[i].x ? 1.0f : -1.0f;
        float stepY = next.y > places[i].y ? 1.0f : -1.0f;
        Vector2 between{middle.x + (places[i].x + next.x) / 2.0f, middle.y + (places[i].y + next.y) / 2.0f};
        DrawRingArrow({between.x - stepX * ringCells * ringCell / 2.0f, between.y - stepY * ringCells * ringCell / 2.0f}, stepX, stepY);
        DrawHeartMark(heart, {center.x, center.y - ringMarkUp}, inkColor, WHITE);
        DrawTextOutlined(assets.font, GetHeartName(heart), {center.x, center.y + ringNameDown}, bigText, GetToneColor(GetHeartTone(heart)));
    }

    const char *const steps[] = {
        "Every hero, enemy and skill has a heart, shown by its colour.",
        "Arrows show who beats whom: Guile, Fury, Valor, Dream, then Guile again.",
        "A skill that beats the heart of its target deals 50% more. The other way: 50% less.",
        "Hit type counts too, so both together can reach +100%.",
        "In events, a hero with the wanted heart needs 7 less. A hero who knows the place always succeeds.",
    };
    DrawSteps(assets, steps, 5);
}

static void DrawEnemyPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Vector2 feet{box.x + pictureWidth / 2.0f, box.y + 440.0f};
    const SpriteSheet &idle = GetEnemySprites(assets, EnemyId::Skeleton).idle;
    HealthBar bar;
    ResetHealthBar(bar, 21);
    DrawSprite(idle, GetLoopFrame(idle, static_cast<float>(GetTime())), feet, true, WHITE);
    DrawFighterBar(assets, bar, {feet.x, feet.y + 40.0f}, 126.0f, 21);
    DrawEnemyTile(assets, 0, IntentType::Defend, {feet.x - 62.0f, box.y + 96.0f}, 3, "1-3");
    DrawEnemyTile(assets, 2, IntentType::Attack, {feet.x + 62.0f, box.y + 96.0f}, 3, "2-6");

    const char *const steps[] = {
        "The tiles above an enemy are the skills it will use this turn.",
        "The small squares are its dice: red attacks, blue guards. Hover over a skill to see the numbers.",
        "The arrow in the corner is its speed. Elites and bosses use several skills in one turn.",
        "Elites and bosses announce a special skill one turn early: look for Next above them.",
        "Every enemy has its own trait. Hold the mouse on it to read the trait and its weak points.",
    };
    DrawSteps(assets, steps, 5);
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
        "Your dice fight the dice of the enemy skill one by one, from top to bottom.",
        "The higher roll wins and hits. The losing die breaks. On a tie both break.",
        "Blue enemy dice guard a special skill. Beat the last one and the skill is cancelled.",
        "Dice with nothing left to fight hit freely. Guard dice become Block for this turn.",
        "Winning clashes raises Morale: every die rolls higher. Losing lowers it.",
    };
    DrawSteps(assets, steps, 5);
}

static void DrawSpeedPage(const Assets &assets)
{
    Vector2 box = DrawPictureBox();
    Rectangle enemy = DrawEnemyTile(assets, 2, IntentType::Attack, {box.x + 480.0f, box.y + 220.0f}, 3, "2-6");
    const CardId shown[] = {CardId::Shoot, CardId::Strike};
    const int speeds[] = {5, 2};
    for (int i = 0; i < 2; i++)
    {
        Rectangle tile = DrawHeroTile(assets, shown[i], {box.x + 100.0f + i * 170.0f, box.y + 300.0f});
        if (i == 0)
        {
            DrawAimLine(tile, enemy, GetHeroColor(CharacterId::Archer));
        }
        Vector2 corner{tile.x + tileDieOut, tile.y + tileDieOut};
        DrawIcon(assets.speedHero, corner, tileDieScale, WHITE);
        DrawTextOutlined(assets.font, TextFormat("%d", speeds[i]), corner, stepText, textColor);
    }

    const char *const steps[] = {
        "Every hero and every enemy skill rolls a speed each turn (the number in the small arrow).",
        "A red frame means nobody stops that attack. A tick means a hero fights it, in the colour of the strip.",
        "The hero it aims at can always clash with it. Another hero must be faster: 5 is above 3.",
        "A slower hero hits freely, but the enemy skill still hits its target.",
    };
    DrawSteps(assets, steps, 4);
}

static void DrawHeroesPage(const Assets &assets)
{
    Rectangle board = GetBoard();
    for (int i = 0; i < characterCount; i++)
    {
        CharacterId id = static_cast<CharacterId>(i);
        const CharacterDefinition &hero = GetCharacter(id);
        float x = board.x + heroColumnLeft + (i / heroRows) * heroColumnGap;
        float y = board.y + heroRowTop + (i % heroRows) * heroRowGap;
        DrawPortrait(assets, id, {x, y, heroFaceSize, heroFaceSize}, WHITE, peachColor);
        DrawTextLeftFit(assets.font, TextFormat("%s: %s", DescribeHeroName(hero).c_str(), Tr(hero.role.c_str())), {x + heroTextLeft, y}, heroNameText, heroTextWidth, goldColor);
        DrawWrapped(assets.font, hero.passiveText.c_str(), {x + heroTextLeft, y + heroNameText}, heroTextWidth, heroPassiveText, heroPassiveLine);
    }
}

static void DrawRelicPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.treasureRoom, "Relics help the whole team for the whole run. Hover over a relic to read it.");
    DrawLine(assets, 1, assets.burnIcon, "Most relics have a keyword: Burn, Poison, Bleed, Guard, Clash or Healing.");
    DrawLine(assets, 2, assets.arenaRoom, "3 relics of one keyword make a set with an extra bonus each turn.");
    DrawLine(assets, 3, assets.forgeRoom, "In the shop, 2 relics of one keyword can be fused into a stronger one. It counts as 2.");
    DrawLine(assets, 4, assets.startRoom, "Each tower lets you choose 1 of 2 places. The place decides the enemies and the relics you find.");
}

static void DrawStatusPage(const Assets &assets)
{
    for (int i = 0; i < statusCount; i++)
    {
        StatusType type = static_cast<StatusType>(i);
        const StatusDefinition &status = GetStatusDefinition(type);
        DrawLine(assets, i, GetStatusIcon(assets, type), TextFormat("%s: %s", Tr(status.name), Tr(status.description)));
    }
}

static void DrawMapPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.combatRoom, "Battle: win to earn gold for the shops.");
    DrawLine(assets, 1, assets.eliteRoom, "Elite: a harder battle that also gives a relic.");
    DrawLine(assets, 2, assets.arenaRoom, "Arena: an elite battle with a special rule. It gives extra gold.");
    DrawLine(assets, 3, assets.restRoom, "Campfire: heal HP or upgrade a skill.");
    DrawLine(assets, 4, assets.forgeRoom, "Forge: upgrade one skill for free.");
    DrawLine(assets, 5, assets.shopRoom, "Shop: buy special skills, upgrades and relics, fuse relics, heal and revive heroes.");
    DrawLine(assets, 6, assets.eventRoom, "Event: send a hero to roll their dice for a reward, or take the safe choice.");
    DrawLine(assets, 7, assets.shrineRoom, "Shrine: pay HP to get a relic.");
    DrawLine(assets, 8, assets.treasureRoom, "Treasure: a free relic.");
    DrawLine(assets, 9, assets.bossRoom, "Boss: the last room of a tower. Beat all three towers to win the run.");
}

static void DrawRunPage(const Assets &assets)
{
    DrawLine(assets, 0, assets.mapHero, "Choose 5 of the 10 heroes for each tower. The other 5 wait as reserves.");
    DrawLine(assets, 1, assets.heartIcon, "HP carries over between battles. Campfires, events and shops heal.");
    DrawLine(assets, 2, assets.shrineRoom, "A fallen hero stays down until the next tower. After the battle a reserve takes the place.");
    DrawLine(assets, 3, assets.bossRoom, "A shop always waits before the boss. Then you can choose the 5 heroes again.");
    DrawLine(assets, 4, assets.startRoom, "A new tower revives and heals everyone. Heroes who did not fight get 1 free upgrade.");
    DrawLine(assets, 5, assets.shrineRoom, "The run ends when every hero in the battle falls.");
    DrawLine(assets, 6, assets.goldIcon, "Gold comes from battles and events. Spend it in shops.");
    DrawLine(assets, 7, assets.startRoom, "On the map, click a room joined to yours to move there.");
    DrawLine(assets, 8, assets.deckIcon, "Team (T) shows heroes, reserves and relics. Cards (D) shows every skill.");
    DrawLine(assets, 9, assets.eventRoom, "Guide (or H) opens this guide. Menu (or Esc) opens the pause menu.");
}

static const char *GetPageTitle(int page)
{
    const char *const titles[] = {"Your turn", "Skills", "Special skills", "The four hearts", "Enemy skills", "Dice clash", "Speed", "Your heroes", "Statuses", "Relics", "The map", "Your run"};
    return titles[page];
}

static void DrawPage(int page, const Assets &assets)
{
    switch (page)
    {
    case 0:
        DrawTurnPage(assets);
        break;
    case 1:
        DrawSkillPage(assets);
        break;
    case 2:
        DrawSpecialPage(assets);
        break;
    case 3:
        DrawHeartPage(assets);
        break;
    case 4:
        DrawEnemyPage(assets);
        break;
    case 5:
        DrawClashPage(assets);
        break;
    case 6:
        DrawSpeedPage(assets);
        break;
    case 7:
        DrawHeroesPage(assets);
        break;
    case 8:
        DrawStatusPage(assets);
        break;
    case 9:
        DrawRelicPage(assets);
        break;
    case 10:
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
