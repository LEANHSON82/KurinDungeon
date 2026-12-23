#include "card.h"
#include <cstdio>
#include "cardDatabase.h"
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
    switch (effect.type)
    {
    case EffectType::Damage:
        return FormatRoll(Tr("Damage %d-%d"), ModifyDamage(effect.value, source, victim)) + toAll;
    case EffectType::Block:
        return FormatRoll(Tr("Block %d-%d"), effect.value);
    case EffectType::DrawCards:
        return Format(Tr("Draw %d"), effect.value);
    case EffectType::GainEnergy:
        return Format(Tr("+%d Energy"), effect.value);
    case EffectType::LoseHp:
        return Format(Tr("Lose %d HP"), effect.value);
    case EffectType::ApplyStatus:
    {
        if (effect.status == StatusType::Fortress)
        {
            return Tr("Stored dice are kept every turn");
        }
        if (effect.status == StatusType::Radiance)
        {
            return Format(Tr("End a turn in which a guard die won: all enemies lose %d HP"), effect.value);
        }
        if (effect.status == StatusType::Rhythm)
        {
            return Format(Tr("Every 2nd Attack in a turn: draw %d"), effect.value);
        }
        if (effect.status == StatusType::Cinders)
        {
            return Format(Tr("Each Exhausted card: a random enemy loses %d HP"), effect.value);
        }
        if (effect.status == StatusType::ToxicTips)
        {
            return Format(Tr("Each of your hits adds %d Poison"), effect.value);
        }
        if (effect.status == StatusType::Smolder)
        {
            return Format(Tr("Start of turn: all enemies get %d Burn"), effect.value);
        }
        std::string name = Tr(GetStatusDefinition(effect.status).name);
        if (target == Target::Self)
        {
            return Format(Tr("Gain %d "), effect.value) + name;
        }
        return name + " " + std::to_string(effect.value) + toAll;
    }
    case EffectType::Heal:
        return Format(Tr("Heal %d HP"), effect.value);
    case EffectType::GainGold:
        return Format(Tr("+%d Gold"), effect.value);
    case EffectType::AddCard:
        return Format(Tr("Add %d "), effect.value) + Tr(GetCard(effect.card).name.c_str()) + Tr(" to your hand");
    case EffectType::DamageFromBurn:
        return Tr("Damage = its Burn");
    case EffectType::DoublePoison:
        return Tr("Double the Poison");
    case EffectType::DamageFromThorns:
        return std::string(Tr("Damage = your Thorns")) + toAll;
    case EffectType::DamagePerAttack:
        return Format(Tr("Damage %d for each Attack this turn"), effect.value) + toAll;
    case EffectType::TriggerPoison:
        return std::string(Tr("Lose HP = its Poison")) + toAll;
    case EffectType::SpreadBurn:
        return Tr("Other enemies get its Burn");
    case EffectType::Evade:
        return FormatRoll(Tr("Evade %d-%d"), effect.value);
    case EffectType::Counter:
        return FormatRoll(Tr("Counter %d-%d"), ModifyDamage(effect.value, source, victim));
    case EffectType::BoostNextDie:
        return Format(Tr("On win: next die +%d"), effect.value);
    case EffectType::FastBoost:
        return Format(Tr("Fastest slot: next die +%d"), effect.value);
    case EffectType::SlowBoost:
        return Format(Tr("Slowest slot: next die +%d"), effect.value);
    case EffectType::WinDraw:
        return Format(Tr("Clash win: draw %d"), effect.value);
    case EffectType::GainStatus:
    {
        Effect self = effect;
        self.type = EffectType::ApplyStatus;
        return Tr("On use: ") + DescribeEffect(self, Target::Self, source, victim);
    }
    }
    return "";
}

std::string DescribeEffects(const Card &card, const Statuses &source, const Statuses &victim)
{
    std::vector<std::string> parts;
    std::vector<int> repeats;
    bool afterHit = false;
    bool afterGuard = false;
    bool anyDie = false;
    Statuses later = source;
    later.strength = std::min(0, later.strength);
    for (const Effect &effect : card.effects)
    {
        std::string part = DescribeEffect(effect, card.target, afterHit ? later : source, victim);
        bool rider = effect.type == EffectType::ApplyStatus || effect.type == EffectType::DoublePoison || effect.type == EffectType::TriggerPoison || effect.type == EffectType::SpreadBurn;
        bool conditional = (rider && card.target != Target::Self) || effect.type == EffectType::BoostNextDie;
        if (anyDie && conditional)
        {
            part = Tr(afterGuard ? "Clash win: " : "On hit: ") + part;
        }
        if (IsHit(effect.type) || IsGuard(effect.type))
        {
            anyDie = true;
            afterGuard = IsGuard(effect.type);
        }
        afterHit = afterHit || IsHit(effect.type);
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
        if (i > 0)
        {
            text += ", ";
        }
        text += parts[i];
        if (repeats[i] > 1)
        {
            text += " x" + std::to_string(repeats[i]);
        }
    }
    if (card.cost == costX)
    {
        text += Tr(", X times");
    }
    if (card.exhaust)
    {
        if (!text.empty())
        {
            text += ", ";
        }
        text += Tr("Exhaust");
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

std::string GetCostText(const Card &card)
{
    if (card.cost == costX)
    {
        return "X";
    }
    return std::to_string(card.cost);
}

const char *GetKindName(CardKind kind)
{
    switch (kind)
    {
    case CardKind::Attack:
        return "Attack";
    case CardKind::Skill:
        return "Skill";
    case CardKind::Power:
        return "Power";
    }
    return "";
}

bool IsHit(EffectType type)
{
    switch (type)
    {
    case EffectType::Damage:
    case EffectType::DamageFromBurn:
    case EffectType::DamageFromThorns:
    case EffectType::DamagePerAttack:
        return true;
    default:
        return false;
    }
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
        dice += IsGuard(effect.type) && effect.value > 0 ? 1 : 0;
    }
    return dice;
}

bool IsGuard(EffectType type)
{
    return type == EffectType::Block || type == EffectType::Evade;
}

bool IsDie(EffectType type)
{
    return type == EffectType::Damage || IsGuard(type) || type == EffectType::Counter;
}

bool HasDice(const Card &card)
{
    return CountHitDice(card) + CountBlockDice(card) > 0;
}
