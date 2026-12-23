#pragma once
#include <vector>
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateRewardScreen(const std::vector<SkillOffer> &choices, int &chosenIndex);

void DrawRewardScreen(const RunState &run, const Scene &scene, const Assets &assets);
