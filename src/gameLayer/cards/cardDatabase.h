#pragma once
#include <random>
#include <vector>
#include "card.h"

const Card &GetCard(CardId id);
const Card &GetCard(DeckCard card);
std::vector<DeckCard> MakeDeck(const std::vector<CardId> &cards);

std::vector<CardId> RollRewards(std::mt19937 &rng, int count, CardOwner owner);
int GetCardPrice(CardId id);
