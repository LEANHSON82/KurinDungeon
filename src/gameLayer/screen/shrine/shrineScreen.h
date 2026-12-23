#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateShrineScreen(const RunState &run, int &selected);

void DrawShrineScreen(const RunState &run, int selected, bool reacting, const Assets &assets);
