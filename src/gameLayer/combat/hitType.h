#pragma once

enum class HitType
{
    Slash,
    Pierce,
    Blunt,
    Count,
};

const int hitTypeCount = static_cast<int>(HitType::Count);
const int weakBonus = 50;
const int resistBonus = -50;
const int lowestPercent = 25;

int GetHitBonus(HitType hit, HitType weak, HitType resist);
const char *GetHitName(HitType hit);
