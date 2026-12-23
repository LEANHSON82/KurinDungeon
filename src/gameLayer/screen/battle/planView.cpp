#include "planView.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "battleLayout.h"
#include "battleMotion.h"
#include "battlePlayback.h"
#include "intentView.h"
#include "cards/cardDatabase.h"
#include "combat/autoPlan.h"
#include "gameConfig.h"
#include "screen/cardView.h"
#include "screen/heroColor.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float dangerAboveFeet = 144.0f;
const float dangerIcon = 2.0f;
const float dangerText = 40.0f;
const float dangerEdge = 6.0f;
const float dangerShade = 0.9f;
const float arcRise = 30.0f;
const float arcGap = 36.0f;
const float smallestGap = 6.0f;
const float arcCeiling = 175.0f;
const float matchCeiling = 306.0f;
const float arcEdge = 2.0f;
const float softEdge = 2.0f;
const float softShade = 0.4f;
const float quietThick = 5.0f;
const float brightThick = 10.0f;
const float quietHead = 22.0f;
const float brightHead = 32.0f;
const float headWide = 0.55f;
const float curveSteps = 64.0f;
const float curveStep = 0.005f;
const float dashPitch = 40.0f;
const float dashPart = 0.62f;
const Color teamArrow{232, 164, 20, 255};
const Color enemyArrow{196, 24, 28, 255};
const Color teamCalm{214, 190, 138, 255};
const Color enemyCalm{208, 132, 126, 255};
const float arcAbove = 21.0f;
const float nameLift = 60.0f;
const float landSpread = 15.0f;
const float quietFade = 0.75f;
const float hiddenFade = 0.16f;
const float heroTileAboveFeet = 200.0f;
const float speedScale = 3.0f;
const float heroTileWidth = 66.0f;
const float heroTileHeight = 66.0f;
const float slotEdge = 6.0f;
const float slotShade = 0.8f;
const float speedText = 40.0f;
const float oddsRight = 32.0f;
const float oddsText = 40.0f;

struct Arc
{
    Vector2 from{};
    Vector2 to{};
    Color color = WHITE;
    float fade = 1.0f;
    bool solid = true;
};

static Vector2 GetArcPoint(const Arc &arc, Vector2 bend, float part)
{
    return GetSplinePointBezierQuad(arc.from, bend, arc.to, part);
}

static void DrawCurve(const Arc &arc, Vector2 bend, float start, float end, float thick, Color color)
{
    int steps = std::max(2, static_cast<int>((end - start) * curveSteps));
    std::vector<Vector2> strip;
    for (int i = 0; i <= steps; i++)
    {
        float part = start + (end - start) * static_cast<float>(i) / static_cast<float>(steps);
        Vector2 point = GetArcPoint(arc, bend, part);
        Vector2 before = GetArcPoint(arc, bend, part - curveStep);
        Vector2 after = GetArcPoint(arc, bend, part + curveStep);
        float dx = after.x - before.x;
        float dy = after.y - before.y;
        float half = thick / 2.0f / std::max(curveStep, std::sqrt(dx * dx + dy * dy));
        strip.push_back({point.x + dy * half, point.y - dx * half});
        strip.push_back({point.x - dy * half, point.y + dx * half});
    }
    DrawTriangleStrip(strip.data(), static_cast<int>(strip.size()), color);
}

static void DrawArcLine(const Arc &arc, Vector2 bend, float end, float thick, Color color)
{
    if (arc.solid)
    {
        DrawCurve(arc, bend, 0.0f, end, thick, color);
        return;
    }
    float length = std::hypot(arc.to.x - arc.from.x, arc.to.y - arc.from.y);
    int dashes = std::max(3, static_cast<int>(length / dashPitch));
    for (int i = 0; i < dashes; i++)
    {
        float start = end * static_cast<float>(i) / static_cast<float>(dashes);
        DrawCurve(arc, bend, start, start + end / static_cast<float>(dashes) * dashPart, thick, color);
    }
}

static void DrawArcHead(Vector2 tip, Vector2 way, float size, float edge, Color color)
{
    Vector2 side{-way.y, way.x};
    Vector2 front{tip.x + way.x * edge * 2.0f, tip.y + way.y * edge * 2.0f};
    Vector2 back{tip.x - way.x * (size + edge), tip.y - way.y * (size + edge)};
    float half = size * headWide + edge * 1.6f;
    Vector2 left{back.x + side.x * half, back.y + side.y * half};
    Vector2 right{back.x - side.x * half, back.y - side.y * half};
    DrawTriangle(front, right, left, color);
    DrawTriangle(front, left, right, color);
}

