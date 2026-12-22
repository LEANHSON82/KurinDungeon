#pragma once

struct DiceRange
{
    int low = 0;
    int high = 0;
};

DiceRange GetDiceRange(int damage);
void UseEvenDice(bool on);
bool HasEvenDice();
int GetWinPercent(DiceRange mine, DiceRange theirs);
