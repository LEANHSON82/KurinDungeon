#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battlePlayback.h"
#include "clashView.h"
#include "dashboardView.h"
#include "intentView.h"
#include "planView.h"
#include "shotMotion.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float barWidth = 192.0f;
const float crowdBarWidth = 132.0f;
const float heroBarWidth = 132.0f;
const float barHeight = 36.0f;
const float blockInset = 20.0f;
const float blockAbove = 36.0f;
const float blockScale = 5.0f;
const float blockText = 34.0f;
const int crowdSize = 4;
const int statusesPerRow = 2;
const float statusBadgeWidth = 66.0f;
const float statusRowHeight = 36.0f;
const float statusIconOffset = 17.0f;
const float statusValueOffset = 47.0f;
const float statusIconScale = 2.0f;
const float statusText = 30.0f;
const float infoBelowFeet = 46.0f;
const float statusBelowFeet = 84.0f;

const float moonCenterY = 846.0f;
const float moonLift = 12.0f;
const float endTurnSignY = 866.0f;

const float lungeDistance = 70.0f;
const float lungeTime = 0.35f;
const float knockDistance = 24.0f;
const float knockTime = 0.25f;
const float flashTime = 0.12f;
const float heroSpeechRight = 60.0f;
const float heroSpeechAbove = 130.0f;

const float hintY = 126.0f;
const float turnLabelY = 36.0f;
const float ruleLabelY = 78.0f;
const float ruleText = 32.0f;

const float infoTop = 44.0f;
const float infoGap = 24.0f;
const float infoSide = 60.0f;
const float infoEdge = 20.0f;
const float infoLineHeight = 36.0f;
const float infoPadding = 22.0f;
const float infoMinWidth = 240.0f;
const float infoTitleText = 36.0f;
const float infoText = 28.0f;

const float resultY = 400.0f;
const Vector2 relicBarPosition{12.0f, 0.0f};

static float GetLunge(const ActorView &actor)
{
    if (actor.animation == AnimationType::Attack && actor.time < lungeTime)
    {
        return std::sin(actor.time / lungeTime * PI) * lungeDistance;
    }
    if (actor.animation == AnimationType::Hurt && actor.time < knockTime)
    {
        return -std::sin(actor.time / knockTime * PI) * knockDistance;
    }
    return 0.0f;
}

static void DrawActor(const ActorView &actor, const CharacterSprites &sprites, Vector2 feet, bool flip)
{
    const SpriteSheet &sheet = GetAnimation(sprites, actor.animation, actor.attack);
    int frame = GetActorFrame(actor, sheet);
    feet.x += flip ? -GetLunge(actor) : GetLunge(actor);
    DrawSprite(sheet, frame, feet, flip, WHITE);
    if (actor.animation == AnimationType::Hurt && actor.time < flashTime)
    {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(sheet, frame, feet, flip, WHITE);
        EndBlendMode();
    }
}

static bool StandsBehind(const std::pair<float, int> &a, const std::pair<float, int> &b)
{
    return a.first < b.first;
}

static void DrawActors(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    std::vector<std::pair<float, int>> order;
    for (int i = static_cast<int>(state.heroes.size()) - 1; i >= 0; i--)
    {
        order.push_back({GetActorFeet(battle, GetHeroActor(i)).y, GetHeroActor(i)});
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        order.push_back({GetActorFeet(battle, i).y, i});
    }
    std::stable_sort(order.begin(), order.end(), StandsBehind);
    for (const std::pair<float, int> &place : order)
    {
        int actor = place.second;
        Vector2 feet = GetActorFeet(battle, actor);
        Vector2 shift = GetClashShift(state, battle, actor);
        const ActorView &view = IsHero(actor) ? state.heroes[GetHeroIndex(actor)] : state.enemies[actor];
        DrawActor(view, GetActorSprites(battle, assets, actor), {feet.x + shift.x, feet.y + shift.y}, !IsHero(actor));
    }
    DrawShots(state, battle, assets);
}

