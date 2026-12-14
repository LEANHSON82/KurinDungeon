#include <algorithm>
#include "battleLayout.h"
#include "gameConfig.h"
#include "combat/battleEvent.h"
#include "screen/cardView.h"
#include "screen/ui/widget.h"

const float feetY = 590.0f;
const float playerX = 480.0f;
const float enemyCenterX = 1440.0f;
const float enemyGap = 240.0f;
const Rectangle heroArea{0.0f, hudTop, 770.0f, 300.0f};
const Rectangle handArea{776.0f, 800.0f, 808.0f, 252.0f};
const Rectangle pileArea{1620.0f, 962.0f, 264.0f, 90.0f};
const Rectangle endTurnButton{1612.0f, 692.0f, 280.0f, 250.0f};
const float cardPitch = 160.0f;
const float handCurve = 24.0f;

Vector2 GetActorFeet(int actor, int enemyCount)
{
    if (actor == playerActor)
    {
        return {playerX, feetY};
    }
    float offset = actor - (enemyCount - 1) / 2.0f;
    return {enemyCenterX + offset * enemyGap, feetY};
}

Rectangle GetActorRect(int actor, int enemyCount)
{
    Vector2 feet = GetActorFeet(actor, enemyCount);
    return {feet.x - 100.0f, feet.y - 340.0f, 200.0f, 360.0f};
}

Rectangle GetActorInfoRect(int actor, int enemyCount)
{
    Vector2 feet = GetActorFeet(actor, enemyCount);
    return {feet.x - 110.0f, feet.y - 420.0f, 220.0f, 600.0f};
}

Rectangle GetHeroWindow()
{
    return heroArea;
}

Rectangle GetHandArea()
{
    return handArea;
}

Rectangle GetPileArea()
{
    return pileArea;
}

Rectangle GetCardRect(int index, int handCount)
{
    float pitch = cardPitch;
    if (handCount > 1)
    {
        pitch = std::min(cardPitch, (handArea.width - cardWidth) / (handCount - 1));
    }
    float total = (handCount - 1) * pitch + cardWidth;
    float left = handArea.x + (handArea.width - total) / 2.0f;
    float middle = (handCount - 1) / 2.0f;
    float side = (index - middle) / std::max(2.0f, middle);
    return {left + index * pitch, handArea.y + side * side * handCurve, cardWidth, cardHeight};
}

Rectangle GetEndTurnButton()
{
    return endTurnButton;
}

Rectangle GetContinueButton()
{
    return CenteredRect(500.0f, 336.0f, buttonHeight);
}

int GetCardUnderMouse(int handCount)
{
    for (int i = handCount - 1; i >= 0; i--)
    {
        if (IsHovered(GetCardRect(i, handCount)))
        {
            return i;
        }
    }
    return -1;
}

int GetEnemyUnderMouse(const Battle &battle)
{
    int count = static_cast<int>(battle.GetEnemies().size());
    for (int i = 0; i < count; i++)
    {
        if (battle.IsEnemyAlive(i) && IsHovered(GetActorRect(i, battle.GetEnemySlots())))
        {
            return i;
        }
    }
    return -1;
}
