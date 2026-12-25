#pragma once
#include <vector>
#include <raylib.h>
#include "assets/assets.h"
#include "run/runState.h"

void DrawTeamGroup(const Assets &assets, const RunState &run, Vector2 feet);
void DrawTeamLine(const Assets &assets, const std::vector<HeroState> &heroes, Vector2 middleFeet, float gap);
void DrawTeamCount(const Assets &assets, const RunState &run, Vector2 leftCenter);
