#include "planView.h"
#include <algorithm>
#include <cmath>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "intentView.h"
#include "cards/cardDatabase.h"
#include "language/language.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float dockScale = 3.0f;
const float dockStep = 84.0f;
const float dockRoom = 168.0f;
const float heroDockAboveFeet = 320.0f;
const float slotWidth = 72.0f;
const float slotHeight = 84.0f;
const float slotStep = 86.0f;
const float slotEdge = 3.0f;
const float dieAboveFeet = 142.0f;
const float dieScale = 3.0f;
const float dieGap = 8.0f;
const float dieNumber = 30.0f;
const float skillDieScale = 2.0f;
const float skillDieOut = 6.0f;
const float skillDieNumber = 22.0f;
const float speedLabelLeft = 64.0f;
const float speedLabelText = 26.0f;
const float arcRise = 70.0f;
const float arcWide = 5.0f;
const float arcThin = 3.0f;
const float arcEdge = 2.0f;
const float arcSpread = 22.0f;
const float arcHead = 14.0f;
const float activeLift = 14.0f;
const float dockNumberSize = 30.0f;
const float dockNumberX = 10.0f;
const float dockNumberY = 10.0f;
const float dockDieScale = 2.0f;
const float dockDieStep = 34.0f;
const int dockDiceShown = 2;
const float slotShade = 0.55f;
const Color lockedTint{150, 154, 170, 255};
const Color slotColor{92, 96, 120, 255};

bool NeedsSkill(const Battle &battle, const Card &card)
{
    return battle.TakesSkill(card) && card.target != Target::AllEnemies;
}

bool CanPlaySomewhere(const Battle &battle, int handIndex)
{
    if (battle.CanPlayCard(handIndex, -1))
    {
        return true;
    }
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        for (int slot = 0; slot < CountSkills(battle.GetEnemies()[i]); slot++)
        {
            if (battle.CanPlayCard(handIndex, i, slot))
            {
                return true;
            }
        }
    }
    return false;
}

const std::vector<PlannedCard> &GetShownPlan(const BattleScreenState &state, const Battle &battle)
{
    return state.shownPlan.empty() ? battle.GetPlan() : state.shownPlan;
}

static bool IsResolving(const BattleScreenState &state)
{
    return !state.shownPlan.empty();
}

static bool IsPlanShown(const BattleScreenState &state, int index)
{
    return !IsResolving(state) || index >= static_cast<int>(state.shownDone.size()) || !state.shownDone[index];
}

static const std::vector<int> &GetShownSpeeds(const BattleScreenState &state, const Battle &battle)
{
    return IsResolving(state) ? state.shownSpeeds : battle.GetHeroSpeeds();
}

static Vector2 GetHeroDiePoint(const BattleScreenState &state, const Battle &battle, int index)
{
    int count = static_cast<int>(GetShownSpeeds(state, battle).size());
    Vector2 feet = GetActorFeet(playerActor, battle.GetEnemySlots());
    return {feet.x + (index - (count - 1) / 2.0f) * slotStep, feet.y - dieAboveFeet};
}

static Rectangle GetHeroSlotRect(const BattleScreenState &state, const Battle &battle, int index)
{
    Vector2 die = GetHeroDiePoint(state, battle, index);
    float half = 8.0f * dieScale;
    return {die.x - slotWidth / 2.0f, die.y - half - dieGap - slotHeight, slotWidth, slotHeight};
}

static Rectangle GetHeroColumnRect(const BattleScreenState &state, const Battle &battle, int index)
{
    Rectangle rect = GetHeroSlotRect(state, battle, index);
    rect.height += dieGap + 16.0f * dieScale;
    return rect;
}

static Rectangle GetSkillSpeedRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    Rectangle tile = GetSkillTileRect(state, battle, assets, enemy, slot);
    float size = 16.0f * skillDieScale;
    return {tile.x - skillDieOut, tile.y - skillDieOut, size, size};
}

int GetHeroSlotUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    (void)assets;
    for (int i = 0; i < static_cast<int>(battle.GetHeroSpeeds().size()) && !IsResolving(state); i++)
    {
        if (IsHovered(GetHeroColumnRect(state, battle, i)))
        {
            return i;
        }
    }
    return -1;
}

int GetChosenHeroSlot(const BattleScreenState &state, const Battle &battle, int enemy, int slot)
{
    return battle.IsHeroSlotFree(state.heroSlot) ? state.heroSlot : battle.PickHeroSlot(enemy, slot);
}

static int GetPreviewSlot(const BattleScreenState &state, const Battle &battle)
{
    if (state.selectedCard == -1 || IsResolving(state))
    {
        return -1;
    }
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    if (!battle.TakesSkill(card))
    {
        return -1;
    }
    return GetChosenHeroSlot(state, battle, card.target == Target::AllEnemies ? -1 : state.target, state.targetSlot);
}

