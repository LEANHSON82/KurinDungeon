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

int GetWinPercent(DiceRange mine, DiceRange theirs)
{
    int wins = 0;
    int total = 0;
    for (int my = mine.low; my <= mine.high; my++)
    {
        for (int their = theirs.low; their <= theirs.high; their++)
        {
            total++;
            wins += my > their ? 1 : 0;
        }
    }
    return total > 0 ? wins * 100 / total : 0;
}
