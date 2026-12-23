#include "relic.h"
#include "language/language.h"

static const char *GetTriggerText(RelicTrigger trigger)
{
    switch (trigger)
    {
    case RelicTrigger::BattleStart:
        return "Start of battle: ";
    case RelicTrigger::TurnStart:
        return "Start of each turn: ";
    case RelicTrigger::ThirdTurn:
        return "Start of turn 3: ";
    case RelicTrigger::AttackUsed:
        return "Each attack skill used: ";
    case RelicTrigger::ClashWon:
        return "Each clash won: ";
    case RelicTrigger::GuardWon:
        return "When a guard die wins a clash: ";
    case RelicTrigger::EnemyKilled:
        return "When an enemy dies: ";
    case RelicTrigger::FirstHpLoss:
        return "First HP loss each battle: ";
    case RelicTrigger::BattleWon:
        return "After winning a battle: ";
    case RelicTrigger::Passive:
        break;
    }
    return "";
}

static std::string DescribeTarget(const Relic &relic)
{
    Effect effect = relic.effect;
    if (relic.target == Target::Self && effect.type == EffectType::ApplyStatus)
    {
        effect.type = EffectType::GiveStatus;
    }
    if (relic.target == Target::SingleEnemy && effect.type == EffectType::LoseHp)
    {
        return Tr("a random enemy loses ") + std::to_string(effect.value) + " HP";
    }
    std::string text = DescribeEffect(effect, relic.target, Statuses{}, Statuses{});
    if (relic.target == Target::SingleEnemy)
    {
        text += Tr(" to a random enemy");
    }
    return text;
}

std::string DescribeRelic(const Relic &relic)
{
    if (relic.trigger == RelicTrigger::Passive)
    {
        return Tr(relic.text.c_str());
    }
    std::string text = Tr(GetTriggerText(relic.trigger));
    if (relic.every > 1)
    {
        text = Tr("Every ") + std::to_string(relic.every) + Tr(" attack skills used: ");
    }
    return text + DescribeTarget(relic);
}

const char *GetKeywordName(Keyword keyword)
{
    switch (keyword)
    {
    case Keyword::Burn:
        return "Burn";
    case Keyword::Poison:
        return "Poison";
    case Keyword::Bleed:
        return "Bleed";
    case Keyword::Guard:
        return "Guard";
    case Keyword::Clash:
        return "Clash";
    case Keyword::Healing:
        return "Healing";
    case Keyword::None:
    case Keyword::Count:
        break;
    }
    return "";
}
