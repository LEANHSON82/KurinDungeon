#pragma once
#include "battleScreen.h"

const float clashRoll = 0.9f;
const float clashStrike = 1.5f;
const float clashHit = 1.85f;
const float clashLength = 2.5f;

bool IsClashing(const BattleScreenState &state);
float GetClashShift(const BattleScreenState &state, const Battle &battle, int actor);
void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawCardDice(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Card &card, Rectangle rect, Color tint);
void DrawGuardDice(const Battle &battle, const Assets &assets, Vector2 left);
void DrawClashForecast(const BattleScreenState &state, const Battle &battle, const Assets &assets);