static void DrawBlockBadge(const Assets &assets, Vector2 center, int block)
{
    if (block <= 0)
    {
        return;
    }
    DrawIcon(assets.blockBadge, center, blockScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", block), center, blockText, textColor);
}

static void DrawStatuses(const Assets &assets, const Statuses &statuses, Vector2 center)
{
    std::vector<StatusType> active;
    for (int i = 0; i < statusCount; i++)
    {
        if (GetStatus(statuses, static_cast<StatusType>(i)) > 0)
        {
            active.push_back(static_cast<StatusType>(i));
        }
    }

    int count = static_cast<int>(active.size());
    for (int i = 0; i < count; i++)
    {
        int row = i / statusesPerRow;
        int inRow = std::min(statusesPerRow, count - row * statusesPerRow);
        float x = center.x + (i % statusesPerRow - inRow / 2.0f) * statusBadgeWidth;
        float y = center.y + row * statusRowHeight;
        DrawIcon(GetStatusIcon(assets, active[i]), {x + statusIconOffset, y}, statusIconScale, WHITE);
        DrawTextOutlined(assets.font, TextFormat("%d", GetStatus(statuses, active[i])), {x + statusValueOffset, y}, statusText, textColor);
    }
}

static void DrawActorInfo(const Assets &assets, const ActorView &view, Vector2 feet, float width, int maxHp)
{
    Vector2 center{feet.x, feet.y + infoBelowFeet};
    DrawHealthBar(assets, view.bar, center, width, barHeight, maxHp);
    DrawBlockBadge(assets, {center.x - width / 2.0f + blockInset, center.y - blockAbove}, view.block);
    DrawStatuses(assets, view.status, {feet.x, feet.y + statusBelowFeet});
}

static void DrawInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        if (!state.heroes[i].dead)
        {
            DrawActorInfo(assets, state.heroes[i], GetActorFeet(battle, GetHeroActor(i)), heroBarWidth, battle.GetPlayer().heroes[i].maxHp);
        }
    }
    float width = battle.GetEnemySlots() >= crowdSize ? crowdBarWidth : barWidth;
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        if (!state.enemies[i].dead)
        {
            DrawActorInfo(assets, state.enemies[i], GetActorFeet(battle, i), width, battle.GetEnemies()[i].maxHp);
        }
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        DrawEnemyIntent(state, battle, assets, i);
    }
}

static void DrawFloatingTexts(const BattleScreenState &state, const Assets &assets)
{
    for (const FloatingText &text : state.texts)
    {
        DrawTextOutlined(assets.font, text.text.c_str(), text.position, titleText, text.color);
    }
}

static bool IsPointing(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int enemy = -1;
    int slot = 0;
    return GetSkillUnderMouse(state, battle, assets, enemy, slot) || GetEnemyUnderMouse(battle) != -1 || GetHeroUnderMouse(battle) != -1;
}

static void DrawHint(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsPlayingBack(state) || state.selectedHero != -1)
    {
        return;
    }
    int planned = 0;
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        planned += battle.HasPlan(i) ? 1 : 0;
    }
    const char *hint = "Click a skill to use it, hold it to defend";
    if (planned > 0)
    {
        hint = planned >= battle.CountHeroesAlive() ? "Everyone is ready: press End Turn" : "Plan the other heroes, or press End Turn";
    }
    int back = GetPlanUnderMouse(state, battle, assets);
    if (back != -1)
    {
        hint = "Click to take this skill back";
    }
    else if (IsPointing(state, battle, assets))
    {
        return;
    }
    DrawTextOutlined(assets.font, hint, {screenWidth / 2.0f, hintY}, smallText, planned > 0 ? goldColor : peachColor);
}

static void DrawHeroSpeech(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.lineTime <= 0.0f || state.talker >= static_cast<int>(state.heroes.size()) || state.heroes[state.talker].dead)
    {
        return;
    }
    int hero = GetHeroActor(state.talker);
    Vector2 feet = GetActorFeet(battle, hero);
    float headY = feet.y - heroSpeechAbove - GetActorSprites(battle, assets, hero).headLift;
    DrawSpeech(assets, state.heroLine.c_str(), {feet.x + heroSpeechRight, headY}, false);
}

static void DrawTurnButtons(const BattleScreenState &state, const Assets &assets)
{
    Rectangle button = GetEndTurnButton();
    bool locked = IsPlayingBack(state);
    float lift = locked ? 0.0f : UpdateHover(assets, button) * moonLift;
    DrawIcon(locked ? assets.lockedMoon : assets.moon, {button.x + button.width / 2.0f, moonCenterY - lift}, uiScale, WHITE);
}

static void DrawTurnSigns(const BattleScreenState &state, const Assets &assets)
{
    Rectangle button = GetEndTurnButton();
    Rectangle sign{button.x, endTurnSignY, button.width, buttonHeight};
    if (IsPlayingBack(state))
    {
        DrawLockedButton(assets, sign, "End Turn");
        DrawLockedButton(assets, GetAutoButton(), "Auto");
        return;
    }
    DrawButton(assets, sign, "End Turn", true);
    DrawButton(assets, GetAutoButton(), "Auto", false);
}

static void DrawHud(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawStageBar(assets.battlePlants);
    DrawFireflies(assets);
    DrawDashboard(state, battle, assets);
    DrawTurnSigns(state, assets);
    DrawHeroSpeech(state, battle, assets);
}

static std::string DescribeGuard(DiceRange dice, bool broken)
{
    if (broken)
    {
        return "";
    }
    return std::string(TextFormat(Tr("Guard die %d-%d (beat it to cancel this)"), dice.low, dice.high)) + ". ";
}

