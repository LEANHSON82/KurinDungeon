#pragma once
#include "assets/assets.h"
#include "screen/screenAction.h"

ScreenAction UpdateHelpScreen(int &page);

void DrawHelpScreen(int page, const Assets &assets);
