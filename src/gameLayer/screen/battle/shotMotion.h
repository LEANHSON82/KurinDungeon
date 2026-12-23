#pragma once
#include "battleScreen.h"

const float flightTime = 0.3f;
const float shotsMeet = 0.5f;

ShotId GetActorShot(const BattleScreenState &state, const Battle &battle, int actor);
bool IsShotEvent(const BattleScreenState &state, const Battle &battle, const BattleEvent &event);
float GetShotHitTime(const Shot &shot);

void LaunchClashShot(BattleScreenState &state, const Battle &battle, int shooter, int target, float reach);
void LaunchShots(BattleScreenState &state, const Battle &battle);
void UpdateShots(BattleScreenState &state, const Assets &assets, float deltaTime);
void DrawShots(const BattleScreenState &state, const Battle &battle, const Assets &assets);
