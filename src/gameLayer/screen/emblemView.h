#pragma once
#include <raylib.h>
#include "assets/assets.h"

void DrawEmblem(const Assets &assets, CharacterId hero, Rectangle rect, Color tint);
void DrawFramedEmblem(const Assets &assets, CharacterId hero, Rectangle rect, Color tint, Color edge);
void DrawEmblemBadge(const Assets &assets, CharacterId hero, Rectangle rect, Color edge);
