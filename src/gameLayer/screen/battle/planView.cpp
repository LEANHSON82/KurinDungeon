#include "planView.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battleMotion.h"
#include "battlePlayback.h"
#include "intentView.h"
#include "combat/autoPlan.h"
#include "screen/cardView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float dangerAboveFeet = 148.0f;
const float dangerIcon = 2.0f;
const float dangerText = 32.0f;
const float dangerEdge = 6.0f;
const float dangerShade = 0.9f;
const float arcRise = 60.0f;
const float arcWide = 5.0f;
const float arcThin = 4.0f;
const float arcEdge = 2.0f;
const float arcHead = 14.0f;
const float arcAbove = 3.0f;
const float arcSpread = 14.0f;
const float landSpread = 5.0f;
const float quietFade = 0.7f;
const float hiddenFade = 0.25f;
const float heroTileAboveFeet = 200.0f;
const float heroTileScale = 2.0f;
const float heroTileWidth = 48.0f;
const float heroTileHeight = 56.0f;
const float slotEdge = 3.0f;
const float slotShade = 0.8f;
const float speedText = 28.0f;
const float oddsRight = 34.0f;
const float oddsText = 30.0f;

static void DrawArc(Vector2 from, Vector2 to, Color color, float width, float fade, float rise)
{
    Vector2 bend{(from.x + to.x) / 2.0f, std::min(from.y, to.y) - rise};
    DrawSplineSegmentBezierQuadratic(from, bend, to, width + arcEdge * 2.0f, Fade(inkColor, fade));
    DrawSplineSegmentBezierQuadratic(from, bend, to, width, Fade(color, fade));
    Vector2 way{to.x - bend.x, to.y - bend.y};
    float length = std::max(1.0f, std::sqrt(way.x * way.x + way.y * way.y));
    way = {way.x / length, way.y / length};
    Vector2 side{-way.y, way.x};
    Vector2 back{to.x - way.x * arcHead, to.y - way.y * arcHead};
    Vector2 left{back.x + side.x * arcHead / 2.0f, back.y + side.y * arcHead / 2.0f};
    Vector2 right{back.x - side.x * arcHead / 2.0f, back.y - side.y * arcHead / 2.0f};
    DrawTriangle(to, left, right, Fade(color, fade));
    DrawTriangle(to, right, left, Fade(color, fade));
}

static float GetRise(int order)
{
    return arcRise + order * arcSpread;
}

static Rectangle GetHeroTileRect(const BattleScreenState &state, const Battle &battle, int hero)
{
    Vector2 feet = GetActorSpot(state, battle, GetHeroActor(hero));
    return {feet.x - heroTileWidth / 2.0f, feet.y - heroTileAboveFeet - heroTileHeight / 2.0f, heroTileWidth, heroTileHeight};
}

static Vector2 GetHeroTop(const BattleScreenState &state, const Battle &battle, int hero)
{
    Rectangle tile = GetHeroTileRect(state, battle, hero);
    return {tile.x + tile.width / 2.0f, tile.y - arcAbove};
}

static Vector2 GetSkillTop(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot, int order)
{
    Rectangle tile = GetSkillTileRect(state, battle, assets, enemy, slot);
    return {tile.x + tile.width / 2.0f + (order - battle.GetHeroCount() / 2) * landSpread, tile.y - arcAbove};
}

static bool IsUnanswered(const Battle &battle, int enemy, int slot)
{
    const Intent &skill = GetSkill(battle.GetEnemies()[enemy], slot);
    bool strikes = HasAttackDice(skill.type) || skill.type == IntentType::Explode;
    return strikes && battle.GetClasher(enemy, slot) == -1;
}

static void DrawEnemyArcs(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus, int watched)
{
    int order = 0;
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
        {
            order++;
            bool aimed = enemy == focus.enemy && slot == focus.slot;
            bool answered = aimed && focus.hero != -1 && battle.CanTakeClash(focus.hero, enemy, slot);
            if (!IsUnanswered(battle, enemy, slot) || answered)
            {
                continue;
            }
            int aim = GetSkill(battle.GetEnemies()[enemy], slot).aim;
            bool hot = aimed || aim == watched;
            float fade = watched == -1 && focus.enemy == -1 ? quietFade : hiddenFade;
            Vector2 from = GetSkillTop(state, battle, assets, enemy, slot, battle.GetHeroCount() / 2);
            DrawArc(from, GetHeroTop(state, battle, aim), warnColor, arcThin, hot ? 1.0f : fade, GetRise(order));
        }
    }
}

static void DrawHeroArc(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int target, int slot, bool clashes, float fade)
{
    DrawArc(GetHeroTop(state, battle, hero), GetSkillTop(state, battle, assets, target, slot, hero), clashes ? goldColor : textColor, clashes ? arcWide : arcThin, fade, GetRise(hero));
}

