#pragma once
#include <raylib.h>
#include "assets/assets.h"
#include "cards/card.h"

const float slotScale = 6.0f;
const float slotSize = 16.0f * slotScale;
const float rowHeight = 150.0f;
const float cardTooltipHeight = 192.0f;
const float costBadgeSize = 48.0f;

void DrawCostBadge(const Assets &assets, Vector2 topLeft, const Card &card, bool playable);
void DrawKindBar(const Assets &assets, Vector2 iconCenter, CardKind kind, bool playable);
void DrawCardSlot(const Assets &assets, DeckCard id, Rectangle rect, bool playable, bool selected);
void DrawCardTooltip(const Assets &assets, DeckCard id, Vector2 bottomCenter, const Statuses &source, const Statuses &victim);
void DrawCardRow(const Assets &assets, DeckCard id, Rectangle rect);
