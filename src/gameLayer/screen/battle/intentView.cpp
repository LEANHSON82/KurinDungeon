#include "intentView.h"
#include <algorithm>
#include <string>
#include "battleLayout.h"
#include "battleMotion.h"
#include "clashView.h"
#include "battlePlayback.h"
#include "combat/autoPlan.h"
#include "combat/clash.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float tilesAboveFeet = 108.0f;
const float clashOut = 30.0f;
const float columnTop = 298.0f;
const int longestColumn = 3;
const float tileScale = 2.0f;
const float tileWidth = 24.0f;
const float tileHeight = 28.0f;
const float rowStep = 62.0f;
const float columnStep = 140.0f;
const float pictureLeft = 6.0f;
const float nameText = 34.0f;
const float nameUp = 20.0f;
const float offerText = 34.0f;
const float cornerDieScale = 2.0f;
const float cornerNumber = 28.0f;
const float cornerOut = 4.0f;
const float sideGap = 6.0f;
const float sideWidth = 74.0f;
const float pipScale = 1.5f;
const float pipStep = 25.0f;
const float pipUp = 14.0f;
const float rangeDown = 15.0f;
const float markSize = 28.0f;
const float markIn = 8.0f;
const float hotEdge = 3.0f;
const float plateEdge = 6.0f;
const float plateShade = 0.92f;
const Color brokenTint{110, 114, 130, 255};

static bool HasDice(const Intent &intent)
{
    return intent.type != IntentType::Explode;
}

static Texture2D GetIntentIcon(const Assets &assets, const Intent &intent)
{
    switch (intent.type)
    {
    case IntentType::Attack:
        return assets.swordIcon;
    case IntentType::Pierce:
        return assets.pierceIcon;
    case IntentType::Drain:
        return assets.drainIcon;
    case IntentType::Defend:
        return assets.shieldIcon;
    case IntentType::DefendAll:
        return assets.defendAllIcon;
    case IntentType::HealAll:
        return assets.healAllIcon;
    case IntentType::Buff:
        return GetStatusIcon(assets, StatusType::Strength);
    case IntentType::Debuff:
        return GetStatusIcon(assets, intent.status);
    case IntentType::Charge:
        return assets.chargeIcon;
    case IntentType::Summon:
        return assets.summonIcon;
    case IntentType::Explode:
        return GetStatusIcon(assets, StatusType::Burn);
    }
    return assets.swordIcon;
}

static Color GetIntentColor(IntentType type)
{
    switch (type)
    {
    case IntentType::Attack:
    case IntentType::Pierce:
    case IntentType::Drain:
    case IntentType::Explode:
        return redColor;
    case IntentType::Defend:
    case IntentType::DefendAll:
    case IntentType::HealAll:
        return tealColor;
    case IntentType::Buff:
    case IntentType::Charge:
    case IntentType::Summon:
        return goldColor;
    case IntentType::Debuff:
        return debuffColor;
    }
    return redColor;
}

void DrawIntentPicture(Texture2D picture, Vector2 center, float scale, IntentType type, Color tint)
{
    Rectangle rect{center.x - picture.width * scale / 2.0f, center.y - picture.height * scale / 2.0f, picture.width * scale, picture.height * scale};
    float edge = scale;
    DrawRectangleRec({rect.x - edge * 2.0f, rect.y - edge * 2.0f, rect.width + edge * 4.0f, rect.height + edge * 4.0f}, inkColor);
    DrawRectangleRec({rect.x - edge, rect.y - edge, rect.width + edge * 2.0f, rect.height + edge * 2.0f}, GetIntentColor(type));
    DrawIcon(picture, center, scale, tint);
}

static void DrawSized(Texture2D texture, Vector2 center, float size, Color tint)
{
    DrawIcon(texture, center, size / texture.width, tint);
}

int CountShownSkills(const BattleScreenState &state, int enemy)
{
    if (enemy < 0 || enemy >= static_cast<int>(state.enemies.size()) || state.enemies[enemy].dead)
    {
        return 0;
    }
    return static_cast<int>(state.enemies[enemy].skills.size());
}

