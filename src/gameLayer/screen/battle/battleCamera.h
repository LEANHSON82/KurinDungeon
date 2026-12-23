#pragma once
#include "battleScreen.h"

Camera2D GetBattleCamera(const BattleScreenState &state);
float GetCameraTop(const BattleScreenState &state);
bool IsCameraAway(const BattleScreenState &state);
void UpdateCamera(BattleScreenState &state, const Battle &battle, float deltaTime);
