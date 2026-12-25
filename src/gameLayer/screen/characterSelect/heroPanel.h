#pragma once
#include "assets/assets.h"
#include "characters/character.h"

const float styleGap = 12.0f;

void DrawHeroPanel(const Assets &assets, CharacterId id, int wins, bool picked);
void DrawHeroPanelHints(const Assets &assets, CharacterId id);