static int CountRows(const Battle &battle, int count)
{
    if (battle.GetEnemySlots() == 1)
    {
        return 1;
    }
    return count > longestColumn ? (count + 1) / 2 : std::max(1, count);
}

Rectangle GetSkillTileRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    int count = CountShownSkills(state, enemy);
    int rows = CountRows(battle, count);
    int columns = std::max(1, (count + rows - 1) / rows);
    if (state.clashEnemy == enemy)
    {
        return {clashPlate.x + clashPlateHalf + clashOut, clashPlate.y - tileHeight * tileScale / 2.0f, tileWidth * tileScale, tileHeight * tileScale};
    }
    Vector2 feet = GetActorSpot(state, battle, enemy);
    float bottom = std::max(feet.y - tilesAboveFeet - GetActorSprites(battle, assets, enemy).headLift, columnTop + rowStep * rows);
    float left = feet.x + (slot / rows - columns / 2.0f) * columnStep;
    float y = bottom - rowStep * (rows - slot % rows) + (rowStep - tileHeight * tileScale) / 2.0f;
    return {left + pictureLeft, y, tileWidth * tileScale, tileHeight * tileScale};
}

static Rectangle GetRowRect(Rectangle tile)
{
    return {tile.x - pictureLeft, tile.y + tile.height / 2.0f - rowStep / 2.0f, columnStep, rowStep};
}

bool GetSkillUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets, int &enemy, int &slot)
{
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        int count = battle.IsEnemyAlive(i) ? CountShownSkills(state, i) : 0;
        for (int row = 0; row < count; row++)
        {
            if (IsHovered(GetRowRect(GetSkillTileRect(state, battle, assets, i, row))))
            {
                enemy = i;
                slot = row;
                return true;
            }
        }
    }
    return false;
}

static const char *GetRangeText(const Battle &battle, const Intent &skill, int enemy)
{
    if (skill.hits <= 0)
    {
        return Tr("Broken");
    }
    DiceRange dice = HasGuardDie(skill.type) ? GetDiceRange(skill.die) : GetDiceRange(battle.ModifyDamage(enemy, GetHeroActor(skill.aim), GetDieBase(skill)));
    return TextFormat("%d-%d", dice.low, dice.high);
}

static void DrawPlated(const Assets &assets, const char *text, Vector2 center, float textSize, Color color)
{
    Vector2 size = MeasureTextEx(assets.font, Tr(text), textSize, 0.0f);
    DrawRectangleRec({center.x - size.x / 2.0f - plateEdge, center.y - size.y / 2.0f, size.x + plateEdge * 2.0f, size.y}, Fade(inkColor, plateShade));
    DrawTextOutlined(assets.font, text, center, textSize, color);
}

static bool HasRider(IntentType type)
{
    return type != IntentType::Attack;
}

static void DrawDiceSide(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot, Vector2 side)
{
    const ActorView &view = state.enemies[enemy];
    const Intent &skill = view.skills[slot];
    int live = std::max(0, skill.hits);
    int total = live + view.broken[slot];
    float step = total > 1 ? std::min(pipStep, sideWidth / total) : 0.0f;
    Texture2D die = HasGuardDie(skill.type) ? assets.dieBlockPips : assets.dieEnemyPips;
    for (int i = 0; i < total; i++)
    {
        float x = side.x + (i - (total - 1) / 2.0f) * step;
        DrawIcon(i < live ? die : assets.dieBroken, {x, side.y - pipUp}, pipScale, WHITE);
    }
    DrawPlated(assets, GetRangeText(battle, skill, enemy), {side.x, side.y + rangeDown}, smallText, live > 0 ? textColor : peachColor);
}

static void DrawValueSide(const Battle &battle, const Assets &assets, const Intent &intent, int enemy, Vector2 side)
{
    DrawSized(GetIntentIcon(assets, intent), {side.x, side.y - pipUp}, markSize, WHITE);
    int value = intent.type == IntentType::Explode ? battle.ModifyDamage(enemy, GetHeroActor(intent.aim), intent.value) : intent.value;
    DrawPlated(assets, TextFormat("%d", value), {side.x, side.y + rangeDown}, smallText, textColor);
}

