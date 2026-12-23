#include "status.h"

const StatusDefinition &GetStatusDefinition(StatusType type)
{
    static const StatusDefinition statuses[statusCount]{
        {"Strength", "every attack die rolls that much higher", false, false},
        {"Weak", "attack dice are 25% lower", true, true},
        {"Vulnerable", "takes 50% more damage", true, true},
        {"Poison", "loses that much HP at the end of each turn, then 1 less", false, true},
        {"Burn", "loses that much HP at the end of each turn, then the Burn is halved", false, true},
        {"Bleed", "loses that much HP for each attack die it rolls; halved at the end of the turn", false, true},
        {"Thorns", "the attacker loses that much HP: heroes once per skill, enemies for each hit", false, false},
        {"Momentum", "added to every attack die; +1 for each clash won, halved by a lost clash", false, false},
    };
    return statuses[static_cast<int>(type)];
}

int GetStatus(const Statuses &statuses, StatusType type)
{
    switch (type)
    {
    case StatusType::Strength:
        return statuses.strength;
    case StatusType::Weak:
        return statuses.weak;
    case StatusType::Vulnerable:
        return statuses.vulnerable;
    case StatusType::Poison:
        return statuses.poison;
    case StatusType::Burn:
        return statuses.burn;
    case StatusType::Bleed:
        return statuses.bleed;
    case StatusType::Thorns:
        return statuses.thorns;
    case StatusType::Momentum:
        return statuses.momentum;
    case StatusType::Count:
        break;
    }
    return 0;
}

void AddStatus(Statuses &statuses, StatusType type, int amount)
{
    switch (type)
    {
    case StatusType::Strength:
        statuses.strength += amount;
        break;
    case StatusType::Weak:
        statuses.weak += amount;
        break;
    case StatusType::Vulnerable:
        statuses.vulnerable += amount;
        break;
    case StatusType::Poison:
        statuses.poison += amount;
        break;
    case StatusType::Burn:
        statuses.burn += amount;
        break;
    case StatusType::Bleed:
        statuses.bleed += amount;
        break;
    case StatusType::Thorns:
        statuses.thorns += amount;
        break;
    case StatusType::Momentum:
        statuses.momentum += amount;
        break;
    case StatusType::Count:
        break;
    }
}
