#pragma once
#include <raylib.h>
#include "combat/heart.h"
#include "combat/hitType.h"

const float typeMarkSize = 27.0f;

void DrawHitMark(HitType hit, Vector2 center, Color edge, Color tint);
void DrawHeartMark(Heart heart, Vector2 center, Color edge, Color tint);
