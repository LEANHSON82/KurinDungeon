#pragma once
#include <vector>
#include "assets/assets.h"
#include "events/event.h"
#include "run/runRules.h"
#include "screen/screenAction.h"

const float rollLength = 1.1f;

struct EventScreenState
{
    int chosen = -1;
    int picking = -1;
    int choice = 0;
    int hero = -1;
    float rollTime = 0.0f;
    bool gotRelic = false;
    bool gaveRelic = false;
    RelicId givenRelic = RelicId::OakShield;
    int goldChange = 0;
    std::vector<DeckCard> skills;
    EventResult result;
};

ScreenAction UpdateEventScreen(EventScreenState &state, const RunState &run, int &chosenIndex, int &hero, float deltaTime);

void DrawEventScreen(const EventScreenState &state, const RunState &run, const Assets &assets);
