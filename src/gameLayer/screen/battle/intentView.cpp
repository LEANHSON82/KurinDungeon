#include "intentView.h"
#include <algorithm>
#include <string>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "combat/clash.h"
#include "language/language.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float intentAboveFeet = 160.0f;
const float soloScale = 3.0f;
const float groupScale = 2.0f;
const float tileWidth = 24.0f;
const float tileHeight = 28.0f;
const float dockGap = 7.0f;
const float sideGap = 5.0f;
const float sideWidth = 52.0f;
const float rowHeight = 32.0f;
const float rowSpace = 14.0f;
const float dieStep = 17.0f;
const float diceUp = 6.0f;
const float rangeDown = 8.0f;
const float markSize = 32.0f;
const float riderGap = 10.0f;
const float iconSize = 16.0f;
const float hotEdge = 3.0f;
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

void DrawSkillPicture(Texture2D picture, Vector2 center, float scale, IntentType type, Color tint)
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
    Vector2 feet = GetActorFeet(enemy, battle.GetEnemySlots());
    return {feet.x, feet.y - intentAboveFeet - GetActorSprites(battle, assets, enemy).headLift};
}

static float GetRowY(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    float pitch = rowHeight * GetSkillScale(battle) + rowSpace;
    return GetIntentPoint(battle, assets, enemy).y - (CountShownSkills(state, enemy) - 1 - slot) * pitch;
}

static float GetRowLeft(const Battle &battle, const Assets &assets, int enemy)
{
    float width = (tileWidth * 2.0f + dockGap + sideGap + sideWidth) * GetSkillScale(battle);
    return GetIntentPoint(battle, assets, enemy).x - width / 2.0f;
}

Rectangle GetSkillDockRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    float scale = GetSkillScale(battle);
    float y = GetRowY(state, battle, assets, enemy, slot);
    return {GetRowLeft(battle, assets, enemy), y - tileHeight * scale / 2.0f, tileWidth * scale, tileHeight * scale};
}

Rectangle GetSkillTileRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    Rectangle dock = GetSkillDockRect(state, battle, assets, enemy, slot);
    dock.x += (tileWidth + dockGap) * GetSkillScale(battle);
    return dock;
}

static Rectangle GetRowRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    float scale = GetSkillScale(battle);
    float pitch = rowHeight * scale + rowSpace;
    float width = (tileWidth * 2.0f + dockGap + sideGap + sideWidth) * scale;
    return {GetRowLeft(battle, assets, enemy), GetRowY(state, battle, assets, enemy, slot) - pitch / 2.0f, width, pitch};
}

bool GetSkillUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets, int &enemy, int &slot)
{
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        int count = battle.IsEnemyAlive(i) ? CountShownSkills(state, i) : 0;
        for (int row = 0; row < count; row++)
        {
            if (IsHovered(GetRowRect(state, battle, assets, i, row)))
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
    DiceRange dice = HasGuardDie(skill.type) ? GetDiceRange(skill.die) : GetDiceRange(battle.ModifyDamage(enemy, playerActor, GetDieBase(skill)));
    return TextFormat("%d-%d", dice.low, dice.high);
}

static bool HasRider(IntentType type)
{
    return type != IntentType::Attack;
}

static const char *GetRiderText(const Intent &intent)
{
    bool plain = intent.type == IntentType::Pierce || intent.type == IntentType::Drain || intent.type == IntentType::Charge;
    return plain ? "" : TextFormat("%d", intent.value);
}

static void DrawDiceSide(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot, float left, float y)
{
    const ActorView &view = state.enemies[enemy];
    const Intent &skill = view.skills[slot];
    float scale = GetSkillScale(battle);
    int live = std::max(0, skill.hits);
    int total = live + view.broken[slot];
    Texture2D die = HasGuardDie(skill.type) ? assets.dieBlockPips : assets.dieEnemyPips;
    for (int i = 0; i < total; i++)
    {
        DrawIcon(i < live ? die : assets.dieBroken, {left + dieStep * scale * (i + 0.5f), y - diceUp * scale}, scale, WHITE);
    }

    std::string text = GetRangeText(battle, skill, enemy);
    float textWidth = MeasureTextEx(assets.font, text.c_str(), smallText, 0.0f).x;
    float textY = y + rangeDown * scale;
    DrawTextOutlined(assets.font, text.c_str(), {left + textWidth / 2.0f, textY}, smallText, live > 0 ? textColor : peachColor);
    if (!HasRider(skill.type) || scale < soloScale)
    {
        return;
    }
    float x = left + textWidth + riderGap;
    std::string rider = GetRiderText(skill);
    float riderWidth = MeasureTextEx(assets.font, rider.c_str(), smallText, 0.0f).x;
    DrawSized(GetIntentIcon(assets, skill), {x + markSize / 2.0f, textY}, markSize, WHITE);
    DrawTextOutlined(assets.font, rider.c_str(), {x + markSize + riderWidth / 2.0f, textY}, smallText, goldColor);
}

static void DrawValueSide(const Battle &battle, const Assets &assets, const Intent &intent, int enemy, float left, float y)
{
    float size = iconSize * GetSkillScale(battle);
    DrawSized(GetIntentIcon(assets, intent), {left + size / 2.0f, y}, size, WHITE);
    if (intent.type == IntentType::Charge)
    {
        return;
    }
    int value = intent.type == IntentType::Explode ? battle.ModifyDamage(enemy, playerActor, intent.value) : intent.value;
    const char *text = TextFormat("%d", value);
    float textWidth = MeasureTextEx(assets.font, text, bigText, 0.0f).x;
    DrawTextOutlined(assets.font, text, {left + size + riderGap + textWidth / 2.0f, y}, bigText, textColor);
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
        DrawSkillPicture(tiles[skill.picture], center, scale, skill.type, dice && skill.hits <= 0 ? brokenTint : WHITE);
    }
    float left = rect.x + rect.width + sideGap * scale;
    if (dice)
    {
        DrawDiceSide(state, battle, assets, enemy, slot, left, center.y);
    }
    else
    {
        DrawValueSide(battle, assets, skill, enemy, left, center.y);
    }
}

void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy)
{
    for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
    {
        DrawSkillRow(state, battle, assets, enemy, slot);
    }
}
