#pragma once
#include <raylib.h>
#include "assets/assets.h"

void DrawPortrait(const Assets &assets, CharacterId hero, Rectangle rect, Color tint, Color edge);
void DrawFaceBadge(const Assets &assets, CharacterId hero, Rectangle rect, Color edge);
