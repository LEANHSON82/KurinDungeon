#pragma once
#include "assets/assets.h"
#include "screen/screenAction.h"

ScreenAction UpdateMenuScreen(bool hasSave);

void DrawMenuBackdrop(const Assets &assets);

void DrawMenuScreen(bool hasSave, const Assets &assets);
