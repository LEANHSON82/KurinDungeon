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
const float dockAboveFeet = 274.0f;
const float heroDockAboveFeet = 250.0f;
const float dockEdge = 3.0f;
const float dockActiveLift = 18.0f;
const float dockNumberSize = 30.0f;
const float dockNumberX = 10.0f;
const float dockNumberY = 10.0f;
const float dockDieScale = 2.0f;
const float dockDieStep = 34.0f;
const int dockDiceShown = 2;
const float linkWidth = 4.0f;
const float linkShade = 0.85f;
const float linkEnd = 12.0f;
const Color lockedTint{150, 154, 170, 255};

bool NeedsEnemy(const Card &card)
{
    return card.target == Target::SingleEnemy || (card.target == Target::Self && CountBlockDice(card) > 0);
}

const std::vector<PlannedCard> &GetShownPlan(const BattleScreenState &state, const Battle &battle)
{
    return state.shownPlan.empty() ? battle.GetPlan() : state.shownPlan;
}

static bool IsResolving(const BattleScreenState &state)
{
    return !state.shownPlan.empty();
}

static int GetDockOwner(const Battle &battle, const PlannedCard &planned)
{
    bool valid = planned.target >= 0 && planned.target < static_cast<int>(battle.GetEnemies().size());
    return NeedsEnemy(GetCard(planned.card)) && valid ? planned.target : playerActor;
}

Rectangle GetDockRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    const std::vector<PlannedCard> &plan = GetShownPlan(state, battle);
    int owner = GetDockOwner(battle, plan[index]);
    int slot = 0;
    int count = 0;
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        if (GetDockOwner(battle, plan[i]) == owner)
        {
            slot += i < index ? 1 : 0;
            count++;
        }
    }
    float step = (count - 1) * dockStep > dockRoom ? dockRoom / (count - 1) : dockStep;
    const Texture2D &picture = assets.cardPictures[static_cast<int>(plan[index].card.id)];
    float width = picture.width * dockScale;
    float height = picture.height * dockScale;
    Vector2 feet = GetActorFeet(owner, battle.GetEnemySlots());
    float lift = GetActorSprites(battle, assets, owner).headLift;
    float x = feet.x + (slot - (count - 1) / 2.0f) * step;
    float y = feet.y - (owner == playerActor ? heroDockAboveFeet : dockAboveFeet) - lift;
    return {x - width / 2.0f, y - height / 2.0f, width, height};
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

static void DrawLink(Vector2 from, Vector2 to, Color color)
{
    DrawLineEx(from, to, linkWidth * 2.0f, Fade(inkColor, linkShade));
    DrawLineEx(from, to, linkWidth, color);
    DrawRectangleRec({to.x - linkEnd / 2.0f, to.y - linkEnd / 2.0f, linkEnd, linkEnd}, color);
}

static void DrawLinks(const BattleScreenState &state, const Battle &battle, const Assets &assets, int hovered)
{
    int enemyCount = static_cast<int>(battle.GetEnemies().size());
    std::vector<int> used(enemyCount, 0);
    const std::vector<PlannedCard> &plan = battle.GetPlan();
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        const Card &card = GetCard(plan[i].card);
        Rectangle dock = GetDockRect(state, battle, assets, i);
        Vector2 from{dock.x + dock.width / 2.0f, dock.y + dock.height};
        for (int enemy = 0; enemy < enemyCount; enemy++)
        {
            if (!battle.CanClash(enemy))
            {
                continue;
            }
            bool aimed = plan[i].target == enemy || card.target == Target::AllEnemies;
            int hits = aimed && card.kind == CardKind::Attack ? CountHitDice(card) * plan[i].repeats : 0;
            int blocks = plan[i].target == enemy ? CountBlockDice(card) * plan[i].repeats : 0;
            int free = battle.GetEnemies()[enemy].intent.hits - used[enemy];
            int dice = std::min(free, hits + blocks);
            for (int die = 0; die < dice; die++)
            {
                Color color = i == hovered ? goldColor : (die < hits ? redColor : tealColor);
                DrawLink(from, GetIntentDiePoint(state, battle, assets, enemy, used[enemy]), color);
                used[enemy]++;
            }
        }
    }
}

static void DrawDocked(const Assets &assets, const PlannedCard &planned, Rectangle rect, int index, bool hot)
{
    const Card &card = GetCard(planned.card);
    DrawRectangleRec(Grow(rect, dockEdge * 2.0f), inkColor);
    DrawRectangleRec(Grow(rect, dockEdge), hot ? goldColor : GetKindColor(card.kind));
    DrawRectangleRec(rect, inkColor);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    DrawIcon(assets.cardPictures[static_cast<int>(planned.card.id)], center, dockScale, planned.locked ? lockedTint : WHITE);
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
    if (plan.empty() || state.finished)
    {
        return;
    }
    bool resolving = IsResolving(state);
    int hovered = GetPlanUnderMouse(state, battle, assets);
    if (!resolving)
    {
        DrawLinks(state, battle, assets, hovered);
    }
    for (int i = resolving ? state.activePlan : 0; i < static_cast<int>(plan.size()); i++)
    {
        Rectangle rect = GetDockRect(state, battle, assets, i);
        bool active = resolving && i == state.activePlan;
        rect.y -= active ? dockActiveLift : 0.0f;
        DrawDocked(assets, plan[i], rect, i, active || i == hovered);
    }
}
