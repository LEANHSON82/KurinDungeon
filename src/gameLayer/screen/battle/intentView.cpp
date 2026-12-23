#include "intentView.h"
#include <algorithm>
#include <string>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "planView.h"
#include "combat/clash.h"
#include "language/language.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float intentAboveFeet = 180.0f;
const float intentTop = 280.0f;
const float soloScale = 3.0f;
const float groupScale = 2.0f;
const float tileWidth = 24.0f;
const float tileHeight = 28.0f;
const float soloStep = 92.0f;
const float groupStep = 64.0f;
const float columnTop = 66.0f;
const float columnDown = 24.0f;
const float tileLeft = 34.0f;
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

float GetSkillScale(const Battle &battle)
{
    return battle.GetEnemySlots() == 1 ? soloScale : groupScale;
}

int CountShownSkills(const BattleScreenState &state, int enemy)
{
    if (enemy < 0 || enemy >= static_cast<int>(state.enemies.size()) || state.enemies[enemy].dead)
    {
        return 0;
    }
    return static_cast<int>(state.enemies[enemy].skills.size());
}

Vector2 GetIntentPoint(const Battle &battle, const Assets &assets, int enemy)
{
    Vector2 feet = GetActorFeet(battle, enemy);
    return {feet.x, std::max(intentTop, feet.y - intentAboveFeet - GetActorSprites(battle, assets, enemy).headLift)};
}

static float GetSkillStep(const Battle &battle)
{
    return battle.GetEnemySlots() == 1 ? soloStep : groupStep;
}

Rectangle GetSkillTileRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    float scale = GetSkillScale(battle);
    Vector2 point = GetIntentPoint(battle, assets, enemy);
    float step = GetSkillStep(battle);
    int count = CountShownSkills(state, enemy);
    float bottom = std::max(point.y + columnDown, columnTop + step * count);
    float y = bottom - step * (count - slot) + (step - tileHeight * scale) / 2.0f;
    return {point.x - tileLeft - tileWidth * scale / 2.0f, y, tileWidth * scale, tileHeight * scale};
}

static Rectangle GetColumnRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    Rectangle tile = GetSkillTileRect(state, battle, assets, enemy, slot);
    float step = GetSkillStep(battle);
    return {tile.x, tile.y + tile.height / 2.0f - step / 2.0f, tile.width + sideGap + sideWidth, step};
}

bool GetSkillUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets, int &enemy, int &slot)
{
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        int count = battle.IsEnemyAlive(i) ? CountShownSkills(state, i) : 0;
        for (int row = 0; row < count; row++)
        {
            if (IsHovered(GetColumnRect(state, battle, assets, i, row)))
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

static void DrawPlated(const Assets &assets, const char *text, Vector2 center, Color color)
{
    Vector2 size = MeasureTextEx(assets.font, text, smallText, 0.0f);
    DrawRectangleRec({center.x - size.x / 2.0f - plateEdge, center.y - size.y / 2.0f, size.x + plateEdge * 2.0f, size.y}, Fade(inkColor, plateShade));
    DrawTextOutlined(assets.font, text, center, smallText, color);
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
    DrawPlated(assets, GetRangeText(battle, skill, enemy), {side.x, side.y + rangeDown}, live > 0 ? textColor : peachColor);
}

static void DrawValueSide(const Battle &battle, const Assets &assets, const Intent &intent, int enemy, Vector2 side)
{
    DrawSized(GetIntentIcon(assets, intent), {side.x, side.y - pipUp}, markSize, WHITE);
    int value = intent.type == IntentType::Explode ? battle.ModifyDamage(enemy, GetHeroActor(intent.aim), intent.value) : intent.value;
    DrawPlated(assets, TextFormat("%d", value), {side.x, side.y + rangeDown}, textColor);
}

static bool IsActiveSkill(const BattleScreenState &state, int enemy, int slot)
{
    bool acting = state.clashEnemy == enemy || state.activeEnemy == enemy;
    return IsPlayingBack(state) && acting && state.enemies[enemy].active == slot;
}

static void DrawSkillRow(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    const ActorView &view = state.enemies[enemy];
    const Intent &skill = view.skills[slot];
    float scale = GetSkillScale(battle);
    Rectangle rect = GetSkillTileRect(state, battle, assets, enemy, slot);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    bool dice = HasDice(skill);
    const std::vector<Texture2D> &tiles = assets.skills[static_cast<int>(battle.GetEnemies()[enemy].id)];
    if (IsActiveSkill(state, enemy, slot))
    {
        float edge = hotEdge * scale;
        DrawRectangleRec({rect.x - edge, rect.y - edge, rect.width + edge * 2.0f, rect.height + edge * 2.0f}, goldColor);
    }
    if (skill.picture < static_cast<int>(tiles.size()))
    {
        DrawIntentPicture(tiles[skill.picture], center, scale, skill.type, dice && skill.hits <= 0 ? brokenTint : WHITE);
    }
    DrawSpeedDie(assets, rect, skill.speed, false);
    Vector2 side{rect.x + rect.width + sideGap + sideWidth / 2.0f, center.y};
    if (dice)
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

void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy)
{
    for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
    {
        DrawSkillRow(state, battle, assets, enemy, slot);
    }
}
