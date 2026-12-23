#pragma once
#include <string>
#include "battleScreen.h"
#include "matchView.h"

std::string DescribeChoice(const Battle &battle, int hero, DeckCard id, int target);
void DrawEnergyCells(Vector2 left, int energy, int kept);
void DrawEnergy(const BattleScreenState &state, const Assets &assets);
void DrawDraggedSkill(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus);
void DrawDashboard(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus);
