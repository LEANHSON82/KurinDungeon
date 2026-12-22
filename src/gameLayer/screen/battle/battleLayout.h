#pragma once
#include <raylib.h>
#include "combat/battle.h"
#include "screen/stage.h"

const int pileCount = 3;

int GetCardActor(const Battle &battle, const Card &card);
Vector2 GetActorFeet(int actor, int enemyCount);
Rectangle GetActorRect(int actor, int enemyCount);
Rectangle GetActorInfoRect(int actor, int enemyCount);

Rectangle GetHeroWindow();
Rectangle GetHandArea();
Rectangle GetPileArea();
Rectangle GetPileRect(int index);
float GetHandScale(int handCount);
Rectangle GetCardRect(int index, int handCount);

Rectangle GetEndTurnButton();
Rectangle GetContinueButton();

int GetCardUnderMouse(int handCount);
int GetEnemyUnderMouse(const Battle &battle);
