#include "heart.h"
#include "hitType.h"

Heart GetBeatenHeart(Heart heart)
{
    return static_cast<Heart>((static_cast<int>(heart) + 1) % heartCount);
}

Heart GetFearedHeart(Heart heart)
{
    return static_cast<Heart>((static_cast<int>(heart) + heartCount - 1) % heartCount);
}

int GetHeartBonus(Heart attacker, Heart defender)
{
    if (GetBeatenHeart(attacker) == defender)
    {
        return weakBonus;
    }
    return GetBeatenHeart(defender) == attacker ? resistBonus : 0;
}

const char *GetHeartName(Heart heart)
{
    const char *const names[heartCount] = {"Guile", "Fury", "Valor", "Dream"};
    return names[static_cast<int>(heart)];
}
