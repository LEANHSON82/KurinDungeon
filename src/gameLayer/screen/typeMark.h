#pragma once
#include <raylib.h>
#include "combat/damageType.h"

const float typeMarkSize = 27.0f;

void DrawHitMark(HitType hit, Vector2 center, Color edge, Color tint);
void DrawElementMark(DamageType type, Vector2 center, Color edge, Color tint);