static void DrawArc(const Arc &arc, float peak)
{
    Vector2 bend{(arc.from.x + arc.to.x) / 2.0f, peak * 2.0f - (arc.from.y + arc.to.y) / 2.0f};
    bool bright = arc.fade >= 1.0f;
    float thick = bright ? brightThick : quietThick;
    float head = bright ? brightHead : quietHead;
    float length = std::max(1.0f, std::hypot(arc.to.x - bend.x, arc.to.y - bend.y));
    Vector2 way{(arc.to.x - bend.x) / length, (arc.to.y - bend.y) / length};
    float end = 1.0f - head * 0.8f / (length * 2.0f);
    if (arc.fade > hiddenFade)
    {
        DrawArcLine(arc, bend, end, thick + arcEdge * 2.0f + softEdge, Fade(inkColor, arc.fade * softShade));
        DrawArcLine(arc, bend, end, thick + arcEdge * 2.0f, Fade(inkColor, arc.fade));
        DrawArcHead(arc.to, way, head, arcEdge, Fade(inkColor, arc.fade));
    }
    DrawArcLine(arc, bend, end, thick + softEdge, Fade(arc.color, arc.fade * softShade));
    DrawArcLine(arc, bend, end, thick, Fade(arc.color, arc.fade));
    DrawArcHead(arc.to, way, head, 0.0f, Fade(arc.color, arc.fade));
}

static bool IsShorter(const Arc &a, const Arc &b)
{
    bool aHidden = a.fade <= hiddenFade;
    bool bHidden = b.fade <= hiddenFade;
    if (aHidden != bHidden)
    {
        return bHidden;
    }
    return std::abs(a.to.x - a.from.x) < std::abs(b.to.x - b.from.x);
}

static std::vector<float> GetPeaks(const std::vector<Arc> &arcs, float gap, float lowest)
{
    std::vector<float> peaks;
    for (const Arc &arc : arcs)
    {
        float peak = std::min(arc.from.y, arc.to.y) - arcRise;
        if (!peaks.empty())
        {
            peak = std::min(peak, peaks.back() - gap);
        }
        peaks.push_back(std::max(peak, lowest));
    }
    return peaks;
}

static void DrawArcList(std::vector<Arc> &arcs, float ceiling)
{
    if (arcs.empty())
    {
        return;
    }
    std::sort(arcs.begin(), arcs.end(), IsShorter);
    float gap = arcGap;
    while (gap > smallestGap && GetPeaks(arcs, gap, 0.0f).back() < ceiling)
    {
        gap -= 1.0f;
    }
    std::vector<float> peaks = GetPeaks(arcs, gap, ceiling);
    for (int pass = 0; pass < 2; pass++)
    {
        for (int i = 0; i < static_cast<int>(arcs.size()); i++)
        {
            bool bright = arcs[i].fade >= 1.0f;
            if (bright == (pass == 1))
            {
                DrawArc(arcs[i], peaks[i]);
            }
        }
    }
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
    bool besideName = ShowsSpecialName(battle, battle.GetEnemies()[enemy].intent, enemy);
    float lift = besideName ? nameLift : arcAbove;
    return {tile.x + tile.width / 2.0f + (order - battle.GetHeroCount() / 2) * landSpread, tile.y - lift};
}

static Color GetArcColor(const Battle &battle, int hero)
{
    return GetHeroColor(battle.GetPlayer().heroes[hero].character);
}

static void AddEnemyArcs(std::vector<Arc> &arcs, const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus, int watched)
{
    std::vector<int> landed(battle.GetHeroCount(), 0);
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
        {
            bool aimed = enemy == focus.enemy && slot == focus.slot;
            bool answered = aimed && focus.hero != -1 && battle.CanTakeClash(focus.hero, enemy, slot);
            if (!IsUnanswered(battle, enemy, slot) || answered)
            {
                continue;
            }
            int aim = GetSkill(battle.GetEnemies()[enemy], slot).aim;
            bool hot = aimed || (aim == watched && GetHeroUnderMouse(battle) == watched);
            Arc arc;
            arc.from = GetSkillTop(state, battle, assets, enemy, slot, battle.GetHeroCount() / 2);
            arc.to = GetHeroTop(state, battle, aim);
            arc.to.x += (landed[aim] + 2) / 2 * landSpread * (landed[aim] % 2 == 0 ? 1.0f : -1.0f);
            bool quiet = aim == watched || (watched == -1 && focus.enemy == -1);
            arc.fade = hot ? 1.0f : (quiet ? quietFade : hiddenFade);
            arc.color = hot ? enemyArrow : enemyCalm;
            arcs.push_back(arc);
            landed[aim]++;
            for (int hero = 0; hero < battle.GetHeroCount(); hero++)
            {
                bool wide = GetSkill(battle.GetEnemies()[enemy], slot).wide && (aimed || (hero == watched && GetHeroUnderMouse(battle) == watched));
                if (wide && hero != aim && battle.IsHeroAlive(hero))
                {
                    arc.to = GetHeroTop(state, battle, hero);
                    arc.fade = 1.0f;
                    arc.color = enemyArrow;
                    arc.solid = false;
                    arcs.push_back(arc);
                }
            }
        }
    }
}

