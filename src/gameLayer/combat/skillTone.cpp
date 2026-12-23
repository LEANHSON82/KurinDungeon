#include "skillTone.h"
#include "enemies/enemy.h"

SkillTone GetHeartTone(Heart heart)
{
    switch (heart)
    {
    case Heart::Fury:
        return SkillTone::Fury;
    case Heart::Guile:
        return SkillTone::Guile;
    case Heart::Dream:
        return SkillTone::Dream;
    default:
        return SkillTone::Valor;
    }
}

SkillTone GetSkillTone(const Card &card)
{
    return card.kind == CardKind::Guard ? SkillTone::Guard : GetHeartTone(card.heart);
}

SkillTone GetIntentTone(const Intent &intent)
{
    return HasGuardDie(intent.type) ? SkillTone::Guard : GetHeartTone(intent.heart);
}
