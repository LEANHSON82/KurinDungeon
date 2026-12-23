#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

bool IsTeamRequested();
void DrawTeamButton(const Assets &assets, int heroesStanding);

ScreenAction UpdateTeamScreen(int &page);
void DrawTeamScreen(const RunState &run, int page, const Assets &assets);

ScreenAction UpdateSkillPickScreen(const PlayerState &player, int &hero, int &skill);
void DrawSkillPickScreen(const PlayerState &player, const char *title, const Assets &assets);
