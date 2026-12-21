#pragma once
#include "battleScreen.h"

const float clashImpact = 0.4f;
const float clashLength = 1.0f;
const float guardLength = 0.9f;
const float guardImpact = 0.3f;

bool IsClashing(const BattleScreenState &state);
float GetClashShift(const BattleScreenState &state, const Battle &battle, int actor);
void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawCardDice(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Card &card, Rectangle rect, Color tint);
void DrawGuard(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawGuardDice(const Battle &battle, const Assets &assets, Vector2 left);
void DrawClashForecast(const BattleScreenState &state, const Battle &battle, const Assets &assets);
