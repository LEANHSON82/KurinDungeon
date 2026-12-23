#pragma once
#include "battleScreen.h"

void DrawAreaGround(const BattleScreenState &state, const Assets &assets);
void DrawAreaShow(const BattleScreenState &state, const Assets &assets);
bool IsTurnedInArea(const BattleScreenState &state, int actor);
