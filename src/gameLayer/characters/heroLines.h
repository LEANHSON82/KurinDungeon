#pragma once
#include <string>
#include <vector>
#include "character.h"

enum class HeroMoment
{
    Hurt,
    BadlyHurt,
    LowHp,
    Count,
};

const int heroMomentCount = static_cast<int>(HeroMoment::Count);

std::vector<std::string> GetHeroLines(CharacterId hero, HeroMoment moment);
