#pragma once
#include <string>
#include <vector>
#include "card.h"

void LoadCards(const std::string &folder);
const Card &GetCard(CardId id);
const Card &GetCard(DeckCard card);
std::vector<CardId> GetSpecialSkills(CardOwner owner);
int GetCardPrice(CardId id);
