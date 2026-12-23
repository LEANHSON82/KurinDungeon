#pragma once
#include "assets/assets.h"
#include "events/event.h"
#include "run/runState.h"
#include "screen/screenAction.h"

struct EventScreenState
{
    int chosen = -1;
    bool gotRelic = false;
    bool gotSkill = false;
    DeckCard skill;
    bool lucky = true;
};

ScreenAction UpdateEventScreen(const EventScreenState &state, const RunState &run, int &chosenIndex);

void DrawEventScreen(const EventScreenState &state, const RunState &run, const Assets &assets);
