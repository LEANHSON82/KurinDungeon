#pragma once
#include <raylib.h>
#include "combat/battle.h"
#include "screen/stage.h"

Vector2 GetHeroFeet(int hero, int heroCount);
Vector2 GetEnemyFeet(int enemy, int enemySlots);
Vector2 GetActorFeet(const Battle &battle, int actor);
Rectangle GetActorRect(const Battle &battle, int actor);

Rectangle GetHeroPanel(int hero, int heroCount);
Rectangle GetUpperTile(int hero, int heroCount);
Rectangle GetLowerTile(int hero, int heroCount);
Rectangle GetPortraitTile(int hero, int heroCount);
int GetLowerChoice(const Battle &battle, int hero);

Rectangle GetEndTurnButton();
Rectangle GetAutoButton();
Rectangle GetContinueButton();

bool GetChoiceUnderMouse(const Battle &battle, int &hero, int &choice, Rectangle &tile);
int GetEnemyUnderMouse(const Battle &battle);
int GetHeroUnderMouse(const Battle &battle);
