#pragma once
#include <vector>
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

struct LineupScreenState
{
    std::vector<CharacterId> team;
};

void OpenLineup(LineupScreenState &state, const RunState &run);
ScreenAction UpdateLineupScreen(LineupScreenState &state, const RunState &run);
void DrawLineupScreen(const LineupScreenState &state, const RunState &run, const Assets &assets);
