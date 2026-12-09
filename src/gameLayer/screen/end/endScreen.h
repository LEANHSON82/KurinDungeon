#pragma once
#include "assets/assets.h"
#include "run/runState.h"
#include "screen/screenAction.h"

ScreenAction UpdateEndScreen();

void DrawEndScreen(const RunState &run, bool won, const Assets &assets);