static void DrawSpeedDie(const Assets &assets, Rectangle tile, int speed)
{
    Vector2 center{tile.x + tile.width - cornerOut, tile.y + cornerOut / 2.0f};
    DrawIcon(assets.speedEnemy, center, cornerDieScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", speed), center, cornerNumber, textColor);
}

Color GetOddsColor(int winPercent)
{
    if (winPercent >= goodOdds)
    {
        return goldColor;
    }
    return winPercent < badOdds ? warnColor : textColor;
}

static void DrawOffer(const Battle &battle, const Assets &assets, const Focus &focus, int enemy, int slot, Vector2 side)
{
    SkillGuess guess = GuessSkill(battle, focus.hero, focus.choice, enemy, slot);
    if (!guess.clashing)
    {
        DrawPlated(assets, "Free", side, offerText, peachColor);
        return;
    }
    DrawPlated(assets, TextFormat("%d%%", guess.winPercent), side, smallText, GetOddsColor(guess.winPercent));
}

static bool IsActiveSkill(const BattleScreenState &state, int enemy, int slot)
{
    bool acting = state.clashEnemy == enemy || state.activeEnemy == enemy;
    return IsPlayingBack(state) && acting && state.enemies[enemy].active == slot;
}

static void DrawSkillRow(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot, const Focus &focus)
{
    const ActorView &view = state.enemies[enemy];
    const Intent &skill = view.skills[slot];
    Rectangle rect = GetSkillTileRect(state, battle, assets, enemy, slot);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    bool dice = HasDice(skill);
    const std::vector<Texture2D> &tiles = assets.skills[static_cast<int>(battle.GetEnemies()[enemy].id)];
    bool chosen = enemy == focus.enemy && slot == focus.slot;
    if (chosen || IsActiveSkill(state, enemy, slot))
    {
        float edge = hotEdge * tileScale;
        DrawRectangleRec({rect.x - edge, rect.y - edge, rect.width + edge * 2.0f, rect.height + edge * 2.0f}, goldColor);
    }
    if (skill.picture < static_cast<int>(tiles.size()))
    {
        DrawIntentPicture(tiles[skill.picture], center, tileScale, skill.type, dice && skill.hits <= 0 ? brokenTint : WHITE);
    }
    DrawSpeedDie(assets, rect, skill.speed);
    Vector2 side{rect.x + rect.width + sideGap + sideWidth / 2.0f, center.y};
    if (focus.choosing && battle.CanChoose(focus.hero, focus.choice, enemy, slot))
    {
        DrawOffer(battle, assets, focus, enemy, slot, side);
    }
    else if (dice)
    {
        DrawDiceSide(state, battle, assets, enemy, slot, side);
    }
    else
    {
        DrawValueSide(battle, assets, skill, enemy, side);
    }
    if (dice && HasRider(skill.type))
    {
        DrawSized(GetIntentIcon(assets, skill), {rect.x + rect.width - markIn, rect.y + rect.height - markIn}, markSize, WHITE);
    }
}

static void DrawSkillName(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    const char *name = Tr(state.enemies[enemy].skills[slot].name.c_str());
    Rectangle row = GetRowRect(GetSkillTileRect(state, battle, assets, enemy, slot));
    float half = MeasureTextEx(assets.font, name, nameText, 0.0f).x / 2.0f + plateEdge * 2.0f;
    float x = std::min(row.x + row.width / 2.0f, screenWidth - half);
    DrawPlated(assets, name, {x, row.y - nameUp}, nameText, goldColor);
}

void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, const Focus &focus)
{
    for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
    {
        if (!IsPlayingBack(state) || IsActiveSkill(state, enemy, slot))
        {
            DrawSkillRow(state, battle, assets, enemy, slot, focus);
            if (IsPlayingBack(state))
            {
                DrawSkillName(state, battle, assets, enemy, slot);
            }
        }
    }
}
