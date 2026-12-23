#include "damageType.h"

int GetHitBonus(HitType hit, HitType weak, HitType resist)
{
    if (hit == weak)
    {
        return weakBonus;
    }
    return hit == resist ? resistBonus : 0;
}

const char *GetHitName(HitType hit)
{
    const char *const names[hitTypeCount] = {"Slash", "Pierce", "Blunt"};
    return names[static_cast<int>(hit)];
}
