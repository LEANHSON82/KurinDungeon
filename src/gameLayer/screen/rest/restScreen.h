#pragma once
#include "assets/assets.h"
#include "run/player.h"
#include "screen/screenAction.h"
#include "screen/ui/healthBar.h"

ScreenAction UpdateRestScreen();

void DrawRestScreen(const PlayerState &player, const HealthBar &bar, bool reacting, const Assets &assets);
