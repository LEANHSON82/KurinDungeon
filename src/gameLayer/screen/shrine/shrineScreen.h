#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateShrineScreen(const RunState &run);

void DrawShrineScreen(const RunState &run, bool reacting, const Assets &assets);
