#pragma once
#include "battleScreen.h"

bool IsChoosingSpecial(const BattleScreenState &state);
int GetSpecialUnderMouse();
void DrawSpecials(const BattleScreenState &state, const Battle &battle, const Assets &assets);
