#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateRecruitScreen(const RunState &run, int &chosen);
void DrawRecruitScreen(const RunState &run, const Assets &assets);
