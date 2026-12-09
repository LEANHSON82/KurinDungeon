#pragma once
#include <vector>
#include <raylib.h>
#include "assets/assets.h"
#include "relics/relic.h"

float GetRelicBarWidth(const std::vector<RelicId> &relics);
void DrawRelicBar(const Assets &assets, const std::vector<RelicId> &relics, Vector2 topLeft);
void DrawRelicRow(const Assets &assets, RelicId id, Rectangle rect);
void DrawGoldAmount(const Assets &assets, const char *text, Vector2 center);
