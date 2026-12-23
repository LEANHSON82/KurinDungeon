#pragma once
#include "battleScreen.h"

const float clashRoll = 0.9f;
const float clashStrike = 1.5f;
const float clashHit = 1.85f;
const float clashLength = 2.5f;
const Vector2 clashPlate{960.0f, 390.0f};
const float clashPlateHalf = 174.0f;

bool IsClashing(const BattleScreenState &state);
float GetClashPush(const BattleScreenState &state, int actor);
void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets);
