#include "effectLoader.h"
#include "enumNames.h"

const std::set<std::string> effectFields{"type", "status", "value"};

static bool HasValue(EffectType type)
{
    switch (type)
    {
    case EffectType::DamageFromBurn:
    case EffectType::DamageFromThorns:
    case EffectType::DamageFromBleed:
    case EffectType::DoublePoison:
    case EffectType::TriggerPoison:
    case EffectType::SpreadBurn:
        return false;
    default:
        return true;
    }
}

Effect ReadEffect(const Json &data)
{
    CheckFields(data, effectFields);

    Effect effect;
    effect.type = ReadName(data, "type", effectTypeNames);
    if (HasValue(effect.type))
    {
        effect.value = ReadNumber(data, "value");
    }
    if (effect.type == EffectType::ApplyStatus || effect.type == EffectType::GainStatus || effect.type == EffectType::GiveStatus)
    {
        effect.status = ReadName(data, "status", statusNames);
    }
    return effect;
}
