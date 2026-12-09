#pragma once
#include "assets/assets.h"
#include "screen/screenAction.h"

bool IsPauseRequested();
ScreenAction UpdatePauseMenu();

void DrawPauseButton(const Assets &assets);
void DrawPauseMenu(const Assets &assets);
