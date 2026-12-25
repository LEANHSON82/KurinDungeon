#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "cards/card.h"

void DrawSkillChange(const Assets &assets, DeckCard before, DeckCard after, Vector2 topLeft, float width);
