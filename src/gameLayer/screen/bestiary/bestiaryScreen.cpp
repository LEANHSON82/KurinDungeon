#include <string>
#include <vector>
#include <raylib.h>
#include "bestiaryScreen.h"
#include "gameConfig.h"
#include "assets/toneImage.h"
#include "combat/enemies/enemyDatabase.h"
#include "combat/skillTone.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/hallView.h"
#include "screen/moveText.h"
#include "screen/typeMark.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float titleY = 66.0f;
const float closeY = 968.0f;
const float closeWidth = 270.0f;
const Rectangle listPanel{40.0f, 124.0f, 624.0f, 820.0f};
const int listColumns = 6;
const float cellPitch = 93.0f;
const float cellSize = 87.0f;
const float cellsLeft = 36.0f;
const float cellsTop = 21.0f;
const float cellFeet = 78.0f;
const float bigCellFeet = 104.0f;
const float cellScale = 3.0f;
const float bigCellScale = 2.0f;
const float bigLift = 60.0f;
const float countDown = 786.0f;
const Rectangle pagePanel{688.0f, 124.0f, 1192.0f, 820.0f};
const float pageSide = 36.0f;
const float spriteMiddle = 170.0f;
const float spriteFeet = 262.0f;
const float spriteScale = 5.0f;
const float bigSpriteScale = 3.0f;
const float aboutLeft = 330.0f;
const float nameDown = 24.0f;
const float statsDown = 90.0f;
const float typesDown = 146.0f;
const float typeGap = 27.0f;
const float typePitch = 36.0f;
const float typeSpace = 48.0f;
const float linesDown = 172.0f;
const float lineText = 30.0f;
const float lineHeight = 34.0f;
const float skillsDown = 300.0f;
const int skillColumns = 2;
const float skillPitchX = 570.0f;
const float skillPitchY = 101.0f;
const float skillTile = 60.0f;
const float skillTextLeft = 78.0f;
const float skillRoom = 472.0f;
const float skillNameText = 32.0f;
const float skillText = 28.0f;
const float skillTextDown = 32.0f;
const float skillLine = 28.0f;

static Rectangle GetCell(int index)
{
    float x = listPanel.x + cellsLeft + (index % listColumns) * cellPitch;
    float y = listPanel.y + cellsTop + (index / listColumns) * cellPitch;
    return {x, y, cellSize, cellSize};
}

static Rectangle GetCloseButton()
{
    return CenteredRect(closeY, closeWidth, buttonHeight);
}

int GetFirstSeen(const Progress &progress)
{
    for (int i = 0; i < enemyTypeCount; i++)
    {
        if (progress.seen[i])
        {
            return i;
        }
    }
    return -1;
}

ScreenAction UpdateBestiaryScreen(BestiaryScreenState &state, const Progress &progress)
{
    for (int i = 0; i < enemyTypeCount; i++)
    {
        if (progress.seen[i] && IsClicked(GetCell(i)))
        {
            state.enemy = i;
        }
    }
    return IsKeyPressed(KEY_ESCAPE) || IsClicked(GetCloseButton()) ? ScreenAction::BackPressed : ScreenAction::None;
}

static void DrawEnemySprite(const Assets &assets, int enemy, Vector2 feet, float scale, float bigScale)
{
    const CharacterSprites &sprites = GetEnemySprites(assets, static_cast<EnemyId>(enemy));
    SpriteSheet idle = sprites.idle;
    idle.scale = sprites.headLift > bigLift ? bigScale : scale;
    DrawSprite(idle, GetLoopFrame(idle, static_cast<float>(GetTime())), feet, true, WHITE);
}

