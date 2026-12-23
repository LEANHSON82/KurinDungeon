#include "intentView.h"
#include <algorithm>
#include <string>
#include "assets/toneImage.h"
#include "battleLayout.h"
#include "battleMotion.h"
#include "clashView.h"
#include "battlePlayback.h"
#include "combat/autoPlan.h"
#include "combat/clash.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/heroColor.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float tilesAboveFeet = 108.0f;
const float columnTop = 298.0f;
const int longestColumn = 3;
const float tileSize = 66.0f;
const float rowStep = 87.0f;
const float tabHeight = 9.0f;
const float tabUp = 15.0f;
const float tabInk = 3.0f;
const float columnStep = 140.0f;
const float pictureLeft = 0.0f;
const float nameText = 40.0f;
const float nameUp = 20.0f;
const float chargeScale = 2.0f;
const float offerText = 40.0f;
const float cornerDieScale = 3.0f;
const float cornerNumber = 40.0f;
const float cornerOut = 4.0f;
const float sideGap = 4.0f;
const float sideWidth = 70.0f;
const float pipUp = 6.0f;
const float iconUp = 14.0f;
const float rangeDown = 15.0f;
const float markSize = 32.0f;
const float hotEdge = 6.0f;
const float plateEdge = 6.0f;
const float plateShade = 0.92f;
const Color brokenTint{114, 114, 118, 255};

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

void DrawIntentPicture(Texture2D picture, Vector2 center, float scale, SkillTone tone, Color tint)
{
    DrawToneTile(picture, center, {basicPicture.x * scale, basicPicture.y * scale}, GetToneColor(tone), tint);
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
    Vector2 feet = GetActorSpot(state, battle, enemy);
    float bottom = std::max(feet.y - tilesAboveFeet - GetActorSprites(battle, assets, enemy).headLift, columnTop + rowStep * rows);
    float left = feet.x + (slot / rows - columns / 2.0f) * columnStep;
    float y = bottom - rowStep * (rows - slot % rows) + rowStep - tileSize;
    return {left + pictureLeft, y, tileSize, tileSize};
}

static Rectangle GetRowRect(Rectangle tile)
{
    return {tile.x - pictureLeft, tile.y + tile.height - rowStep, columnStep, rowStep};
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
    DiceRange dice = battle.GetIntentDice(enemy, skill, skill.aim);
    return TextFormat("%d-%d", dice.low, dice.high);
}

void DrawPlated(const Assets &assets, const char *text, Vector2 center, float textSize, Color color)
{
    Vector2 size = MeasureTextEx(assets.font, Tr(text), textSize, 0.0f);
    DrawRectangleRec({center.x - size.x / 2.0f - plateEdge, center.y - size.y / 2.0f, size.x + plateEdge * 2.0f, size.y}, Fade(inkColor, plateShade));
    DrawTextOutlined(assets.font, text, center, textSize, color);
}

void DrawTab(Rectangle tile, const std::vector<Color> &colors)
{
    Rectangle tab{tile.x, tile.y - tabUp, tile.width, tabHeight};
    DrawRectangleRec({tab.x - tabInk, tab.y - tabInk, tab.width + tabInk * 2.0f, tab.height + tabInk * 2.0f}, inkColor);
    float width = tab.width / colors.size();
    for (int i = 0; i < static_cast<int>(colors.size()); i++)
    {
        DrawRectangleRec({tab.x + i * width, tab.y, width, tab.height}, colors[i]);
    }
}

static bool Strikes(const Intent &skill)
{
    return HasAttackDice(skill.type) || skill.type == IntentType::Explode;
}

bool IsUnanswered(const Battle &battle, int enemy, int slot)
{
    return Strikes(GetSkill(battle.GetEnemies()[enemy], slot)) && battle.GetClasher(enemy, slot) == -1;
}

static int GetAnswer(const Battle &battle, const Focus &focus, int enemy, int slot)
{
    bool aimed = focus.choosing && focus.hero != -1 && enemy == focus.enemy && slot == focus.slot;
    if (aimed && battle.CanTakeClash(focus.hero, enemy, slot))
    {
        return focus.hero;
    }
    return battle.GetClasher(enemy, slot);
}

static void DrawOwnerTab(const Battle &battle, const Focus &focus, int enemy, int slot, const Intent &skill, Rectangle tile)
{
    std::vector<Color> colors;
    int answer = GetAnswer(battle, focus, enemy, slot);
    for (int hero = battle.GetHeroCount() - 1; hero >= 0; hero--)
    {
        bool hit = Strikes(skill) && battle.IsHeroAlive(hero) && (skill.wide || skill.aim == hero);
        if (answer == hero || (answer == -1 && hit))
        {
            colors.push_back(GetHeroColor(battle.GetPlayer().heroes[hero].character));
        }
    }
    if (!colors.empty())
    {
        DrawTab(tile, colors);
    }
}

