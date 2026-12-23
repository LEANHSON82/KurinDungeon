#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

struct ShopScreenState
{
    float thanksTime = 0.0f;
    bool healing = false;
};

ScreenAction UpdateShopScreen(ShopScreenState &state, const RunState &run, int &chosenItem, float deltaTime);

void DrawShopScreen(const ShopScreenState &state, const RunState &run, const Assets &assets);
