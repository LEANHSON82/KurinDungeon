#pragma once
#include "cards/card.h"
#include "enemies/enemyDefinition.h"

enum class SkillTone
{
    Valor,
    Fury,
    Guile,
    Dream,
    Guard,
    Count,
};

const int skillToneCount = static_cast<int>(SkillTone::Count);

SkillTone GetHeartTone(Heart heart);
SkillTone GetSkillTone(const Card &card);
SkillTone GetIntentTone(const Intent &intent);
