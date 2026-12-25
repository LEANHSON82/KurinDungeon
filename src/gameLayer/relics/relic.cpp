#include "relic.h"
#include <raylib.h>
#include "combat/status.h"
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

static std::string DescribeOwn(const Relic &relic)
{
    const char *gift = GetStatusDefinition(relic.effect.status).name;
    if (relic.effect.type == EffectType::TeamMorale)
    {
        gift = "Morale";
    }
    if (relic.effect.type == EffectType::TeamBlock)
    {
        gift = "Block";
    }
    return TextFormat(Tr("%s heroes gain %d %s"), Tr(GetKeywordName(relic.keyword)), relic.effect.value, Tr(gift));
}

static std::string DescribeTarget(const Relic &relic)
{
    if (relic.own)
    {
        return DescribeOwn(relic);
    }
    Effect effect = relic.effect;
    if (relic.target == Target::Self && effect.type == EffectType::ApplyStatus)
    {
        effect.type = EffectType::GiveStatus;
    }
    if (relic.target == Target::SingleEnemy && effect.type == EffectType::LoseHp)
    {
        return Tr("a random enemy loses ") + std::to_string(effect.value) + " HP";
    }
    if (relic.cursed)
    {
        return Tr("each enemy with Weak or Vulnerable loses ") + std::to_string(effect.value) + " HP";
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
    text += DescribeTarget(relic);
    if (relic.grow > 0)
    {
        text += TextFormat(Tr(", +%d per %s hero"), relic.grow, Tr(GetKeywordName(relic.keyword)));
    }
    return text;
}
