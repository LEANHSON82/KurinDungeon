#pragma once
#include <vector>
#include "combat/battle.h"

PlayerState MakePlayer(int hp, const std::vector<CardId> &deck);
std::vector<CardId> Copies(CardId card, int count);
int GetShownDamage(const Battle &battle);
int CountEvents(const std::vector<BattleEvent> &events, BattleEventType type);
int FindCard(const Battle &battle, CardId card);
bool PlayFree(Battle &battle, CardId card, int target);
