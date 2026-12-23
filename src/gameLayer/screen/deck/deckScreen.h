#pragma once
#include "assets/assets.h"
#include "run/player.h"
#include "screen/screenAction.h"

bool IsTeamRequested();
void DrawTeamButton(const Assets &assets, int skillsKnown);

ScreenAction UpdateTeamScreen();
void DrawTeamScreen(const PlayerState &player, const Assets &assets);

ScreenAction UpdateSkillPickScreen(const PlayerState &player, int &hero, int &skill);
void DrawSkillPickScreen(const PlayerState &player, const char *title, const Assets &assets);
