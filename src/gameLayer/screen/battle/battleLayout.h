#pragma once
#include <raylib.h>
#include "combat/battle.h"
#include "screen/stage.h"

const int specialTile = offerSize - 1;

Vector2 GetHeroFeet(int hero, int heroCount);
Vector2 GetEnemyFeet(int enemy, int enemySlots);
Vector2 GetActorFeet(const Battle &battle, int actor);
Rectangle GetActorRect(const Battle &battle, int actor);

Rectangle GetHeroPanel(int hero, int heroCount);
Rectangle GetHeroFace(int hero, int heroCount);
Rectangle GetChoiceTile(int hero, int tile, int heroCount);
int GetTileChoice(const Battle &battle, int hero, int tile);

Rectangle GetEnergyBox();
Rectangle GetEndTurnButton();
Rectangle GetAutoButton(int heroCount);
Rectangle GetContinueButton();

bool GetChoiceUnderMouse(const Battle &battle, int &hero, int &tile);
int GetEnemyUnderMouse(const Battle &battle);
int GetFaceUnderMouse(const Battle &battle);
int GetHeroUnderMouse(const Battle &battle);