static void AddHeroArc(std::vector<Arc> &arcs, const BattleScreenState &state, const Battle &battle, const Assets &assets, int hero, int target, int slot, bool clashes, float fade)
{
    Arc arc;
    arc.from = GetHeroTop(state, battle, hero);
    arc.to = GetSkillTop(state, battle, assets, target, slot, hero);
    arc.color = fade >= 1.0f ? teamArrow : teamCalm;
    arc.fade = fade;
    arc.solid = clashes;
    arcs.push_back(arc);
}

static void AddSpreadArcs(std::vector<Arc> &arcs, const BattleScreenState &state, const Battle &battle, const Assets &assets, DeckCard skill, int target, int slot)
{
    if (GetCard(skill).target != Target::AllEnemies || !battle.IsEnemyAlive(target))
    {
        return;
    }
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        if (enemy != target && battle.IsEnemyAlive(enemy) && CountShownSkills(state, enemy) > 0)
        {
            Arc arc;
            arc.from = GetSkillTop(state, battle, assets, target, slot, battle.GetHeroCount() / 2);
            arc.to = GetSkillTop(state, battle, assets, enemy, 0, battle.GetHeroCount() / 2);
            arc.color = teamArrow;
            arc.solid = false;
            arcs.push_back(arc);
        }
    }
}

void DrawArcs(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    if (IsPlayingBack(state) || battle.IsOver())
    {
        return;
    }
    std::vector<Arc> arcs;
    int watched = focus.hero != -1 ? focus.hero : GetHeroUnderMouse(battle);
    bool busy = watched != -1 || focus.enemy != -1;
    AddEnemyArcs(arcs, state, battle, assets, focus, watched);
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        const PlannedSkill &plan = battle.GetPlan(hero);
        if (battle.HasPlan(hero) && battle.IsEnemyAlive(plan.target) && hero != focus.hero)
        {
            bool aimed = plan.target == focus.enemy && plan.slot == focus.slot && !focus.choosing;
            AddHeroArc(arcs, state, battle, assets, hero, plan.target, plan.slot, battle.GetClasher(plan.target, plan.slot) == hero, aimed ? 1.0f : (busy ? hiddenFade : quietFade));
        }
    }
    if (watched != -1 && focus.enemy == -1 && battle.HasPlan(watched))
    {
        const PlannedSkill &plan = battle.GetPlan(watched);
        AddSpreadArcs(arcs, state, battle, assets, plan.card, plan.target, plan.slot);
    }
    if (focus.hero != -1 && focus.enemy != -1)
    {
        if (focus.choice != noChoice)
        {
            AddSpreadArcs(arcs, state, battle, assets, battle.GetChoice(focus.hero, focus.choice), focus.enemy, focus.slot);
        }
        AddHeroArc(arcs, state, battle, assets, focus.hero, focus.enemy, focus.slot, battle.CanTakeClash(focus.hero, focus.enemy, focus.slot), 1.0f);
    }
    else if (state.dragging)
    {
        Arc arc;
        arc.from = GetHeroTop(state, battle, state.holdHero);
        arc.to = GetMousePosition();
        arc.color = teamArrow;
        arcs.push_back(arc);
    }
    DrawArcList(arcs, busy ? matchCeiling : arcCeiling);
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
        float edge = slotEdge;
        DrawRectangleRec({tile.x - edge, tile.y - edge, tile.width + edge * 2.0f, tile.height + edge * 2.0f}, goldColor);
    }
    DrawTab(tile, {GetArcColor(battle, hero)});
    bool previewing = hero == focus.hero && focus.choosing;
    if (previewing)
    {
        DrawPlainTile(assets, battle.GetChoice(hero, focus.choice), center, WHITE);
    }
    else if (plan.choice == noChoice)
    {
        DrawRectangleRec(tile, Fade(inkColor, slotShade));
        DrawRectangleLinesEx(tile, slotEdge, unplayableTint);
    }
    else
    {
        DrawPlainTile(assets, plan.card, center, WHITE);
    }
    Vector2 corner{tile.x, tile.y};
    DrawIcon(assets.speedHero, corner, speedScale, WHITE);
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
            int percent = battle.GetStrikePercent(enemy, skill, hero, false);
            if (!IsUnanswered(battle, enemy, slot) || percent <= 0)
            {
                continue;
            }
            DiceRange dice = battle.GetEnemyDice(enemy, slot, hero);
            int hits = std::max(1, skill.hits);
            danger.low += dice.low * percent / 100 * hits;
            danger.high += dice.high * percent / 100 * hits;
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
    if (state.heroes[hero].dead || danger.high <= 0 || GetHeroUnderMouse(battle) != hero)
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
