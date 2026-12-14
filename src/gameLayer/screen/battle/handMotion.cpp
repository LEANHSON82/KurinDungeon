#include "handMotion.h"
#include <algorithm>
#include "battleLayout.h"
#include "battlePlayback.h"

const float cardSpeed = 14.0f;
const float drawDelay = 0.07f;
const float hoverLift = 12.0f;
const float selectLift = 24.0f;
const float throwDuration = 0.28f;

static Vector2 GetPilePoint()
{
    Rectangle window = GetTurnWindow();
    return {window.x + window.width / 4.0f, window.y + 10.0f};
}

static Vector2 GetCardGoal(const BattleScreenState &state, int index, int hovered)
{
    Rectangle rect = GetCardRect(index, static_cast<int>(state.hand.size()));
    float lift = 0.0f;
    if (index == state.selectedCard)
    {
        lift = selectLift;
    }
    else if (index == hovered)
    {
        lift = hoverLift;
    }
    return {rect.x, rect.y - lift};
}

static void MatchHandSize(BattleScreenState &state, const Battle &battle)
{
    std::size_t count = battle.GetDeck().GetHand().size();
    if (state.hand.size() > count)
    {
        state.hand.resize(count);
    }
    if (IsPlayingBack(state))
    {
        return;
    }

    float delay = 0.0f;
    while (state.hand.size() < count)
    {
        state.hand.push_back({GetPilePoint(), delay});
        delay += drawDelay;
    }
}

static void MoveFlyingCards(BattleScreenState &state, float deltaTime)
{
    for (FlyingCard &flying : state.flying)
    {
        flying.time += deltaTime;
    }
    while (!state.flying.empty() && state.flying.front().time >= throwDuration)
    {
        state.flying.erase(state.flying.begin());
    }
}

void UpdateHand(BattleScreenState &state, const Battle &battle, float deltaTime)
{
    MatchHandSize(state, battle);
    MoveFlyingCards(state, deltaTime);
    state.refuseTime = std::max(0.0f, state.refuseTime - deltaTime);
    state.tiredTime = std::max(0.0f, state.tiredTime - deltaTime);

    int hovered = GetCardUnderMouse(static_cast<int>(state.hand.size()));
    float step = std::min(1.0f, cardSpeed * deltaTime);
    for (int i = 0; i < static_cast<int>(state.hand.size()); i++)
    {
        HandCard &card = state.hand[i];
        if (card.delay > 0.0f)
        {
            card.delay -= deltaTime;
            continue;
        }
        Vector2 goal = GetCardGoal(state, i, hovered);
        card.position.x += (goal.x - card.position.x) * step;
        card.position.y += (goal.y - card.position.y) * step;
    }
}

void ThrowCard(BattleScreenState &state, DeckCard card, int handIndex, Vector2 goal)
{
    if (handIndex < 0 || handIndex >= static_cast<int>(state.hand.size()))
    {
        return;
    }
    state.flying.push_back({card, state.hand[handIndex].position, goal, 0.0f});
    state.hand.erase(state.hand.begin() + handIndex);
}

void ThrowWholeHand(BattleScreenState &state, const Battle &battle)
{
    const std::vector<DeckCard> &cards = battle.GetDeck().GetHand();
    for (int i = static_cast<int>(state.hand.size()) - 1; i >= 0; i--)
    {
        ThrowCard(state, cards[i], i, GetPilePoint());
    }
}

float GetThrowProgress(const FlyingCard &flying)
{
    return std::min(1.0f, flying.time / throwDuration);
}
