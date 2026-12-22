#include <algorithm>
#include "battleLayout.h"
#include "gameConfig.h"
#include "combat/battleEvent.h"
#include "screen/cardView.h"
#include "screen/ui/widget.h"

const float feetY = 590.0f;
const int heroPlaces = 3;
const float heroX[heroPlaces] = {740.0f, 590.0f, 450.0f};
const float heroFeetY[heroPlaces] = {600.0f, 540.0f, 640.0f};
const float enemyCenterX = 1440.0f;
const float enemyGap = 240.0f;
const float crowdCenterX = 1260.0f;
const float crowdGap = 200.0f;
const Rectangle heroArea{0.0f, hudTop, 400.0f, 300.0f};
const Rectangle handArea{416.0f, 800.0f, 1152.0f, 252.0f};
const Rectangle pileArea{1620.0f, 962.0f, 264.0f, 90.0f};
const Rectangle endTurnButton{1598.0f, 692.0f, 308.0f, 258.0f};
const float cardPitch = 184.0f;
const float handCurve = 24.0f;
const int fullHand = 8;
const int crowdedHand = 9;
const float fullScale = 5.0f / 6.0f;
const float crowdedScale = 4.0f / 6.0f;

int GetCardActor(const Battle &battle, const Card &card)
{
    return GetHeroActor(std::max(0, battle.GetCardHero(card)));
}

Vector2 GetActorFeet(int actor, int enemyCount)
{
    if (IsHero(actor))
    {
        int hero = GetHeroIndex(actor);
        return {heroX[hero % heroPlaces], heroFeetY[hero % heroPlaces]};
    }
    float offset = actor - (enemyCount - 1) / 2.0f;
    if (enemyCount > Battle::maxEnemies)
    {
        return {crowdCenterX + offset * crowdGap, feetY};
    }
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

Rectangle GetPileRect(int index)
{
    float width = pileArea.width / pileCount;
    return {pileArea.x + width * index, pileArea.y, width, pileArea.height};
}

float GetHandScale(int handCount)
{
    if (handCount >= crowdedHand)
    {
        return crowdedScale;
    }
    return handCount >= fullHand ? fullScale : 1.0f;
}

Rectangle GetCardRect(int index, int handCount)
{
    float scale = GetHandScale(handCount);
    float width = cardWidth * scale;
    float height = cardHeight * scale;
    float pitch = cardPitch * scale;
    if (handCount > 1)
    {
        pitch = std::min(pitch, (handArea.width - width) / (handCount - 1));
    }
    float total = (handCount - 1) * pitch + width;
    float left = handArea.x + (handArea.width - total) / 2.0f;
    float middle = (handCount - 1) / 2.0f;
    float side = (index - middle) / std::max(2.0f, middle);
    return {left + index * pitch, handArea.y + cardHeight - height + side * side * handCurve, width, height};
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
