#include "energy.h"
#include <algorithm>
#include <cstdio>
#include "cards/cardDatabase.h"
#include "combat/skillTone.h"
#include "language/language.h"

const int tierCosts[highestTier + 1] = {0, 3, 5, 8};
const int tierNeeds[highestTier + 1] = {0, 1, 2, 3};

int GetEnergyCost(const Card &card)
{
    return tierCosts[card.tier];
}

int GetEnergyNeed(const Card &card)
{
    return tierNeeds[card.tier];
}

int CountEnergy(const EnergyPool &pool)
{
    int total = 0;
    for (int amount : pool.amounts)
    {
        total += amount;
    }
    return total;
}

int GetEnergy(const EnergyPool &pool, DamageType type)
{
    return pool.amounts[static_cast<int>(type)];
}

void AddEnergy(EnergyPool &pool, DamageType type, int amount)
{
    int &energy = pool.amounts[static_cast<int>(type)];
    energy = std::min(energyLimit, energy + amount);
}

bool GivesEnergy(const Card &card)
{
    return card.kind == CardKind::Attack && card.tier == 0;
}

std::string DescribeCost(const Card &card)
{
    const char *const tierNames[highestTier + 1] = {"", "I", "II", "III"};
    char text[256];
    std::snprintf(text, sizeof(text), Tr("Tier %s: %d energy (%d %s)"), tierNames[card.tier], GetEnergyCost(card), GetEnergyNeed(card), Tr(GetToneName(GetDamageTone(card.need))));
    return text;
}

static int FindLargest(const EnergyPool &pool)
{
    int best = 0;
    for (int i = 1; i < damageTypeCount; i++)
    {
        best = pool.amounts[i] > pool.amounts[best] ? i : best;
    }
    return best;
}

bool PayEnergy(EnergyPool &pool, const std::vector<CardId> &cards)
{
    EnergyPool left = pool;
    int rest = 0;
    for (CardId id : cards)
    {
        const Card &card = GetCard(id);
        int &energy = left.amounts[static_cast<int>(card.need)];
        energy -= GetEnergyNeed(card);
        rest += GetEnergyCost(card) - GetEnergyNeed(card);
        if (energy < 0)
        {
            return false;
        }
    }
    if (CountEnergy(left) < rest)
    {
        return false;
    }
    for (int i = 0; i < rest; i++)
    {
        left.amounts[FindLargest(left)]--;
    }
    pool = left;
    return true;
}
