#include "effectLoader.h"
#include "enumNames.h"

const std::set<std::string> effectFields{"type", "status", "card", "value"};

static bool HasValue(EffectType type)
{
    return type != EffectType::DamageFromBlock && type != EffectType::DamageFromBurn && type != EffectType::DoublePoison;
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
    if (effect.type == EffectType::ApplyStatus)
    {
        effect.status = ReadName(data, "status", statusNames);
    }
    if (effect.type == EffectType::AddCard)
    {
        effect.card = ReadName(data, "card", cardIdNames);
    }
    return effect;
}
