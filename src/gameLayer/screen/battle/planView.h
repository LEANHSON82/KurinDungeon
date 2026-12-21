#pragma once
#include <vector>
#include "battleScreen.h"

bool NeedsEnemy(const Card &card);
const std::vector<PlannedCard> &GetShownPlan(const BattleScreenState &state, const Battle &battle);
Rectangle GetDockRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index);
int GetPlanUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawPlan(const BattleScreenState &state, const Battle &battle, const Assets &assets);
