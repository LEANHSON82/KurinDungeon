#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateTreasureScreen();

void DrawTreasureScreen(const RunState &run, const Assets &assets);