static Vector2 GetSlotTop(const BattleScreenState &state, const Battle &battle, int heroSlot)
{
    Rectangle rect = GetHeroSlotRect(state, battle, heroSlot);
    bool empty = battle.IsHeroSlotFree(heroSlot) && heroSlot != GetPreviewSlot(state, battle);
    return {rect.x + rect.width / 2.0f, empty ? rect.y + rect.height : rect.y};
}

static Vector2 GetSkillSide(const BattleScreenState &state, const Battle &battle, const Assets &assets, int enemy, int slot)
{
    Rectangle tile = GetSkillTileRect(state, battle, assets, enemy, slot);
    return {tile.x + tile.width / 2.0f, tile.y};
}

static float GetRise(int heroSlot)
{
    return arcRise - heroSlot * arcSpread;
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

static void DrawClashArc(Vector2 from, Vector2 to, float rise)
{
    DrawArc(from, to, goldColor, arcWide, 1.0f, rise);
}

static void DrawWires(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsResolving(state) || IsPlayingBack(state))
    {
        return;
    }
    const std::vector<PlannedCard> &plan = battle.GetPlan();
    int hoveredSlot = GetHeroSlotUnderMouse(state, battle, assets);
    int preview = GetPreviewSlot(state, battle);
    int hoveredEnemy = -1;
    int hoveredSkill = -1;
    GetSkillUnderMouse(state, battle, assets, hoveredEnemy, hoveredSkill);
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
        {
            if (!battle.CanClash(enemy, slot))
            {
                continue;
            }
            Vector2 skill = GetSkillSide(state, battle, assets, enemy, slot);
            int clasher = battle.GetClasher(enemy, slot);
            int aim = GetSkill(battle.GetEnemies()[enemy], slot).aim;
            if (clasher != -1)
            {
                DrawClashArc(GetSlotTop(state, battle, plan[clasher].heroSlot), skill, GetRise(plan[clasher].heroSlot));
                continue;
            }
            bool hot = aim == hoveredSlot || aim == preview || (enemy == hoveredEnemy && slot == hoveredSkill);
            hot = hot || (state.selectedCard != -1 && enemy == state.target && slot == state.targetSlot);
            DrawArc(skill, GetSlotTop(state, battle, aim), redColor, hot ? arcWide : arcThin, 1.0f, GetRise(aim));
        }
    }
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        for (int enemy = 0; enemy < static_cast<int>(plan[i].slots.size()) && plan[i].heroSlot != -1; enemy++)
        {
            int slot = plan[i].slots[enemy];
            if (slot >= 0 && slot < CountShownSkills(state, enemy) && battle.GetClasher(enemy, slot) != i)
            {
                DrawArc(GetSlotTop(state, battle, plan[i].heroSlot), GetSkillSide(state, battle, assets, enemy, slot), textColor, arcThin, 0.8f, GetRise(plan[i].heroSlot));
            }
        }
    }
    if (state.selectedCard == -1 || !battle.IsEnemyAlive(state.target))
    {
        return;
    }
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    if (NeedsSkill(battle, card) && preview != -1 && battle.CanPlayCard(state.selectedCard, state.target, state.targetSlot))
    {
        Vector2 from = GetSlotTop(state, battle, preview);
        Vector2 to = GetSkillSide(state, battle, assets, state.target, state.targetSlot);
        if (battle.CanTakeClash(preview, state.target, state.targetSlot))
        {
            DrawClashArc(from, to, GetRise(preview));
        }
        else
        {
            DrawArc(from, to, textColor, arcWide, 1.0f, GetRise(preview));
        }
    }
}

static int GetCardInSlot(const BattleScreenState &state, const Battle &battle, int heroSlot)
{
    const std::vector<PlannedCard> &plan = GetShownPlan(state, battle);
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        if (plan[i].heroSlot == heroSlot && IsPlanShown(state, i))
        {
            return i;
        }
    }
    return -1;
}

static void DrawHeroSlots(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    const std::vector<int> &speeds = GetShownSpeeds(state, battle);
    int hovered = GetHeroSlotUnderMouse(state, battle, assets);
    int preview = GetPreviewSlot(state, battle);
    if (!speeds.empty())
    {
        Vector2 first = GetHeroDiePoint(state, battle, 0);
        DrawTextOutlined(assets.font, Tr("Speed"), {first.x - speedLabelLeft, first.y}, speedLabelText, peachColor);
    }
    for (int i = 0; i < static_cast<int>(speeds.size()); i++)
    {
        Vector2 die = GetHeroDiePoint(state, battle, i);
        int card = GetCardInSlot(state, battle, i);
        bool hot = !IsResolving(state) && card == -1 && (i == preview || i == hovered);
        if (hot)
        {
            Rectangle rect = GetHeroSlotRect(state, battle, i);
            DrawRectangleRec(rect, Fade(inkColor, slotShade));
            DrawRectangleLinesEx(rect, slotEdge, goldColor);
        }
        bool spent = IsResolving(state) && card == -1;
        DrawIcon(assets.dieHero, die, dieScale, spent ? lockedTint : WHITE);
        DrawTextCenter(assets.font, TextFormat("%d", speeds[i]), die, dieNumber, inkColor);
    }
}

