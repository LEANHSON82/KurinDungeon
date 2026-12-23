#include "skillTone.h"
#include "enemies/enemy.h"

SkillTone GetDamageTone(DamageType type)
{
    switch (type)
    {
    case DamageType::Fire:
        return SkillTone::Fire;
    case DamageType::Magic:
        return SkillTone::Magic;
    default:
        return SkillTone::Physical;
    }
}

SkillTone GetSkillTone(const Card &card)
{
    return card.kind == CardKind::Guard ? SkillTone::Guard : GetDamageTone(card.damage);
}

SkillTone GetIntentTone(const Intent &intent)
{
    return HasGuardDie(intent.type) ? SkillTone::Guard : GetDamageTone(intent.damage);
}

const char *GetToneName(SkillTone tone)
{
    const char *const names[skillToneCount] = {"Physical", "Fire", "Magic", "Defence"};
    return names[static_cast<int>(tone)];
}
