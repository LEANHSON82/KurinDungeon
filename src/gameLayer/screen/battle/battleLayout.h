#pragma once
#include <raylib.h>
#include "combat/battle.h"
#include "screen/stage.h"

Vector2 GetActorFeet(int actor, int enemyCount);
Rectangle GetActorRect(int actor, int enemyCount);
Rectangle GetActorInfoRect(int actor, int enemyCount);

Rectangle GetHeroWindow();
Rectangle GetSkillWindow();
Rectangle GetTurnWindow();
Rectangle GetCardRect(int index, int handCount);

Rectangle GetEndTurnButton();
Rectangle GetContinueButton();

int GetCardUnderMouse(const Battle &battle);
int GetEnemyUnderMouse(const Battle &battle);