static void DrawCellSprite(const Assets &assets, int enemy, Rectangle cell)
{
    const CharacterSprites &sprites = GetEnemySprites(assets, static_cast<EnemyId>(enemy));
    Texture2D texture = sprites.idle.texture;
    float frame = static_cast<float>(texture.height);
    bool big = sprites.headLift > bigLift;
    float scale = big ? bigCellScale : cellScale;
    float feet = big ? bigCellFeet : cellFeet;
    float side = cell.width / scale;
    DrawPart(texture, {frame / 2.0f - side / 2.0f, frame * feetPart - feet / scale, -side, side}, cell, WHITE);
}

static void DrawList(const BestiaryScreenState &state, const Progress &progress, const Assets &assets)
{
    DrawPanel(assets, listPanel);
    for (int i = 0; i < enemyTypeCount; i++)
    {
        Rectangle cell = GetCell(i);
        float middle = cell.x + cell.width / 2.0f;
        if (!progress.seen[i])
        {
            DrawHallTile(assets, cell, false, unplayableTint);
            DrawTextCenter(assets.font, "?", {middle, cell.y + cell.height / 2.0f}, bigText, edgeColor);
            continue;
        }
        DrawHallTile(assets, cell, i == state.enemy || IsHovered(cell), WHITE);
        DrawCellSprite(assets, i, cell);
    }
    DrawTextCenter(assets.font, TextFormat(Tr("Met %d/%d"), CountSeen(progress), enemyTypeCount), {listPanel.x + listPanel.width / 2.0f, listPanel.y + countDown}, lineText, peachColor);
}

static float DrawTypes(const Assets &assets, const char *label, HitType hit, Heart heart, Vector2 left)
{
    DrawTextLeft(assets.font, label, {left.x, left.y - lineText / 2.0f}, lineText, peachColor);
    left.x += MeasureTextEx(assets.font, Tr(label), lineText, 0.0f).x + typeGap;
    DrawHitMark(hit, left, edgeColor, WHITE);
    DrawHeartMark(heart, {left.x + typePitch, left.y}, edgeColor, WHITE);
    return left.x + typePitch + typeSpace;
}

static std::vector<std::string> GetNature(const EnemyDefinition &enemy)
{
    std::vector<std::string> lines;
    AddTraitLine(lines, enemy);
    AddHabitLines(lines, enemy);
    if (enemy.thorns > 0)
    {
        const StatusDefinition &thorns = GetStatusDefinition(StatusType::Thorns);
        lines.push_back(TextFormat("%s %d: %s", Tr(thorns.name), enemy.thorns, Tr(thorns.description)));
    }
    if (!enemy.rageMoves.empty())
    {
        lines.push_back(Tr("Becomes enraged at half HP"));
    }
    if (!enemy.aloneMoves.empty())
    {
        lines.push_back(Tr("Uses other moves once it is alone"));
    }
    return lines;
}

static void DrawAbout(const EnemyDefinition &enemy, const Assets &assets)
{
    float left = pagePanel.x + aboutLeft;
    float room = pagePanel.width - aboutLeft - pageSide;
    std::string stats = TextFormat(Tr("%d HP"), enemy.maxHp);
    stats += std::string("   ") + TextFormat(Tr("Speed %d-%d"), enemy.speedLow, enemy.speedHigh);
    stats += std::string("   ") + TextFormat(Tr("Up to %d skills a turn"), enemy.skills);
    DrawHeartMark(enemy.heart, {left + typeMarkSize / 2.0f, pagePanel.y + nameDown + bigText / 2.0f}, edgeColor, WHITE);
    DrawTextLeftFit(assets.font, enemy.name.c_str(), {left + typePitch, pagePanel.y + nameDown}, bigText, room - typePitch, goldColor);
    DrawTextLeftFit(assets.font, stats.c_str(), {left, pagePanel.y + statsDown}, lineText, room, textColor);
    float x = DrawTypes(assets, "Weak to", enemy.weakHit, GetFearedHeart(enemy.heart), {left, pagePanel.y + typesDown});
    DrawTypes(assets, "Resists", enemy.resistHit, GetBeatenHeart(enemy.heart), {x, pagePanel.y + typesDown});
    float y = pagePanel.y + linesDown;
    for (const std::string &line : GetNature(enemy))
    {
        y = DrawTextLinesLeft(assets.font, line.c_str(), {left, y}, lineText, room, lineHeight, tealColor);
    }
}

