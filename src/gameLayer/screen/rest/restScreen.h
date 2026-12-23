#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateRestScreen(const RunState &run, int &selected);

void DrawRestScreen(const RunState &run, int selected, bool reacting, const Assets &assets);
