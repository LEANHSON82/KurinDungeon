#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

struct DeckScreenState
{
    int page = 0;
    int hero = -1;
    int skill = -1;
};

bool IsDeckRequested();
void DrawDeckButton(const Assets &assets);

ScreenAction UpdateDeckScreen(DeckScreenState &state, const RunState &run);
void DrawDeckScreen(const RunState &run, const DeckScreenState &state, const Assets &assets);

ScreenAction UpdateSkillPickScreen(const PlayerState &player, int &hero, int &skill);
void DrawSkillPickScreen(const PlayerState &player, const char *title, const Assets &assets);
