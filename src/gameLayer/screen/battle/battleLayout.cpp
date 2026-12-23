#include "battleLayout.h"
#include <algorithm>
#include "combat/battleEvent.h"
#include "gameConfig.h"
#include "screen/ui/widget.h"

const int fewActors = 3;
const float fewHeroX[fewActors] = {720.0f, 500.0f, 280.0f};
const float fewHeroY[fewActors] = {600.0f, 540.0f, 620.0f};
const float heroFront = 760.0f;
const float enemyFront = 1200.0f;
const float crowdGap = 145.0f;
const float lowRow = 605.0f;
const float highRow = 470.0f;
const float fewEnemyCenter = 1440.0f;
const float fewEnemyGap = 240.0f;
const float fewEnemyY = 600.0f;
const int fewPlaces[fewActors] = {1, 0, 2};
const int crowdPlaces[Battle::maxEnemies] = {2, 0, 4, 1, 3};
const float actorHalf = 68.0f;
const float actorTop = 170.0f;
const float actorBottom = 90.0f;

const float panelsLeft = 12.0f;
const float panelsRight = 1592.0f;
const float panelTop = 782.0f;
const float widestPanel = 380.0f;
const float tileInset = 16.0f;
const float tileWidth = 72.0f;
const float tileHeight = 84.0f;
const float upperTileTop = 792.0f;
const float lowerTileTop = 886.0f;
const float portraitTop = 982.0f;
const float portraitWidth = 88.0f;
const float portraitHeight = 88.0f;
const float rowGrow = 4.0f;
const Rectangle endTurnButton{1602.0f, 690.0f, 304.0f, 262.0f};
const Rectangle autoButton{1602.0f, 974.0f, 304.0f, buttonHeight};

Vector2 GetHeroFeet(int hero, int heroCount)
{
    if (heroCount <= fewActors)
    {
        return {fewHeroX[hero % fewActors], fewHeroY[hero % fewActors]};
    }
    return {heroFront - hero * crowdGap, hero % 2 == 0 ? lowRow : highRow};
}

Vector2 GetEnemyFeet(int enemy, int enemySlots)
{
    if (enemySlots <= 1)
    {
        return {fewEnemyCenter, fewEnemyY};
    }
    if (enemySlots == 2)
    {
        return {fewEnemyCenter + (enemy - 0.5f) * fewEnemyGap, fewEnemyY};
    }
    if (enemySlots == fewActors)
    {
        return {fewEnemyCenter + (fewPlaces[enemy % fewActors] - 1) * fewEnemyGap, fewEnemyY};
    }
    int place = crowdPlaces[enemy % Battle::maxEnemies];
    return {enemyFront + place * crowdGap, place % 2 == 0 ? lowRow : highRow};
}

Vector2 GetActorFeet(const Battle &battle, int actor)
{
    if (IsHero(actor))
    {
        return GetHeroFeet(GetHeroIndex(actor), battle.GetHeroCount());
    }
    return GetEnemyFeet(actor, battle.GetEnemySlots());
}

Rectangle GetActorRect(const Battle &battle, int actor)
{
    Vector2 feet = GetActorFeet(battle, actor);
    return {feet.x - actorHalf, feet.y - actorTop, actorHalf * 2.0f, actorTop + actorBottom};
}

Rectangle GetHeroPanel(int hero, int heroCount)
{
    float room = panelsRight - panelsLeft;
    float width = std::min(widestPanel, room / std::max(1, heroCount));
    float left = panelsLeft + (room - width * heroCount) / 2.0f;
    return {left + hero * width, panelTop, width, screenHeight - panelTop};
}

Rectangle GetUpperTile(int hero, int heroCount)
{
    return {GetHeroPanel(hero, heroCount).x + tileInset, upperTileTop, tileWidth, tileHeight};
}

Rectangle GetLowerTile(int hero, int heroCount)
{
    return {GetHeroPanel(hero, heroCount).x + tileInset, lowerTileTop, tileWidth, tileHeight};
}

Rectangle GetPortraitTile(int hero, int heroCount)
{
    return {GetHeroPanel(hero, heroCount).x + tileInset, portraitTop, portraitWidth, portraitHeight};
}

int GetLowerChoice(const Battle &battle, int hero)
{
    return battle.GetPlan(hero).choice == guardChoice ? guardChoice : 0;
}

static bool IsRowHovered(Rectangle tile, int hero, int heroCount)
{
    Rectangle panel = GetHeroPanel(hero, heroCount);
    return IsHovered({panel.x + rowGrow, tile.y - rowGrow, panel.width - rowGrow * 2.0f, tile.height + rowGrow * 2.0f});
}

Rectangle GetEndTurnButton()
{
    return endTurnButton;
}

Rectangle GetAutoButton()
{
    return autoButton;
}

Rectangle GetContinueButton()
{
    return CenteredRect(500.0f, 336.0f, buttonHeight);
}

bool GetChoiceUnderMouse(const Battle &battle, int &hero, int &choice, Rectangle &tile)
{
    int count = battle.GetHeroCount();
    for (int i = 0; i < count; i++)
    {
        const Rectangle tiles[] = {GetUpperTile(i, count), GetLowerTile(i, count), GetPortraitTile(i, count)};
        const int choices[] = {1, GetLowerChoice(battle, i), guardChoice};
        for (int row = 0; row < choiceCount; row++)
        {
            if (battle.IsHeroAlive(i) && IsRowHovered(tiles[row], i, count))
            {
                hero = i;
                choice = choices[row];
                tile = tiles[row];
                return true;
            }
        }
    }
    return false;
}

int GetEnemyUnderMouse(const Battle &battle)
{
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        if (battle.IsEnemyAlive(i) && IsHovered(GetActorRect(battle, i)))
        {
            return i;
        }
    }
    return -1;
}

int GetHeroUnderMouse(const Battle &battle)
{
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        if (battle.IsHeroAlive(i) && IsHovered(GetActorRect(battle, GetHeroActor(i))))
        {
            return i;
        }
    }
    return -1;
}
