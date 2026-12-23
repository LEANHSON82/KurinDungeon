#pragma once
#include "battleScreen.h"

bool IsAiming(const BattleScreenState &state, const Battle &battle);
int GetShownChoice(const BattleScreenState &state, const Battle &battle, int hero, int tile);
Focus GetFocus(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawMatch(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus);
