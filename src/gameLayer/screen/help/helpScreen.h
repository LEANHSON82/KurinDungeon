#pragma once
#include "assets/assets.h"
#include "screen/screenAction.h"

bool IsHelpRequested();
void DrawHelpButton(const Assets &assets);

ScreenAction UpdateHelpScreen(int &page);

void DrawHelpScreen(int page, const Assets &assets);
