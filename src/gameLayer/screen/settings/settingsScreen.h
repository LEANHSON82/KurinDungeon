#pragma once
#include "assets/assets.h"
#include "screen/screenAction.h"
#include "settings/settings.h"

ScreenAction UpdateSettingsScreen(Settings &settings);

void DrawSettingsScreen(const Settings &settings, const Assets &assets);
