#pragma once
#include "battleScreen.h"

ShotId GetActorShot(const BattleScreenState &state, const Battle &battle, int actor);
bool IsShotEvent(const BattleScreenState &state, const Battle &battle, const BattleEvent &event);
float GetShotHitTime(const Shot &shot);

void LaunchShots(BattleScreenState &state, const Battle &battle);
void UpdateShots(BattleScreenState &state, const Assets &assets, float deltaTime);
void DrawShots(const BattleScreenState &state, const Battle &battle, const Assets &assets);
