#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateRewardScreen(const RunState &run, int &selected);

void DrawRewardScreen(const RunState &run, int selected, const Scene &scene, const Assets &assets);
