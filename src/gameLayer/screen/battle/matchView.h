#pragma once
#include "battleScreen.h"

Focus GetFocus(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawMatch(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus);
