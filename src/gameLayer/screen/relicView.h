#pragma once
#include <vector>
#include <raylib.h>
#include "assets/assets.h"
#include "relics/relic.h"

void DrawRelicBar(const Assets &assets, const std::vector<RelicId> &relics, Vector2 topLeft);
void DrawRelicTooltip(const Assets &assets, RelicId id, Vector2 topLeft);
void DrawRelicGift(const Assets &assets, RelicId id, Vector2 center);
void DrawGoldAmount(const Assets &assets, const char *text, Vector2 center);
