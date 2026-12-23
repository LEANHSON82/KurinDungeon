#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

bool IsDeckRequested();
void DrawDeckButton(const Assets &assets);

ScreenAction UpdateDeckScreen(int &page, const RunState &run);
void DrawDeckScreen(const RunState &run, int page, const Assets &assets);

ScreenAction UpdateSkillPickScreen(const PlayerState &player, int &hero, int &skill);
void DrawSkillPickScreen(const PlayerState &player, const char *title, const Assets &assets);
