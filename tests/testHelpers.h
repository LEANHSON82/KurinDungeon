#pragma once
#include <vector>
#include "combat/battle.h"

PlayerState MakePlayer(int hp, const std::vector<CardId> &deck);
std::vector<CardId> Copies(CardId card, int count);
