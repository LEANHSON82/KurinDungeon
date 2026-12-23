#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battleMotion.h"
#include "battlePlayback.h"
#include "clashView.h"
#include "dashboardView.h"
#include "infoView.h"
#include "intentView.h"
#include "matchView.h"
#include "planView.h"
#include "shotMotion.h"
#include "assets/toneImage.h"
#include "cards/cardDatabase.h"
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
const float blockAbove = 32.0f;
const float markOut = 10.0f;
const float markSize = 18.0f;
const float markEdge = 4.0f;
const float markIconScale = 1.0f;
const float blockScale = 4.0f;
const float blockText = 30.0f;
const int crowdSize = 4;
const int statusesPerRow = 3;
const float statusBadgeWidth = 66.0f;
const float statusRowHeight = 36.0f;
const float statusIconOffset = 17.0f;
const float statusValueOffset = 47.0f;
const float statusIconScale = 2.0f;
const float statusText = 30.0f;
const float infoBelowFeet = 40.0f;
const float statusBelowFeet = 78.0f;

const float longestText = 240.0f;
const Color waitingTint{168, 170, 188, 255};
const float lungeDistance = 40.0f;
const float lungeTime = 0.35f;
const float knockDistance = 16.0f;
const float knockTime = 0.25f;
const float heroSpeechRight = 60.0f;
const float heroSpeechAbove = 108.0f;

const float hintY = 126.0f;
const float turnLabelY = 36.0f;
const float ruleLabelY = 78.0f;
const float ruleText = 32.0f;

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

static unsigned char Mix(int from, int to, float part)
{
    return static_cast<unsigned char>(from + (to - from) * part);
}

static Color MixTint(float part)
{
    return {Mix(255, waitingTint.r, part), Mix(255, waitingTint.g, part), Mix(255, waitingTint.b, part), 255};
}

static void DrawActor(const ActorView &actor, const CharacterSprites &sprites, Vector2 feet, bool flip)
{
    SpriteSheet sheet = GetAnimation(sprites, actor.animation, actor.attack);
    sheet.scale -= battleShrink;
    int frame = GetActorFrame(actor, sheet);
    feet.x += flip ? -GetLunge(actor) : GetLunge(actor);
    feet.y -= GetStepLift(actor);
    DrawSprite(sheet, frame, feet, flip, MixTint(actor.shade));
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
        order.push_back({GetActorSpot(state, battle, GetHeroActor(i)).y, GetHeroActor(i)});
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        order.push_back({GetActorSpot(state, battle, i).y, i});
    }
    std::stable_sort(order.begin(), order.end(), StandsBehind);
    for (const std::pair<float, int> &place : order)
    {
        int actor = place.second;
        Vector2 feet = GetActorSpot(state, battle, actor);
        const ActorView &view = IsHero(actor) ? state.heroes[GetHeroIndex(actor)] : state.enemies[actor];
        DrawActor(view, GetActorSprites(battle, assets, actor), {feet.x + GetClashPush(state, actor), feet.y}, !IsHero(actor));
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

static Texture2D GetDamageIcon(const Assets &assets, DamageType type)
{
    switch (type)
    {
    case DamageType::Fire:
        return assets.burnIcon;
    case DamageType::Magic:
        return assets.magicIcon;
    default:
        return assets.swordIcon;
    }
}

static void DrawWeakMark(const Battle &battle, const Assets &assets, int enemy, Vector2 feet, float width, const Focus &focus)
{
    DamageType weak = GetEnemyDefinition(battle.GetEnemies()[enemy].id).weak;
    Vector2 center{feet.x + width / 2.0f + markOut, feet.y + infoBelowFeet};
    bool matches = false;
    if (focus.choosing && focus.hero != -1 && focus.choice != noChoice)
    {
        const Card &card = GetCard(battle.GetChoice(focus.hero, focus.choice));
        matches = card.kind == CardKind::Attack && card.damage == weak;
    }
    DrawPoly(center, 4, markSize + markEdge * 2.0f, 0.0f, matches ? goldColor : inkColor);
    DrawPoly(center, 4, markSize, 0.0f, GetToneColor(GetDamageTone(weak)));
    DrawPoly(center, 4, markSize - markEdge, 0.0f, inkColor);
    DrawIcon(GetDamageIcon(assets, weak), center, markIconScale, WHITE);
}

static void DrawInfo(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    for (int i = 0; i < static_cast<int>(state.heroes.size()); i++)
    {
        if (!state.heroes[i].dead)
        {
            DrawActorInfo(assets, state.heroes[i], GetActorSpot(state, battle, GetHeroActor(i)), heroBarWidth, battle.GetPlayer().heroes[i].maxHp);
        }
    }
    float width = battle.GetEnemySlots() >= crowdSize ? crowdBarWidth : barWidth;
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        if (!state.enemies[i].dead)
        {
            DrawActorInfo(assets, state.enemies[i], GetActorSpot(state, battle, i), width, battle.GetEnemies()[i].maxHp);
            DrawWeakMark(battle, assets, i, GetActorSpot(state, battle, i), width, focus);
        }
    }
    for (int i = 0; i < static_cast<int>(state.enemies.size()); i++)
    {
        DrawEnemyIntent(state, battle, assets, i, focus);
    }
}

