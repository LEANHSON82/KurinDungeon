#pragma once
#include "assets/assets.h"
#include "screen/screenAction.h"

ScreenAction UpdateMenuScreen(bool hasSave);

void DrawMenuBackdrop(const Assets &assets);

void DrawMenuScreen(bool hasSave, bool saveBroken, const Assets &assets);
