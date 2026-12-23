#pragma once
#include "battleScreen.h"

const float clashRoll = 0.9f;
const float clashStrike = 1.5f;
const float clashHit = 1.85f;
const float clashLength = 2.5f;

bool IsClashing(const BattleScreenState &state);
Vector2 GetClashShift(const BattleScreenState &state, const Battle &battle, int actor);
void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawForecast(const BattleScreenState &state, const Battle &battle, const Assets &assets);