static Color GetRangeColor(const BattleScreenState &state, const Battle &battle, int enemy, int slot, int live)
{
    if (live == 0)
    {
        return peachColor;
    }
    bool open = !IsPlayingBack(state) && IsUnanswered(battle, enemy, slot);
    return open ? warnColor : textColor;
}

static void DrawDiceSide(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot, Rectangle tile, Vector2 side)
{
    const ActorView &view = state.enemies[enemy];
    const Intent &skill = view.skills[slot];
    int live = std::max(0, skill.hits);
    int total = live + view.broken[slot];
    std::vector<Color> pips;
    for (int i = 0; i < total; i++)
    {
        pips.push_back(i < live ? (HasGuardDie(skill.type) ? guardPip : enemyPip) : brokenPip);
    }
    DrawPipRow(pips, {tile.x + tile.width / 2.0f, tile.y + tile.height - pipUp}, WHITE);
    if (live == 0 && IsPlayingBack(state))
    {
        return;
    }
    DrawPlated(assets, GetRangeText(battle, skill, enemy), side, smallText, GetRangeColor(state, battle, enemy, slot, live));
}

static void DrawValueSide(const Battle &battle, const Assets &assets, const Intent &intent, int enemy, Vector2 side)
{
    DrawSized(GetIntentIcon(assets, intent), {side.x, side.y - iconUp}, markSize, WHITE);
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
        DrawRectangleRec({rect.x - hotEdge, rect.y - hotEdge, rect.width + hotEdge * 2.0f, rect.height + hotEdge * 2.0f}, goldColor);
    }
    if (skill.picture < static_cast<int>(tiles.size()))
    {
        DrawToneTile(tiles[skill.picture], center, {smallTile, smallTile}, GetToneColor(GetIntentTone(skill)), dice && skill.hits <= 0 ? brokenTint : WHITE);
    }
    if (IsCharging(battle.GetEnemies()[enemy], skill))
    {
        DrawIcon(assets.chargeIcon, center, chargeScale, dice && skill.hits <= 0 ? brokenTint : WHITE);
    }
    if (!IsPlayingBack(state))
    {
        DrawOwnerTab(battle, focus, enemy, slot, skill, rect);
    }
    DrawSpeedDie(assets, rect, skill.speed);
    Vector2 side{rect.x + rect.width + sideGap + sideWidth / 2.0f, center.y};
    if (focus.choosing && battle.CanChoose(focus.hero, focus.choice, enemy, slot))
    {
        DrawOffer(battle, assets, focus, enemy, slot, side);
    }
    else if (dice)
    {
        DrawDiceSide(state, battle, assets, enemy, slot, rect, side);
    }
    else
    {
        DrawValueSide(battle, assets, skill, enemy, side);
    }
}

bool ShowsSpecialName(const Battle &battle, const Intent &skill, int enemy)
{
    return skill.special || IsCharging(battle.GetEnemies()[enemy], skill);
}

static void DrawSkillName(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    const Intent &skill = state.enemies[enemy].skills[slot];
    bool charging = !IsPlayingBack(state) && IsCharging(battle.GetEnemies()[enemy], skill);
    std::string text = Tr(skill.name.c_str());
    if (charging)
    {
        text = TextFormat(Tr("Next: %s"), Tr(GetComingSpecial(battle.GetEnemies()[enemy]).name.c_str()));
    }
    const char *name = text.c_str();
    Rectangle row = GetRowRect(GetSkillTileRect(state, battle, assets, enemy, slot));
    float half = MeasureTextEx(assets.font, name, nameText, 0.0f).x / 2.0f + plateEdge * 2.0f;
    float x = std::min(row.x + row.width / 2.0f, screenWidth - half);
    DrawPlated(assets, name, {x, row.y - nameUp}, nameText, ShowsSpecialName(battle, skill, enemy) ? warnColor : goldColor);
}

void DrawEnemyIntent(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, const Focus &focus)
{
    if (IsClashing(state))
    {
        return;
    }
    for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
    {
        if (!IsPlayingBack(state) || IsActiveSkill(state, enemy, slot))
        {
            DrawSkillRow(state, battle, assets, enemy, slot, focus);
            if (IsPlayingBack(state) || ShowsSpecialName(battle, state.enemies[enemy].skills[slot], enemy))
            {
                DrawSkillName(state, battle, assets, enemy, slot);
            }
        }
    }
}
