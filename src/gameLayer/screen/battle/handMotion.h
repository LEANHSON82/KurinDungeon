#pragma once
#include "battleScreen.h"

void UpdateHand(BattleScreenState &state, const Battle &battle, const Assets &assets, float deltaTime);
void ThrowCard(BattleScreenState &state, DeckCard card, int handIndex, Vector2 goal);
float GetThrowProgress(const FlyingCard &flying);
