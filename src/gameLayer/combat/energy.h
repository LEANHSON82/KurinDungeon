#pragma once
#include <string>
#include "cards/card.h"

const int energyLimit = 10;
const int turnEnergy = 2;
const int clashEnergy = 1;

int GetEnergyCost(const Card &card);
int AddEnergy(int energy, int amount);
bool EarnsEnergy(const Card &card);
std::string DescribeCost(const Card &card);
