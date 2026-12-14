#pragma once
#include <string>
#include <raylib.h>
#include "assets/assets.h"
#include "cards/card.h"

const float cardWidth = 168.0f;
const float cardHeight = 252.0f;
const float cardTooltipHeight = 174.0f;
const float bigCardWidth = 280.0f;
const float bigCardHeight = 420.0f;

void DrawCostBadge(const Assets &assets, Vector2 center, const Card &card);
void DrawCardFace(const Assets &assets, DeckCard id, Rectangle rect, Color tint, Color nameColor);
void DrawBigCard(const Assets &assets, DeckCard id, Vector2 center);
void DrawCardTooltip(const Assets &assets, DeckCard id, Vector2 bottomCenter, const std::string &effects);
void DrawCardGift(const Assets &assets, DeckCard id);
