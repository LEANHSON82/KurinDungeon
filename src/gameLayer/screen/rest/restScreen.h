#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"
#include "screen/ui/healthBar.h"

ScreenAction UpdateRestScreen();

void DrawRestScreen(const RunState &run, const HealthBar &bar, bool reacting, const Assets &assets);
