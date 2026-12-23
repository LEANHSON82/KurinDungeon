#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateThemeScreen(const RunState &run, int &chosen);
void DrawThemeScreen(const RunState &run, const Assets &assets);
