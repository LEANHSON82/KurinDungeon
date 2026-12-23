#pragma once
#include "battleScreen.h"

Vector2 GetHeroTilePoint(const Battle &battle, int hero);
int GetPlanUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawSpeedDie(const Assets &assets, Rectangle tile, int speed, bool hero);
void DrawArcs(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawPlan(const BattleScreenState &state, const Battle &battle, const Assets &assets);
