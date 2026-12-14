#pragma once
#include <string>
#include <vector>
#include "cards/card.h"

std::vector<Card> ReadCardFile(const std::string &path, CardOwner owner);
std::vector<Card> ReadAllCards(const std::string &folder);
