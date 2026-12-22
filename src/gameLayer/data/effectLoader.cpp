#include "effectLoader.h"
#include "enumNames.h"

const std::set<std::string> effectFields{"type", "status", "card", "value"};

static bool HasValue(EffectType type)
{
    switch (type)
    {
    case EffectType::DamageFromBurn:
    case EffectType::DamageFromThorns:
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
    if (effect.type == EffectType::ApplyStatus || effect.type == EffectType::GainStatus)
    {
        effect.status = ReadName(data, "status", statusNames);
    }
    if (effect.type == EffectType::AddCard)
    {
        effect.card = ReadName(data, "card", cardIdNames);
    }
    return effect;
}