static void DrawFloatingTexts(const BattleScreenState &state, const Assets &assets)
{
    for (const FloatingText &text : state.texts)
    {
        float width = MeasureTextEx(assets.font, text.text.c_str(), titleText, 0.0f).x;
        DrawTextOutlined(assets.font, text.text.c_str(), text.position, width > longestText ? smallText : titleText, text.color);
    }
}

static void DrawHint(const Battle &battle, const Assets &assets)
{
    int planned = 0;
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        planned += battle.HasPlan(i) ? 1 : 0;
    }
    const char *hint = "Click a skill or drag it onto an enemy skill. Hold it to defend";
    if (planned > 0)
    {
        hint = planned >= battle.CountHeroesAlive() ? "Everyone is ready: press End Turn" : "Plan the other heroes, or press End Turn";
    }
    if (GetHeroUnderMouse(battle) != -1 || GetEnemyUnderMouse(battle) != -1)
    {
        hint = "Hold the mouse to read about this fighter";
    }
    DrawTextOutlined(assets.font, hint, {screenWidth / 2.0f, hintY}, smallText, planned > 0 ? goldColor : peachColor);
}

static void DrawHeroSpeech(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsClashing(state) || state.lineTime <= 0.0f || state.talker >= static_cast<int>(state.heroes.size()) || state.heroes[state.talker].dead)
    {
        return;
    }
    int hero = GetHeroActor(state.talker);
    Vector2 feet = GetActorSpot(state, battle, hero);
    float headY = feet.y - heroSpeechAbove - GetActorSprites(battle, assets, hero).headLift;
    DrawSpeech(assets, state.heroLine.c_str(), {feet.x + heroSpeechRight, headY}, false);
}

static void DrawTurnSigns(const BattleScreenState &state, const Assets &assets)
{
    if (IsPlayingBack(state))
    {
        DrawLockedButton(assets, GetEndTurnButton(), "End Turn");
        DrawLockedButton(assets, GetAutoButton(), "Auto");
        return;
    }
    DrawButton(assets, GetEndTurnButton(), "End Turn", true);
    DrawButton(assets, GetAutoButton(), "Auto", false);
}

static void DrawHud(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    DrawFireflies(assets);
    DrawDashboard(state, battle, assets, focus);
    DrawTurnSigns(state, assets);
    DrawHeroSpeech(state, battle, assets);
}

void DrawBattleScreen(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    DrawStageScene(state.scene);
    DrawStageBar();
    if (!state.rushing)
    {
        DrawTextOutlined(assets.font, TextFormat(Tr("Turn %d"), state.turn), {screenWidth / 2.0f, turnLabelY}, smallText, peachColor);
    }
    if (!state.rushing && battle.GetRule() != BattleRule::None)
    {
        DrawTextOutlined(assets.font, GetBattleRuleText(battle.GetRule()), {screenWidth / 2.0f, ruleLabelY}, ruleText, goldColor);
    }

    DrawActors(state, battle, assets);
    Focus focus = GetFocus(state, battle, assets);
    DrawArcs(state, battle, assets, focus);
    DrawInfo(state, battle, assets, focus);
    DrawFloatingTexts(state, assets);

    if (state.finished)
    {
        bool won = battle.GetResult() == BattleResult::Won;
        DrawScreenShade(120);
        DrawHud(state, battle, assets, focus);
        DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
        DrawHeading(assets.titleFont, won ? "Victory" : "Defeat", {screenWidth / 2.0f, resultY}, bannerText, won ? goldColor : redColor);
        DrawButton(assets, GetContinueButton(), "Continue", true);
        return;
    }

    DrawHud(state, battle, assets, focus);
    DrawPlan(state, battle, assets, focus);
    DrawClash(state, battle, assets);
    DrawMatch(state, battle, assets, focus);
    if (!IsPlayingBack(state) && focus.enemy == -1 && focus.hero == -1)
    {
        DrawHint(battle, assets);
    }
    DrawRelicBar(assets, battle.GetRelics(), relicBarPosition);
    DrawActorInfoPanel(state, battle, assets);
    DrawDraggedSkill(state, battle, assets, focus);
}
