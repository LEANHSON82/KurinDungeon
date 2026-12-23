#include "card.h"
#include <cstdio>
#include "combat/clash.h"
#include "combat/damage.h"
#include "language/language.h"

static std::string Format(const char *format, int value)
{
    char text[256];
    std::snprintf(text, sizeof(text), format, value);
    return text;
}

static std::string FormatRoll(const char *format, int value)
{
    DiceRange range = GetDiceRange(value);
    char text[256];
    std::snprintf(text, sizeof(text), format, range.low, range.high);
    return text;
}

std::string DescribeEffect(const Effect &effect, Target target, const Statuses &source, const Statuses &victim)
{
    const char *toAll = target == Target::AllEnemies ? Tr(" to all") : "";
    std::string status = std::to_string(effect.value) + " " + Tr(GetStatusDefinition(effect.status).name);
    switch (effect.type)
    {
    case EffectType::Damage:
        return FormatRoll(Tr("Damage %d-%d"), ModifyDamage(effect.value, source, victim)) + toAll;
    case EffectType::DamageFromBurn:
        return Tr("Damage = its Burn");
    case EffectType::DamageFromThorns:
        return Tr("Damage = your Thorns");
    case EffectType::DamageFromBleed:
        return Tr("Damage = its Bleed");
    case EffectType::DamageFromMomentum:
        return Format(Tr("Spend all Momentum: %d damage each"), effect.value);
    case EffectType::DamageWhenHurt:
        return FormatRoll(Tr("Below half HP: damage %d-%d"), ModifyDamage(effect.value, source, victim));
    case EffectType::Block:
        return FormatRoll(Tr("Block %d-%d"), effect.value);
    case EffectType::Evade:
        return FormatRoll(Tr("Evade %d-%d"), effect.value);
    case EffectType::Counter:
        return FormatRoll(Tr("Counter %d-%d"), effect.value);
    case EffectType::BoostNextDie:
        return Format(Tr("next die +%d"), effect.value);
    case EffectType::FastBoost:
        return Format(Tr("Fastest hero: next die +%d"), effect.value);
    case EffectType::SlowBoost:
        return Format(Tr("Slowest hero: next die +%d"), effect.value);
    case EffectType::ApplyStatus:
        return status + toAll;
    case EffectType::GainStatus:
        return Tr("Gain ") + status;
    case EffectType::GiveStatus:
        return Tr("The whole team gains ") + status;
    case EffectType::DoublePoison:
        return Tr("Double the Poison");
    case EffectType::TriggerPoison:
        return Tr("Lose HP = its Poison");
    case EffectType::SpreadBurn:
        return Tr("Other enemies get its Burn");
    case EffectType::LoseHp:
        return Format(Tr("Lose %d HP"), effect.value);
    case EffectType::HealAlly:
        return Format(Tr("The most hurt hero heals %d HP"), effect.value);
    case EffectType::HealTeam:
        return Format(Tr("The whole team heals %d HP"), effect.value);
    case EffectType::TeamBlock:
        return Format(Tr("The whole team gains %d Block"), effect.value);
    case EffectType::TeamMorale:
        return Format(Tr("The whole team gains %d Morale"), effect.value);
    case EffectType::GainGold:
        return Format(Tr("+%d Gold"), effect.value);
    }
    return "";
}

static bool IsRider(EffectType type)
{
    switch (type)
    {
    case EffectType::ApplyStatus:
    case EffectType::DoublePoison:
    case EffectType::TriggerPoison:
    case EffectType::SpreadBurn:
    case EffectType::BoostNextDie:
        return true;
    default:
        return false;
    }
}

std::string DescribeEffects(const Card &card, const Statuses &source, const Statuses &victim)
{
    std::vector<std::string> parts;
    std::vector<int> repeats;
    bool afterGuard = false;
    bool anyDie = false;
    for (const Effect &effect : card.effects)
    {
        std::string part = DescribeEffect(effect, card.target, source, victim);
        if (anyDie && IsRider(effect.type))
        {
            part = Tr(afterGuard ? "Clash win: " : "On hit: ") + part;
        }
        if (IsHit(effect.type) || IsGuard(effect.type))
        {
            anyDie = true;
            afterGuard = IsGuard(effect.type);
        }
        if (!parts.empty() && parts.back() == part)
        {
            repeats.back()++;
            continue;
        }
        parts.push_back(part);
        repeats.push_back(1);
    }

    std::string text;
    for (std::size_t i = 0; i < parts.size(); i++)
    {
        text += i > 0 ? ", " : "";
        text += parts[i];
        text += repeats[i] > 1 ? " x" + std::to_string(repeats[i]) : "";
    }
    return text;
}

std::string DescribeEffects(const Card &card)
{
    return DescribeEffects(card, Statuses{}, Statuses{});
}

bool operator==(const DeckCard &a, const DeckCard &b)
{
    return a.id == b.id && a.upgraded == b.upgraded;
}

std::string GetCardName(const Card &card)
{
    std::string name = Tr(card.name.c_str());
    if (card.upgraded)
    {
        name += "+";
    }
    return name;
}

const char *GetKindName(CardKind kind)
{
    return kind == CardKind::Attack ? "Attack" : "Guard";
}

bool IsHit(EffectType type)
{
    switch (type)
    {
    case EffectType::Damage:
    case EffectType::DamageFromBurn:
    case EffectType::DamageFromThorns:
    case EffectType::DamageFromBleed:
    case EffectType::DamageFromMomentum:
    case EffectType::DamageWhenHurt:
        return true;
    default:
        return false;
    }
}

bool IsGuard(EffectType type)
{
    return type == EffectType::Block || type == EffectType::Evade || type == EffectType::Counter;
}

bool IsDie(EffectType type)
{
    return type == EffectType::Damage || IsGuard(type);
}

int CountHitDice(const Card &card)
{
    int dice = 0;
    for (const Effect &effect : card.effects)
    {
        dice += IsHit(effect.type) ? 1 : 0;
    }
    return dice;
}

int CountBlockDice(const Card &card)
{
    int dice = 0;
    for (const Effect &effect : card.effects)
    {
        dice += IsGuard(effect.type) ? 1 : 0;
    }
    return dice;
}
