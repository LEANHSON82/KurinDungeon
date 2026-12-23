#pragma once
#include <string>
#include "battleScreen.h"

std::string DescribeIntent(const Battle &battle, int index, int slot);
bool IsReadingInfo(const BattleScreenState &state);
void DrawActorInfoPanel(const BattleScreenState &state, const Battle &battle, const Assets &assets);