static void DrawSkillSpeeds(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    for (int enemy = 0; enemy < static_cast<int>(state.enemies.size()); enemy++)
    {
        for (int slot = 0; slot < CountShownSkills(state, enemy); slot++)
        {
            const Intent &skill = state.enemies[enemy].skills[slot];
            if (skill.speed <= 0)
            {
                continue;
            }
            Rectangle rect = GetSkillSpeedRect(state, battle, assets, enemy, slot);
            Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
            DrawIcon(assets.dieEnemy, center, skillDieScale, WHITE);
            DrawTextCenter(assets.font, TextFormat("%d", skill.speed), center, skillDieNumber, textColor);
        }
    }
}

static Rectangle GetHeroDock(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    const std::vector<PlannedCard> &plan = GetShownPlan(state, battle);
    int place = 0;
    int count = 0;
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        if (plan[i].heroSlot == -1 && IsPlanShown(state, i))
        {
            place += i < index ? 1 : 0;
            count++;
        }
    }
    float step = (count - 1) * dockStep > dockRoom ? dockRoom / (count - 1) : dockStep;
    const Texture2D &picture = assets.cardPictures[static_cast<int>(plan[index].card.id)];
    float width = picture.width * dockScale;
    float height = picture.height * dockScale;
    Vector2 feet = GetActorFeet(playerActor, battle.GetEnemySlots());
    float lift = GetActorSprites(battle, assets, playerActor).headLift;
    float x = feet.x + (place - (count - 1) / 2.0f) * step;
    float y = feet.y - heroDockAboveFeet - lift;
    return {x - width / 2.0f, y - height / 2.0f, width, height};
}

Rectangle GetDockRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    int heroSlot = GetShownPlan(state, battle)[index].heroSlot;
    if (heroSlot >= 0 && heroSlot < static_cast<int>(GetShownSpeeds(state, battle).size()))
    {
        return GetHeroSlotRect(state, battle, heroSlot);
    }
    return GetHeroDock(state, battle, assets, index);
}

int GetPlanUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsResolving(state))
    {
        return -1;
    }
    for (int i = static_cast<int>(battle.GetPlan().size()) - 1; i >= 0; i--)
    {
        if (IsHovered(GetDockRect(state, battle, assets, i)))
        {
            return i;
        }
    }
    return -1;
}

static Color GetKindColor(CardKind kind)
{
    switch (kind)
    {
    case CardKind::Attack:
        return redColor;
    case CardKind::Skill:
        return tealColor;
    case CardKind::Power:
        return goldColor;
    }
    return redColor;
}

static Rectangle Grow(Rectangle rect, float by)
{
    return {rect.x - by, rect.y - by, rect.width + by * 2.0f, rect.height + by * 2.0f};
}

static void DrawDocked(const Assets &assets, const PlannedCard &planned, Rectangle rect, int index, bool hot)
{
    const Card &card = GetCard(planned.card);
    const Texture2D &picture = assets.cardPictures[static_cast<int>(planned.card.id)];
    float scale = rect.width / picture.width;
    DrawRectangleRec(Grow(rect, scale * 2.0f), inkColor);
    DrawRectangleRec(Grow(rect, scale), hot ? goldColor : GetKindColor(card.kind));
    DrawRectangleRec(rect, inkColor);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    DrawIcon(picture, center, scale, planned.locked ? lockedTint : WHITE);
    if (planned.heroSlot != -1)
    {
        return;
    }
    DrawTextOutlined(assets.font, TextFormat("%d", index + 1), {rect.x + dockNumberX, rect.y + dockNumberY}, dockNumberSize, hot ? goldColor : textColor);
    int hits = std::min(dockDiceShown, CountHitDice(card));
    int blocks = std::min(dockDiceShown - hits, CountBlockDice(card));
    float x = center.x - (hits + blocks - 1) * dockDieStep / 2.0f;
    for (int i = 0; i < hits + blocks; i++)
    {
        DrawIcon(i < hits ? assets.dieHeroPips : assets.dieBlockPips, {x, rect.y + rect.height}, dockDieScale, WHITE);
        x += dockDieStep;
    }
}

void DrawPlan(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    const std::vector<PlannedCard> &plan = GetShownPlan(state, battle);
    if (state.finished)
    {
        return;
    }
    DrawWires(state, battle, assets);
    DrawSkillSpeeds(state, battle, assets);
    DrawHeroSlots(state, battle, assets);
    int hovered = GetPlanUnderMouse(state, battle, assets);
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        if (IsPlanShown(state, i))
        {
            bool active = IsResolving(state) && i == state.activePlan;
            Rectangle rect = GetDockRect(state, battle, assets, i);
            rect.y -= active ? activeLift : 0.0f;
            DrawDocked(assets, plan[i], rect, i, active || i == hovered);
        }
    }
}
