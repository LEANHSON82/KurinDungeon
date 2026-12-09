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
const float windowTop = 796.0f;
const float windowHeight = 268.0f;
const float windowMargin = 20.0f;
const float windowGap = 16.0f;
const float heroWindowWidth = 540.0f;
const float skillWindowWidth = 880.0f;
const float skillPadding = 20.0f;
const float cardWidth = 160.0f;
const float cardPitch = 170.0f;
const float endTurnInset = 34.0f;
const float endTurnTop = 24.0f;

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
    return {feet.x - 100.0f, feet.y - 200.0f, 200.0f, 220.0f};
}

Rectangle GetActorInfoRect(int actor, int enemyCount)
{
    Vector2 feet = GetActorFeet(actor, enemyCount);
    return {feet.x - 110.0f, feet.y - 270.0f, 220.0f, 450.0f};
}

Rectangle GetHeroWindow()
{
    return {windowMargin, windowTop, heroWindowWidth, windowHeight};
}

Rectangle GetSkillWindow()
{
    Rectangle hero = GetHeroWindow();
    return {hero.x + hero.width + windowGap, windowTop, skillWindowWidth, windowHeight};
}

Rectangle GetTurnWindow()
{
    Rectangle skills = GetSkillWindow();
    float left = skills.x + skills.width + windowGap;
    return {left, windowTop, screenWidth - windowMargin - left, windowHeight};
}

Rectangle GetCardRect(int index, int handCount)
{
    Rectangle window = GetSkillWindow();
    float room = window.width - skillPadding * 2;
    float pitch = cardPitch;
    if (handCount > 1)
    {
        pitch = std::min(cardPitch, (room - cardWidth) / (handCount - 1));
    }
    float total = (handCount - 1) * pitch + cardWidth;
    float left = window.x + (window.width - total) / 2.0f;
    return {left + index * pitch, window.y + skillPadding, cardWidth, window.height - skillPadding * 2};
}

Rectangle GetEndTurnButton()
{
    Rectangle window = GetTurnWindow();
    return {window.x + endTurnInset, window.y + endTurnTop, window.width - endTurnInset * 2, buttonHeight};
}

Rectangle GetContinueButton()
{
    return CenteredRect(500.0f, 336.0f, buttonHeight);
}

int GetCardUnderMouse(const Battle &battle)
{
    int count = static_cast<int>(battle.GetDeck().GetHand().size());
    for (int i = count - 1; i >= 0; i--)
    {
        if (IsHovered(GetCardRect(i, count)))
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