void DrawArcs(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    if (IsPlayingBack(state) || battle.IsOver())
    {
        return;
    }
    int watched = focus.hero != -1 ? focus.hero : GetHeroUnderMouse(battle);
    bool busy = watched != -1 || focus.enemy != -1;
    DrawEnemyArcs(state, battle, assets, focus, watched);
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        const PlannedSkill &plan = battle.GetPlan(hero);
        if (battle.HasPlan(hero) && battle.IsEnemyAlive(plan.target) && hero != focus.hero)
        {
            bool aimed = plan.target == focus.enemy && plan.slot == focus.slot && !focus.choosing;
            DrawHeroArc(state, battle, assets, hero, plan.target, plan.slot, battle.GetClasher(plan.target, plan.slot) == hero, busy && !aimed ? hiddenFade : 1.0f);
        }
    }
    if (focus.hero != -1 && focus.enemy != -1)
    {
        DrawHeroArc(state, battle, assets, focus.hero, focus.enemy, focus.slot, battle.CanTakeClash(focus.hero, focus.enemy, focus.slot), 1.0f);
    }
    else if (state.dragging)
    {
        DrawArc(GetHeroTop(state, battle, state.holdHero), GetMousePosition(), textColor, arcThin, 1.0f, arcRise);
    }
}

static void DrawHeroTile(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, const Focus &focus)
{
    if (state.heroes[hero].dead)
    {
        return;
    }
    const PlannedSkill &plan = state.panels[hero].plan;
    Rectangle tile = GetHeroTileRect(state, battle, hero);
    Vector2 center{tile.x + tile.width / 2.0f, tile.y + tile.height / 2.0f};
    if (hero == focus.hero)
    {
        float edge = slotEdge * 2.0f;
        DrawRectangleRec({tile.x - edge, tile.y - edge, tile.width + edge * 2.0f, tile.height + edge * 2.0f}, goldColor);
    }
    bool previewing = hero == focus.hero && focus.choosing;
    if (previewing)
    {
        DrawSkillPicture(assets, battle.GetChoice(hero, focus.choice), center, heroTileScale, WHITE);
    }
    else if (plan.choice == noChoice)
    {
        DrawRectangleRec(tile, Fade(inkColor, slotShade));
        DrawRectangleLinesEx(tile, slotEdge, unplayableTint);
    }
    else
    {
        DrawSkillPicture(assets, plan.card, center, heroTileScale, WHITE);
    }
    Vector2 corner{tile.x, tile.y};
    DrawIcon(assets.speedHero, corner, heroTileScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", state.panels[hero].speed), corner, speedText, textColor);
    if (!previewing && plan.choice != noChoice && battle.HasPlan(hero) && battle.GetClasher(plan.target, plan.slot) == hero)
    {
        int percent = GuessSkill(battle, hero, plan.choice, plan.target, plan.slot).winPercent;
        DrawTextOutlined(assets.font, TextFormat("%d%%", percent), {tile.x + tile.width + oddsRight, center.y}, oddsText, GetOddsColor(percent));
    }
}

static DiceRange GetDanger(const Battle &battle, int hero)
{
    DiceRange danger;
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        int count = battle.IsEnemyAlive(enemy) ? CountSkills(battle.GetEnemies()[enemy]) : 0;
        for (int slot = 0; slot < count; slot++)
        {
            const Intent &skill = GetSkill(battle.GetEnemies()[enemy], slot);
            bool strikes = HasAttackDice(skill.type) || skill.type == IntentType::Explode;
            if (!strikes || skill.aim != hero || battle.GetClasher(enemy, slot) != -1)
            {
                continue;
            }
            DiceRange dice = battle.GetEnemyDice(enemy, slot, hero);
            int hits = std::max(1, skill.hits);
            danger.low += dice.low * hits;
            danger.high += dice.high * hits;
        }
    }
    int block = battle.GetHeroBlock(hero);
    danger.low = std::max(0, danger.low - block);
    danger.high = std::max(0, danger.high - block);
    return danger;
}

static void DrawDanger(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero)
{
    DiceRange danger = GetDanger(battle, hero);
    if (state.heroes[hero].dead || danger.high <= 0)
    {
        return;
    }
    const char *text = TextFormat("%d-%d", danger.low, danger.high);
    float width = MeasureTextEx(assets.font, text, dangerText, 0.0f).x;
    Vector2 feet = GetActorSpot(state, battle, GetHeroActor(hero));
    Vector2 point{feet.x, feet.y - dangerAboveFeet};
    float iconRoom = assets.swordIcon.width * dangerIcon;
    float room = width + iconRoom + dangerEdge * 2.0f;
    float left = point.x - room / 2.0f;
    Rectangle plate{left, point.y - dangerText / 2.0f, room, dangerText};
    DrawRectangleRec(plate, Fade(inkColor, dangerShade));
    DrawIcon(assets.swordIcon, {left + dangerEdge + iconRoom / 2.0f, point.y}, dangerIcon, WHITE);
    DrawTextOutlined(assets.font, text, {left + dangerEdge + iconRoom + width / 2.0f, point.y}, dangerText, warnColor);
}

void DrawPlan(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    if (IsPlayingBack(state))
    {
        return;
    }
    for (int hero = 0; hero < static_cast<int>(state.panels.size()); hero++)
    {
        DrawHeroTile(state, battle, assets, hero, focus);
        DrawDanger(state, battle, assets, hero);
    }
}