static std::string DescribeIntent(const Battle &battle, int index, int slot)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    const Intent &intent = GetSkill(enemy, slot);
    DiceRange dice = intent.type == IntentType::Explode ? DiceRange{} : battle.GetEnemyDice(index, slot, intent.aim);
    bool broken = intent.hits <= 0;
    switch (intent.type)
    {
    case IntentType::Attack:
        if (broken)
        {
            return Tr("Next: nothing, you broke its attack");
        }
        if (intent.hits > 1)
        {
            return TextFormat(Tr("Next: attacks %d times for %d-%d damage"), intent.hits, dice.low, dice.high);
        }
        return TextFormat(Tr("Next: attacks for %d-%d damage"), dice.low, dice.high);
    case IntentType::Pierce:
        return broken ? Tr("Next: nothing, you broke its attack") : TextFormat(Tr("Next: attacks for %d-%d damage, ignoring Block"), dice.low, dice.high);
    case IntentType::Drain:
        return broken ? Tr("Next: nothing, you broke its attack") : TextFormat(Tr("Next: attacks for %d-%d damage and heals by the HP you lose"), dice.low, dice.high);
    case IntentType::Buff:
        if (broken)
        {
            return Tr("Next: nothing, you broke its die");
        }
        return TextFormat(Tr("Next: attacks for %d-%d damage and, if it hits, gains %d Strength"), dice.low, dice.high, intent.value);
    case IntentType::Debuff:
        if (broken)
        {
            return Tr("Next: nothing, you broke its attack");
        }
        return TextFormat(Tr("Next: attacks for %d-%d damage. On hit: %d %s"), dice.low, dice.high, intent.value, Tr(GetStatusDefinition(intent.status).name));
    case IntentType::Defend:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: gains %d Block"), intent.value);
    case IntentType::DefendAll:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: gives %d Block to every enemy"), intent.value);
    case IntentType::HealAll:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: heals every enemy %d HP"), intent.value);
    case IntentType::Charge:
        return DescribeGuard(dice, broken) + Tr("A very big attack comes after");
    case IntentType::Summon:
        return DescribeGuard(dice, broken) + TextFormat(Tr("On use: summons %d %s"), intent.value, Tr(GetEnemyDefinition(GetEnemyDefinition(enemy.id).summon).name.c_str()));
    case IntentType::Explode:
        return TextFormat(Tr("Next: explodes for %d damage, then dies"), battle.ModifyDamage(index, GetHeroActor(intent.aim), intent.value));
    }
    return "";
}

static void AddTraitLines(std::vector<std::string> &lines, const Enemy &enemy)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemy.id);
    if (definition.anger > 0)
    {
        lines.push_back(TextFormat(Tr("Anger: gains %d Strength each time an attack takes its HP"), definition.anger));
    }
    if (definition.splitCount > 0)
    {
        lines.push_back(TextFormat(Tr("Splits into %d %s when it dies"), definition.splitCount, Tr(GetEnemyDefinition(definition.splitInto).name.c_str())));
    }
    if (enemy.raging)
    {
        lines.push_back(Tr("Enraged: it now uses stronger moves"));
    }
    else if (!definition.rageMoves.empty())
    {
        lines.push_back(Tr("Becomes enraged at half HP"));
    }
    if (enemy.alone)
    {
        lines.push_back(Tr("Alone: it now uses other moves"));
    }
    else if (!definition.aloneMoves.empty())
    {
        lines.push_back(Tr("Uses other moves once it is alone"));
    }
    if (definition.canHelp)
    {
        lines.push_back(Tr("Heals everyone when an ally drops to half HP"));
    }
}

static void AddStatusLines(std::vector<std::string> &lines, const Statuses &statuses, int block)
{
    if (block > 0)
    {
        lines.push_back(TextFormat(Tr("Block %d: stops that much damage"), block));
    }
    for (int i = 0; i < statusCount; i++)
    {
        StatusType type = static_cast<StatusType>(i);
        int value = GetStatus(statuses, type);
        if (value > 0)
        {
            const StatusDefinition &status = GetStatusDefinition(type);
            lines.push_back(TextFormat("%s %d: %s", Tr(status.name), value, Tr(status.description)));
        }
    }
}

