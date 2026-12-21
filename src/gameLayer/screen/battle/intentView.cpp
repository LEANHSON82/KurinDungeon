#include "intentView.h"
#include <algorithm>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "combat/clash.h"
#include "language/language.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"

const float intentAboveFeet = 160.0f;
const float tileScale = 3.0f;
const float tileGap = 12.0f;
const float intentDieScale = 3.0f;
const float intentDieStep = 52.0f;
const float sideMinWidth = 92.0f;
const float diceUp = 20.0f;
const float rangeDown = 26.0f;
const float markSize = 32.0f;
const float markGap = 6.0f;
const float iconSize = 48.0f;
const float valueGap = 34.0f;
const Color brokenTint{110, 114, 130, 255};

static bool HasDice(const Intent &intent)
{
    return IsAttack(intent.type) && intent.type != IntentType::Explode;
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

static bool HasTile(const Battle &battle, const Assets &assets, const ActorView &view, int enemy)
{
    const std::vector<Texture2D> &tiles = assets.skills[static_cast<int>(battle.GetEnemies()[enemy].id)];
    return view.intent.picture < static_cast<int>(tiles.size());
}

static float GetTileWidth(const Battle &battle, const Assets &assets, const ActorView &view, int enemy)
{
    if (!HasTile(battle, assets, view, enemy))
    {
        return 0.0f;
    }
    const Texture2D &tile = assets.skills[static_cast<int>(battle.GetEnemies()[enemy].id)][view.intent.picture];
    return tile.width * tileScale + tileGap;
}

static float GetSideWidth(const ActorView &view)
{
    if (!HasDice(view.intent))
    {
        return sideMinWidth;
    }
    int total = std::max(0, view.intent.hits) + view.brokenDice;
    return std::max(sideMinWidth, total * intentDieStep);
}

static float GetSideLeft(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy)
{
    const ActorView &view = state.enemies[enemy];
    float tile = GetTileWidth(battle, assets, view, enemy);
    float width = tile + GetSideWidth(view);
    return GetIntentPoint(battle, assets, enemy).x - width / 2.0f + tile;
}

Vector2 GetIntentPoint(const Battle &battle, const Assets &assets, int enemy)
{
    Vector2 feet = GetActorFeet(enemy, battle.GetEnemySlots());
    return {feet.x, feet.y - intentAboveFeet - GetActorSprites(battle, assets, enemy).headLift};
}

Vector2 GetIntentDiePoint(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int die)
{
    float left = GetSideLeft(state, battle, assets, enemy);
    return {left + intentDieStep * (die + 0.5f), GetIntentPoint(battle, assets, enemy).y - diceUp};
}

static void DrawDiceSide(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, float left)
{
    const ActorView &view = state.enemies[enemy];
    Vector2 tip = GetIntentPoint(battle, assets, enemy);
    int live = std::max(0, view.intent.hits);
    int total = live + view.brokenDice;
    for (int i = 0; i < total; i++)
    {
        DrawIcon(i < live ? assets.dieEnemyPips : assets.dieBroken, GetIntentDiePoint(state, battle, assets, enemy, i), intentDieScale, WHITE);
    }

    DiceRange dice = GetDiceRange(battle.ModifyDamage(enemy, playerActor, view.intent.value));
    const char *text = live > 0 ? TextFormat("%d-%d", dice.low, dice.high) : Tr("Broken");
    float textWidth = MeasureTextEx(assets.font, text, smallText, 0.0f).x;
    float x = left;
    if (view.intent.type != IntentType::Attack)
    {
        DrawSized(GetIntentIcon(assets, view.intent), {x + markSize / 2.0f, tip.y + rangeDown}, markSize, WHITE);
        x += markSize + markGap;
    }
    DrawTextOutlined(assets.font, text, {x + textWidth / 2.0f, tip.y + rangeDown}, smallText, live > 0 ? textColor : peachColor);
}

static void DrawValueSide(const Battle &battle, const Assets &assets, const Intent &intent, int enemy, float left)
{
    Vector2 tip = GetIntentPoint(battle, assets, enemy);
    DrawSized(GetIntentIcon(assets, intent), {left + iconSize / 2.0f, tip.y}, iconSize, WHITE);
    if (intent.type == IntentType::Charge)
    {
        return;
    }
    int value = intent.type == IntentType::Explode ? battle.ModifyDamage(enemy, playerActor, intent.value) : intent.value;
    const char *text = TextFormat("%d", value);
    float textWidth = MeasureTextEx(assets.font, text, bigText, 0.0f).x;
    DrawTextOutlined(assets.font, text, {left + iconSize + valueGap - iconSize / 2.0f + textWidth / 2.0f, tip.y}, bigText, textColor);
}

void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy)
{
    const ActorView &view = state.enemies[enemy];
    Vector2 tip = GetIntentPoint(battle, assets, enemy);
    float left = GetSideLeft(state, battle, assets, enemy);
    bool dice = HasDice(view.intent);
    if (HasTile(battle, assets, view, enemy))
    {
        const Texture2D &tile = assets.skills[static_cast<int>(battle.GetEnemies()[enemy].id)][view.intent.picture];
        float width = tile.width * tileScale;
        bool broken = dice && view.intent.hits <= 0;
        DrawSkillPicture(tile, {left - tileGap - width / 2.0f, tip.y}, tileScale, view.intent.type, broken ? brokenTint : WHITE);
    }
    if (dice)
    {
        DrawDiceSide(state, battle, assets, enemy, left);
    }
    else
    {
        DrawValueSide(battle, assets, view.intent, enemy, left);
    }
}
