#pragma once
#include <string>
#include <vector>
#include "character.h"

enum class HeroMoment
{
    Hurt,
    BadlyHurt,
    LowHp,
    EnterShop,
    SitByFire,
    Healed,
    FindTreasure,
    TakeTreasure,
    EnterShrine,
    Count,
};

const int heroMomentCount = static_cast<int>(HeroMoment::Count);

std::string GetHeroLine(CharacterId hero, HeroMoment moment);
std::vector<std::string> GetHeroLines(CharacterId hero, HeroMoment moment);
