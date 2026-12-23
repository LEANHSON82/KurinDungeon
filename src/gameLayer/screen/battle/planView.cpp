#include "planView.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "dashboardView.h"
#include "intentView.h"
#include "cards/cardDatabase.h"
#include "screen/cardView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float heroTileAboveFeet = 226.0f;
const float heroTileScale = 2.0f;
const float tileWidth = 24.0f;
const float tileHeight = 28.0f;
const float cornerDieScale = 2.0f;
const float cornerNumber = 28.0f;
const float cornerOut = 4.0f;
const float emptyTop = 150.0f;
const float dangerAboveFeet = 174.0f;
const float dangerIcon = 2.0f;
const float dangerText = 32.0f;
const float dangerEdge = 6.0f;
const float dangerShade = 0.9f;
const float arcRise = 60.0f;
const float arcWide = 5.0f;
const float arcThin = 4.0f;
const float arcEdge = 2.0f;
const float arcSpread = 14.0f;
const float arcHead = 14.0f;
const float quietFade = 0.25f;
const int crowdedSkills = 3;
const float arcRight = 9.0f;
const float arcAbove = 3.0f;

Vector2 GetHeroTilePoint(const Battle &battle, int hero)
{
    Vector2 feet = GetActorFeet(battle, GetHeroActor(hero));
    return {feet.x, feet.y - heroTileAboveFeet};
}

static Rectangle GetHeroTileRect(const Battle &battle, int hero)
{
    Vector2 point = GetHeroTilePoint(battle, hero);
    float width = tileWidth * heroTileScale;
    float height = tileHeight * heroTileScale;
    return {point.x - width / 2.0f, point.y - height / 2.0f, width, height};
}

int GetPlanUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &)
{
    for (int i = 0; i < static_cast<int>(state.panels.size()); i++)
    {
        if (state.panels[i].plan.choice != noChoice && IsHovered(GetHeroTileRect(battle, i)))
        {
            return i;
        }
    }
    return -1;
}

void DrawSpeedDie(const Assets &assets, Rectangle tile, int speed, bool hero)
{
    Vector2 center{tile.x + cornerOut / 2.0f, tile.y + cornerOut / 2.0f};
    DrawIcon(hero ? assets.speedHero : assets.speedEnemy, center, cornerDieScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", speed), center, cornerNumber, textColor);
}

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

static Vector2 GetHeroTop(const Battle &battle, int hero)
{
    if (!battle.HasPlan(hero))
    {
        Vector2 feet = GetActorFeet(battle, GetHeroActor(hero));
        return {feet.x, feet.y - emptyTop};
    }
    Rectangle tile = GetHeroTileRect(battle, hero);
    return {tile.x + tile.width / 2.0f + arcRight, tile.y - arcAbove};
}

static Vector2 GetSkillTop(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    Rectangle tile = GetSkillTileRect(state, battle, assets, enemy, slot);
    return {tile.x + tile.width / 2.0f + arcRight, tile.y - arcAbove};
}

static void DrawEnemyArcs(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    int hoveredEnemy = -1;
    int hoveredSkill = -1;
    GetSkillUnderMouse(state, battle, assets, hoveredEnemy, hoveredSkill);
    int hoveredHero = GetHeroUnderMouse(battle);
    bool busy = hoveredEnemy != -1 || hoveredHero != -1 || state.selectedHero != -1;
    int shown = 0;
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        shown += CountShownSkills(state, enemy);
    }
    busy = busy || shown > crowdedSkills;
    int order = 0;
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
        {
            order++;
            const Intent &skill = GetSkill(battle.GetEnemies()[enemy], slot);
            bool strikes = HasAttackDice(skill.type) || skill.type == IntentType::Explode;
            if (!strikes || battle.GetClasher(enemy, slot) != -1)
            {
                continue;
            }
            bool hot = (enemy == hoveredEnemy && slot == hoveredSkill) || skill.aim == hoveredHero;
            hot = hot || (state.selectedHero != -1 && enemy == state.target && slot == state.targetSlot);
            Vector2 from = GetSkillTop(state, battle, assets, enemy, slot);
            DrawArc(from, GetHeroTop(battle, skill.aim), warnColor, hot ? arcWide : arcThin, hot || !busy ? 1.0f : quietFade, GetRise(order));
        }
    }
}

static void DrawHeroArc(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int target, int slot, bool clashes, float fade)
{
    Vector2 from = GetHeroTop(battle, hero);
    Vector2 to = GetSkillTop(state, battle, assets, target, slot);
    DrawArc(from, to, clashes ? goldColor : textColor, clashes ? arcWide : arcThin, fade, GetRise(hero));
}

void DrawArcs(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsPlayingBack(state) || battle.IsOver())
    {
        return;
    }
    DrawEnemyArcs(state, battle, assets);
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        const PlannedSkill &plan = battle.GetPlan(hero);
        if (battle.HasPlan(hero) && battle.IsEnemyAlive(plan.target) && hero != state.selectedHero)
        {
            DrawHeroArc(state, battle, assets, hero, plan.target, plan.slot, battle.GetClasher(plan.target, plan.slot) == hero, state.selectedHero != -1 ? quietFade : 1.0f);
        }
    }
    if (state.selectedHero != -1 && battle.IsEnemyAlive(state.target))
    {
        bool clashes = battle.CanTakeClash(state.selectedHero, state.target, state.targetSlot);
        DrawHeroArc(state, battle, assets, state.selectedHero, state.target, state.targetSlot, clashes, 1.0f);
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
    Vector2 feet = GetActorFeet(battle, GetHeroActor(hero));
    Vector2 point{feet.x, feet.y - dangerAboveFeet};
    float iconRoom = assets.swordIcon.width * dangerIcon;
    float room = width + iconRoom + dangerEdge * 2.0f;
    float left = point.x - room / 2.0f;
    Rectangle plate{left, point.y - dangerText / 2.0f, room, dangerText};
    DrawRectangleRec(plate, Fade(inkColor, dangerShade));
    DrawIcon(assets.swordIcon, {left + dangerEdge + iconRoom / 2.0f, point.y}, dangerIcon, WHITE);
    DrawTextOutlined(assets.font, text, {left + dangerEdge + iconRoom + width / 2.0f, point.y}, dangerText, warnColor);
}

static void DrawHeroTile(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero)
{
    const HeroPanel &panel = state.panels[hero];
    if (state.heroes[hero].dead)
    {
        return;
    }
    Rectangle tile = GetHeroTileRect(battle, hero);
    Vector2 center = GetHeroTilePoint(battle, hero);
    if (panel.plan.choice == noChoice)
    {
        return;
    }
    DrawSkillPicture(assets, panel.plan.card, center, heroTileScale, WHITE);
    DrawSpeedDie(assets, tile, panel.speed, true);
}

void DrawPlan(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsPlayingBack(state))
    {
        return;
    }
    for (int hero = 0; hero < static_cast<int>(state.panels.size()); hero++)
    {
        DrawHeroTile(state, battle, assets, hero);
        DrawDanger(state, battle, assets, hero);
    }
}
