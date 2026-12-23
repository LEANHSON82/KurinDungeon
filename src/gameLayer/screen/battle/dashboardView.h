#pragma once
#include <string>
#include "battleScreen.h"

std::string DescribeChoice(const Battle &battle, int hero, DeckCard id, int target);
void DrawDashboard(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawChoiceTooltip(const BattleScreenState &state, const Battle &battle, const Assets &assets);
