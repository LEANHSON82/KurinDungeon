#include "clash.h"
#include <algorithm>

const int spreadPart = 2;

static bool evenDice = false;

void UseEvenDice(bool on)
{
    evenDice = on;
}

bool HasEvenDice()
{
    return evenDice;
}

DiceRange GetDiceRange(int damage)
{
    if (damage <= 0)
    {
        return {0, 0};
    }
    int spread = std::max(1, damage / spreadPart);
    return {std::max(1, damage - spread), damage + spread};
}