static void DrawInfoPanel(const Assets &assets, const std::vector<std::string> &lines, Vector2 bottom)
{
    float width = infoMinWidth;
    for (int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        float size = i == 0 ? infoTitleText : infoText;
        width = std::max(width, MeasureTextEx(assets.font, lines[i].c_str(), size, 0.0f).x + infoPadding * 2);
    }
    float height = infoPadding * 2 + lines.size() * infoLineHeight;
    float left = std::clamp(bottom.x - width / 2.0f, infoEdge, screenWidth - infoEdge - width);
    Rectangle box{left, bottom.y - height, width, height};
    if (box.y < infoTop)
    {
        box.x = bottom.x > screenWidth / 2.0f ? bottom.x - infoSide - width : bottom.x + infoSide;
        box.y = infoTop;
    }
    DrawTooltipPanel(assets, box);

    for (int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        Vector2 center{box.x + box.width / 2.0f, box.y + infoPadding + infoLineHeight * (i + 0.5f)};
        bool title = i == 0;
        DrawTextCenter(assets.font, lines[i].c_str(), center, title ? infoTitleText : infoText, title ? goldColor : textColor);
    }
}

static void DrawEnemyTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index, int only)
{
    const Enemy &enemy = battle.GetEnemies()[index];
    std::vector<std::string> lines{Tr(GetEnemyDefinition(enemy.id).name.c_str())};
    for (int slot = 0; slot < CountSkills(enemy); slot++)
    {
        if (only != -1 && only != slot)
        {
            continue;
        }
        const Intent &skill = GetSkill(enemy, slot);
        const char *aim = Tr(GetCharacter(battle.GetPlayer().heroes[skill.aim].character).name.c_str());
        lines.push_back(TextFormat(Tr("%s: speed %d, aims at %s"), Tr(skill.name.c_str()), skill.speed, aim));
        lines.push_back(DescribeIntent(battle, index, slot));
    }
    AddTraitLines(lines, enemy);
    AddStatusLines(lines, state.enemies[index].status, enemy.block);
    DrawInfoPanel(assets, lines, {GetActorFeet(battle, index).x, GetSkillTileRect(state, battle, assets, index, 0).y - infoGap});
}

static void DrawHeroTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    const HeroState &hero = battle.GetPlayer().heroes[index];
    const CharacterDefinition &character = GetCharacter(hero.character);
    std::vector<std::string> lines{DescribeHeroName(character)};
    lines.push_back(TextFormat(Tr("HP %d/%d"), hero.hp, hero.maxHp));
    lines.push_back(std::string(Tr(character.passiveName.c_str())) + ": " + Tr(character.passiveText.c_str()));
    if (battle.GetMorale(index) != 0)
    {
        lines.push_back(TextFormat(Tr("Morale %+d: added to every die"), battle.GetMorale(index)));
    }
    lines.push_back(TextFormat(Tr("Speed %d: faster heroes act first"), battle.GetSpeed(index)));
    AddStatusLines(lines, state.heroes[index].status, battle.GetHeroBlock(index));
    Vector2 tile = GetHeroTilePoint(battle, index);
    DrawInfoPanel(assets, lines, {tile.x, tile.y - infoGap * 2.0f});
}

static void DrawActorTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.selectedHero != -1)
    {
        return;
    }
    int enemy = GetEnemyUnderMouse(battle);
    int slot = -1;
    GetSkillUnderMouse(state, battle, assets, enemy, slot);
    int hero = GetHeroUnderMouse(battle);
    if (enemy != -1)
    {
        DrawEnemyTooltip(state, battle, assets, enemy, slot);
    }
    else if (hero != -1)
    {
        DrawHeroTooltip(state, battle, assets, hero);
    }
}

void DrawBattleScreen(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawStageScene(state.scene);
    if (!IsClashing(state))
    {
        DrawTextOutlined(assets.font, TextFormat(Tr("Turn %d"), state.turn), {screenWidth / 2.0f, turnLabelY}, smallText, peachColor);
    }
    if (!IsClashing(state) && battle.GetRule() != BattleRule::None)
    {
        DrawTextOutlined(assets.font, GetBattleRuleText(battle.GetRule()), {screenWidth / 2.0f, ruleLabelY}, ruleText, goldColor);
    }

    DrawTurnButtons(state, assets);
    DrawActors(state, battle, assets);
    DrawArcs(state, battle, assets);
    DrawInfo(state, battle, assets);
    DrawFloatingTexts(state, assets);

    if (state.finished)
    {
        bool won = battle.GetResult() == BattleResult::Won;
        DrawScreenShade(120);
        DrawHud(state, battle, assets);
        DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
        DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {screenWidth / 2.0f, resultY}, bannerText, won ? goldColor : redColor);
        DrawButton(assets, GetContinueButton(), "Continue", true);
        return;
    }

    DrawHud(state, battle, assets);
    DrawPlan(state, battle, assets);
    DrawClash(state, battle, assets);
    DrawChoiceTooltip(state, battle, assets);
    DrawForecast(state, battle, assets);
    DrawHint(state, battle, assets);
    DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
    if (!IsPlayingBack(state))
    {
        DrawActorTooltip(state, battle, assets);
    }
}
