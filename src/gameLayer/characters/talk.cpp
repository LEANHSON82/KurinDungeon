#include "talk.h"

const char *GetNpcName(NpcId id)
{
    switch (id)
    {
    case NpcId::Shopkeeper:
        return "Shopkeeper";
    case NpcId::Maiden:
        return "Shrine Maiden";
    case NpcId::Traveler:
        return "Traveler";
    case NpcId::Scholar:
        return "Scholar";
    case NpcId::Spring:
        return "Water Spirit";
    case NpcId::Chest:
        return "Chest Spirit";
    case NpcId::Veteran:
        return "Veteran";
    case NpcId::Smith:
        return "Blacksmith";
    case NpcId::PoolSpirit:
        return "Pool Spirit";
    case NpcId::Gambler:
        return "Gambler";
    case NpcId::Deserter:
        return "Deserter";
    case NpcId::Imp:
        return "Little Imp";
    case NpcId::Librarian:
        return "Librarian";
    case NpcId::Count:
        break;
    }
    return "";
}
