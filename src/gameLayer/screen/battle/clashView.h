#pragma once
#include "battleScreen.h"

const float clashRoll = 0.45f;
const float clashDash = 0.4f;
const float clashMeet = 0.65f;
const float clashStrike = 0.65f;
const float clashHit = 0.95f;
const float clashLength = 1.3f;

bool IsClashing(const BattleScreenState &state);
void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets);
