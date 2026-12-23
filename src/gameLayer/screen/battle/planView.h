#pragma once
#include <vector>
#include "battleScreen.h"

bool NeedsSkill(const Battle &battle, const Card &card);
bool CanPlaySomewhere(const Battle &battle, int handIndex);
const std::vector<PlannedCard> &GetShownPlan(const BattleScreenState &state, const Battle &battle);
Rectangle GetDockRect(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index);
int GetPlanUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets);
void DrawPlan(const BattleScreenState &state, const Battle &battle, const Assets &assets);
int GetHeroSlotUnderMouse(const BattleScreenState &state, const Battle &battle, const Assets &assets);
int GetHeroUnderMouse(const Battle &battle);
int GetChosenHeroSlot(const BattleScreenState &state, const Battle &battle, int enemy, int slot);
