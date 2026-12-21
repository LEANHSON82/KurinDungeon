#pragma once
#include "battleScreen.h"

const float clashImpact = 0.75f;
const float clashLength = 1.8f;
const float guardLength = 1.5f;
const float guardImpact = 0.6f;

bool IsClashing(const BattleScreenState &state);
float GetClashShift(const BattleScreenState &state, const Battle &battle, int actor);
void DrawClash(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawCardDice(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Card &card, Rectangle rect, Color tint);
void DrawGuard(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawGuardDice(const Battle &battle, const Assets &assets, Vector2 left);
void DrawClashForecast(const BattleScreenState &state, const Battle &battle, const Assets &assets);
