#pragma once
#include <string>
#include <vector>
#include "cards/card.h"

const int energyLimit = 9;

struct EnergyPool
{
    int amounts[damageTypeCount] = {};
};

int GetEnergyCost(const Card &card);
int GetEnergyNeed(const Card &card);
int CountEnergy(const EnergyPool &pool);
int GetEnergy(const EnergyPool &pool, DamageType type);
void AddEnergy(EnergyPool &pool, DamageType type, int amount);
bool GivesEnergy(const Card &card);
std::string DescribeCost(const Card &card);
bool PayEnergy(EnergyPool &pool, const std::vector<CardId> &cards);
