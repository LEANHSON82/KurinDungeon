#include "energy.h"
#include <algorithm>
#include <cstdio>
#include "language/language.h"

const int tierCosts[highestTier + 1] = {0, 3, 5, 8};

int GetEnergyCost(const Card &card)
{
    return tierCosts[card.tier];
}

int AddEnergy(int energy, int amount)
{
    return std::min(energyLimit, energy + amount);
}

bool EarnsEnergy(const Card &card)
{
    return card.tier == 0;
}

std::string DescribeCost(const Card &card)
{
    const char *const tierNames[highestTier + 1] = {"", "I", "II", "III"};
    char text[256];
    std::snprintf(text, sizeof(text), Tr("Tier %s: %d energy"), tierNames[card.tier], GetEnergyCost(card));
    return text;
}
