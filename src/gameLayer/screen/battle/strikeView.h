#pragma once
#include "battleScreen.h"

void AddImpact(BattleScreenState &state, const BattleEvent &event);
void UpdateImpacts(BattleScreenState &state, float deltaTime);
void DrawImpacts(const BattleScreenState &state, const Battle &battle, const Assets &assets);
