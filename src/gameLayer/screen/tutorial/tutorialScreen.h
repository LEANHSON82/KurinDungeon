#pragma once
#include <memory>
#include "assets/assets.h"
#include "combat/battle.h"
#include "screen/battle/battleScreen.h"
#include "screen/screenAction.h"

struct TutorialState
{
    PlayerState player;
    std::unique_ptr<Battle> battle;
    BattleScreenState view;
    int lesson = 0;
    int step = 0;
    int stepTurn = 1;
};

ScreenAction UpdateTutorialScreen(TutorialState &state, const Assets &assets, float deltaTime);
void DrawTutorialScreen(const TutorialState &state, const Assets &assets);
