#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

struct TeamScreenState
{
    bool reading = false;
    int hero = 0;
};

bool IsTeamRequested();
void DrawTeamButton(const Assets &assets, int heroesStanding);
ScreenAction UpdateTeamScreen(TeamScreenState &state);
void DrawTeamScreen(const TeamScreenState &state, const RunState &run, const Assets &assets);
