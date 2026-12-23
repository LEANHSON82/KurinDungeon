#include "battleLayout.h"
#include "combat/battleEvent.h"
#include "gameConfig.h"
#include "screen/ui/widget.h"

const int fewActors = 3;
const float fewHeroX[fewActors] = {700.0f, 460.0f, 220.0f};
const float fewHeroY[fewActors] = {672.0f, 612.0f, 682.0f};
const float heroFront = 716.0f;
const float enemyFront = 1236.0f;
const float enemyGap = 144.0f;
const float crowdGap = 144.0f;
const float lowRow = 672.0f;
const float highRow = 552.0f;
const float fewEnemyCenter = 1500.0f;
const float fewEnemyGap = 260.0f;
const float fewEnemyY = 672.0f;
const int fewPlaces[fewActors] = {1, 0, 2};
const int crowdPlaces[Battle::maxEnemies] = {2, 0, 4, 1, 3};
const float actorHalf = 68.0f;
const float actorTop = 145.0f;
const float actorBottom = 90.0f;
const float heroTop = 232.0f;

const float panelWidth = 132.0f;
const float panelTop = 768.0f;
const float tileSize = 114.0f;
const float tileTop = 766.0f;
const float tileGap = 6.0f;
const float faceTop = 1010.0f;
const float faceHeight = 64.0f;
const Rectangle energyBox{12.0f, 984.0f, 504.0f, 84.0f};
const Rectangle endTurnButton{1602.0f, 984.0f, 304.0f, buttonHeight};
const float autoGap = 18.0f;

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
    return {enemyFront + place * enemyGap, place % 2 == 0 ? lowRow : highRow};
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
    float top = IsHero(actor) ? heroTop : actorTop;
    return {feet.x - actorHalf, feet.y - top, actorHalf * 2.0f, top + actorBottom};
}

Rectangle GetHeroPanel(int hero, int heroCount)
{
    float left = (screenWidth - panelWidth * heroCount) / 2.0f;
    return {left + hero * panelWidth, panelTop, panelWidth, screenHeight - panelTop};
}

Rectangle GetHeroFace(int hero, int heroCount)
{
    Rectangle panel = GetHeroPanel(hero, heroCount);
    return {panel.x + (panel.width - tileSize) / 2.0f, faceTop, tileSize, faceHeight};
}

Rectangle GetChoiceTile(int hero, int tile, int heroCount)
{
    Rectangle panel = GetHeroPanel(hero, heroCount);
    return {panel.x + (panel.width - tileSize) / 2.0f, tileTop + tile * (tileSize + tileGap), tileSize, tileSize};
}

int GetTileChoice(const Battle &battle, int hero, int tile)
{
    if (tile == specialTile && battle.GetPlan(hero).choice >= firstSpecial)
    {
        return battle.GetPlan(hero).choice;
    }
    bool guarding = battle.GetPlan(hero).choice == guardChoice && battle.GetGuardSlot(hero) == tile;
    return guarding ? guardChoice : tile;
}

Rectangle GetEnergyBox()
{
    return energyBox;
}

Rectangle GetEndTurnButton()
{
    return endTurnButton;
}

Rectangle GetAutoButton(int heroCount)
{
    float right = (screenWidth + panelWidth * heroCount) / 2.0f;
    return {right + autoGap, tileTop, tileSize, tileSize};
}

Rectangle GetContinueButton()
{
    return CenteredRect(500.0f, 336.0f, buttonHeight);
}

bool GetChoiceUnderMouse(const Battle &battle, int &hero, int &tile)
{
    int count = battle.GetHeroCount();
    for (int i = 0; i < count; i++)
    {
        for (int j = 0; j < offerSize; j++)
        {
            if (battle.HasChoice(i, GetTileChoice(battle, i, j)) && battle.IsHeroAlive(i) && IsHovered(GetChoiceTile(i, j, count)))
            {
                hero = i;
                tile = j;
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

int GetFaceUnderMouse(const Battle &battle)
{
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        if (battle.IsHeroAlive(i) && IsHovered(GetHeroFace(i, battle.GetHeroCount())))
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
    return GetFaceUnderMouse(battle);
}
