#pragma once
#include <random>
#include <string>
#include <vector>
#include "card.h"

void LoadCards(const std::string &folder);
const Card &GetCard(CardId id);
const Card &GetCard(DeckCard card);
std::vector<DeckCard> MakeDeck(const std::vector<CardId> &cards);

std::vector<CardId> RollRewards(std::mt19937 &rng, int count, CardOwner owner);
CardId RollRareCard(std::mt19937 &rng, CardOwner owner);
int GetCardPrice(CardId id);
