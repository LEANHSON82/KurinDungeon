#include "status.h"

const StatusDefinition &GetStatusDefinition(StatusType type)
{
    static const StatusDefinition statuses[statusCount]{
        {"Strength", "attack dice roll that much higher (your cards: the first attack die only)", false, false},
        {"Weak", "deals 25% less damage", true, true},
        {"Vulnerable", "takes 50% more damage", true, true},
        {"Poison", "loses that much HP at the end of each turn, then 1 less", false, true},
        {"Burn", "loses that much HP at the end of each turn, then the Burn is halved", false, true},
        {"Thorns", "an enemy loses that much HP for each die that hits you; a card of yours that hits a thorny enemy pays once", false, false},
        {"Fortress", "stored dice are kept at the start of the turn", false, false},
        {"Radiance", "end a turn in which a guard die won: every enemy loses that much HP", false, false},
        {"Rhythm", "every 2nd Attack in a turn draws that many cards", false, false},
        {"Cinders", "each Exhausted card makes a random enemy lose that much HP", false, false},
        {"Toxic Tips", "each of your hits adds that much Poison", false, false},
        {"Smolder", "at the start of your turn every enemy gets that much Burn", false, false},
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
    case StatusType::Thorns:
        return statuses.thorns;
    case StatusType::Fortress:
        return statuses.fortress;
    case StatusType::Radiance:
        return statuses.radiance;
    case StatusType::Rhythm:
        return statuses.rhythm;
    case StatusType::Cinders:
        return statuses.cinders;
    case StatusType::ToxicTips:
        return statuses.toxicTips;
    case StatusType::Smolder:
        return statuses.smolder;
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
    case StatusType::Thorns:
        statuses.thorns += amount;
        break;
    case StatusType::Fortress:
        statuses.fortress += amount;
        break;
    case StatusType::Radiance:
        statuses.radiance += amount;
        break;
    case StatusType::Rhythm:
        statuses.rhythm += amount;
        break;
    case StatusType::Cinders:
        statuses.cinders += amount;
        break;
    case StatusType::ToxicTips:
        statuses.toxicTips += amount;
        break;
    case StatusType::Smolder:
        statuses.smolder += amount;
        break;
    case StatusType::Count:
        break;
    }
}
