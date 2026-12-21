#include "planView.h"
#include <algorithm>
#include "battleLayout.h"
#include "battlePlayback.h"
#include "intentView.h"
#include "cards/cardDatabase.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float dockScale = 3.0f;
const float dockStep = 84.0f;
const float dockRoom = 168.0f;
const float heroDockAboveFeet = 250.0f;
const float dockActiveLift = 18.0f;
const float dockNumberSize = 30.0f;
const float dockNumberX = 10.0f;
const float dockNumberY = 10.0f;
const float dockDieScale = 2.0f;
const float dockDieStep = 34.0f;
const int dockDiceShown = 2;
const float linkLength = 3.0f;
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

static std::vector<Rectangle> GetSkillDocks(const BattleScreenState &state, const Battle &battle, const Assets &assets, const PlannedCard &planned)
{
    std::vector<Rectangle> docks;
    for (int enemy = 0; enemy < static_cast<int>(planned.slots.size()); enemy++)
    {
        int slot = planned.slots[enemy];
        if (slot >= 0 && slot < CountShownSkills(state, enemy))
        {
            docks.push_back(GetSkillDockRect(state, battle, assets, enemy, slot));
        }
    }
    return docks;
}

static Rectangle GetHeroDock(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    const std::vector<PlannedCard> &plan = GetShownPlan(state, battle);
    int place = 0;
    int count = 0;
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        if (GetSkillDocks(state, battle, assets, plan[i]).empty())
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

std::vector<Rectangle> GetDockRects(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    std::vector<Rectangle> docks = GetSkillDocks(state, battle, assets, GetShownPlan(state, battle)[index]);
    if (docks.empty())
    {
        docks.push_back(GetHeroDock(state, battle, assets, index));
    }
    return docks;
}

Rectangle GetDockRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    return GetDockRects(state, battle, assets, index)[0];
}

int GetPlanUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (IsResolving(state))
    {
        return -1;
    }
    for (int i = static_cast<int>(battle.GetPlan().size()) - 1; i >= 0; i--)
    {
        for (const Rectangle &dock : GetDockRects(state, battle, assets, i))
        {
            if (IsHovered(dock))
            {
                return i;
            }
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

static bool IsOnSkill(const BattleScreenState &state, const Battle &battle, const Assets &assets, const PlannedCard &planned)
{
    return !GetSkillDocks(state, battle, assets, planned).empty();
}

static void DrawDocked(const Assets &assets, const PlannedCard &planned, Rectangle rect, int index, bool hot, bool badges)
{
    const Card &card = GetCard(planned.card);
    const Texture2D &picture = assets.cardPictures[static_cast<int>(planned.card.id)];
    float scale = rect.width / picture.width;
    DrawRectangleRec(Grow(rect, scale * 2.0f), inkColor);
    DrawRectangleRec(Grow(rect, scale), hot ? goldColor : GetKindColor(card.kind));
    DrawRectangleRec(rect, inkColor);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    DrawIcon(picture, center, scale, planned.locked ? lockedTint : WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d", index + 1), {rect.x + dockNumberX, rect.y + dockNumberY}, dockNumberSize, hot ? goldColor : textColor);
    if (!badges)
    {
        return;
    }
    int hits = std::min(dockDiceShown, CountHitDice(card));
    int blocks = std::min(dockDiceShown - hits, CountBlockDice(card));
    float x = center.x - (hits + blocks - 1) * dockDieStep / 2.0f;
    for (int i = 0; i < hits + blocks; i++)
    {
        DrawIcon(i < hits ? assets.dieHeroPips : assets.dieBlockPips, {x, rect.y + rect.height}, dockDieScale, WHITE);
        x += dockDieStep;
    }
}

static void DrawLink(Rectangle dock, float scale, Color color)
{
    float y = dock.y + dock.height / 2.0f;
    float x = dock.x + dock.width + scale * 2.0f;
    DrawRectangleRec({x, y - scale * 2.0f, linkLength * scale, scale * 4.0f}, inkColor);
    DrawRectangleRec({x, y - scale, linkLength * scale, scale * 2.0f}, color);
}

static bool IsOpenFor(const BattleScreenState &state, const Battle &battle, int enemy, int slot)
{
    if (state.selectedCard == -1)
    {
        return false;
    }
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    if (card.target == Target::AllEnemies)
    {
        return battle.CanPlayCard(state.selectedCard, -1) && battle.GetFreeSlot(enemy) == slot;
    }
    return battle.CanPlayCard(state.selectedCard, enemy, slot);
}

static bool IsAimedAt(const BattleScreenState &state, const Battle &battle, int enemy, int slot)
{
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    return card.target == Target::AllEnemies || (enemy == state.target && slot == state.targetSlot);
}

static void DrawEmptySlots(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    float scale = GetSkillScale(battle);
    for (int enemy = 0; enemy < static_cast<int>(battle.GetEnemies().size()); enemy++)
    {
        int count = battle.IsEnemyAlive(enemy) ? CountShownSkills(state, enemy) : 0;
        for (int slot = 0; slot < count; slot++)
        {
            if (battle.HasDuel(enemy, slot))
            {
                continue;
            }
            Rectangle rect = GetSkillDockRect(state, battle, assets, enemy, slot);
            bool open = IsOpenFor(state, battle, enemy, slot);
            Color edge = slotColor;
            if (open)
            {
                edge = IsAimedAt(state, battle, enemy, slot) ? goldColor : peachColor;
            }
            DrawRectangleRec(Grow(rect, scale * 2.0f), Fade(inkColor, slotShade));
            DrawRectangleLinesEx(Grow(rect, scale), scale, edge);
            DrawLink(rect, scale, edge);
        }
    }
}

void DrawPlan(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    const std::vector<PlannedCard> &plan = GetShownPlan(state, battle);
    if (state.finished)
    {
        return;
    }
    bool resolving = IsResolving(state);
    if (!resolving && !IsPlayingBack(state))
    {
        DrawEmptySlots(state, battle, assets);
    }
    int hovered = GetPlanUnderMouse(state, battle, assets);
    for (int i = resolving ? state.activePlan : 0; i < static_cast<int>(plan.size()); i++)
    {
        bool active = resolving && i == state.activePlan;
        bool onSkill = IsOnSkill(state, battle, assets, plan[i]);
        for (Rectangle rect : GetDockRects(state, battle, assets, i))
        {
            if (onSkill)
            {
                DrawLink(rect, GetSkillScale(battle), active || i == hovered ? goldColor : GetKindColor(GetCard(plan[i].card).kind));
            }
            rect.y -= active && !onSkill ? dockActiveLift : 0.0f;
            DrawDocked(assets, plan[i], rect, i, active || i == hovered, !onSkill);
        }
    }
}
