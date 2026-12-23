#pragma once
#include "cards/card.h"
#include "enemies/enemyDefinition.h"

enum class SkillTone
{
    Physical,
    Fire,
    Poison,
    Magic,
    Guard,
    Count,
};

const int skillToneCount = static_cast<int>(SkillTone::Count);

SkillTone GetDamageTone(DamageType type);
SkillTone GetSkillTone(const Card &card);
SkillTone GetIntentTone(const Intent &intent);
const char *GetToneName(SkillTone tone);