static bool IsSameMove(const Intent &a, const Intent &b)
{
    return a.name == b.name && a.type == b.type && a.status == b.status && a.value == b.value && a.die == b.die && a.hits == b.hits && a.hit == b.hit && a.heart == b.heart && a.twist == b.twist;
}

std::vector<Intent> GetBookMoves(const EnemyDefinition &enemy)
{
    std::vector<Intent> moves;
    for (const Intent &move : GetAllMoves(enemy))
    {
        bool known = false;
        for (const Intent &old : moves)
        {
            known = known || IsSameMove(old, move);
        }
        if (!known)
        {
            moves.push_back(move);
        }
    }
    return moves;
}

static void DrawMove(const EnemyDefinition &enemy, const Intent &move, Vector2 place, const Assets &assets)
{
    const std::vector<Texture2D> &pictures = assets.skills[static_cast<int>(enemy.id)];
    Vector2 tile{place.x + skillTile / 2.0f, place.y + skillTile / 2.0f};
    Vector2 size{skillTile, skillTile};
    DiceRange dice = GetDiceRange(GetDieBase(move));
    std::string text = DescribeMove(enemy, move, dice) + DescribeTwist(move);
    if (HasGuardDie(move.type))
    {
        text = std::string(TextFormat(Tr("Guard die %d-%d"), dice.low, dice.high)) + ". " + text;
    }
    if (move.picture < static_cast<int>(pictures.size()))
    {
        DrawToneTile(pictures[move.picture], tile, size, GetFrameColor(GetIntentTone(move)), WHITE);
    }
    if (DealsDamage(move.type))
    {
        DrawTileHit(move.hit, tile, size, WHITE);
    }
    DrawTextLeftFit(assets.font, move.name.c_str(), {place.x + skillTextLeft, place.y - skillTextDown / 4.0f}, skillNameText, skillRoom, move.special ? goldColor : textColor);
    DrawTextLinesLeft(assets.font, text.c_str(), {place.x + skillTextLeft, place.y + skillTextDown - skillTextDown / 4.0f}, skillText, skillRoom, skillLine, peachColor);
}

static void DrawPage(const EnemyDefinition &enemy, const Assets &assets)
{
    DrawEnemySprite(assets, static_cast<int>(enemy.id), {pagePanel.x + spriteMiddle, pagePanel.y + spriteFeet}, spriteScale, bigSpriteScale);
    DrawAbout(enemy, assets);
    std::vector<Intent> moves = GetBookMoves(enemy);
    for (int i = 0; i < static_cast<int>(moves.size()); i++)
    {
        float x = pagePanel.x + pageSide + (i % skillColumns) * skillPitchX;
        float y = pagePanel.y + skillsDown + (i / skillColumns) * skillPitchY;
        DrawMove(enemy, moves[i], {x, y}, assets);
    }
}

void DrawBestiaryScreen(const BestiaryScreenState &state, const Progress &progress, const Assets &assets)
{
    DrawHallBack(assets);
    DrawRibbon(assets, "Bestiary", {screenWidth / 2.0f, titleY});
    DrawList(state, progress, assets);
    DrawPanel(assets, pagePanel);
    if (state.enemy == -1)
    {
        DrawTextOutlined(assets.font, "Enemies you meet in battle are written here.", {pagePanel.x + pagePanel.width / 2.0f, pagePanel.y + pagePanel.height / 2.0f}, smallText, peachColor);
    }
    else
    {
        DrawPage(GetEnemyDefinition(static_cast<EnemyId>(state.enemy)), assets);
    }
    DrawButton(assets, GetCloseButton(), "Close", true);
}
