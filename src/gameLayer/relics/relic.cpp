#include "relic.h"
#include "language/language.h"

static const char *GetTriggerText(const Relic &relic)
{
    if (relic.every > 1)
    {
        return relic.trigger == RelicTrigger::AttackPlayed ? "Every 3rd Attack you play: " : "Every 3rd Skill you play: ";
    }
    switch (relic.trigger)
    {
    case RelicTrigger::BattleStart:
        return "Start of battle: ";
    case RelicTrigger::TurnStart:
        return "Start of each turn: ";
    case RelicTrigger::AttackPlayed:
        return "When you play an Attack: ";
    case RelicTrigger::BattleWon:
        return "After winning a battle: ";
    case RelicTrigger::SkillPlayed:
        return "When you play a Skill: ";
    case RelicTrigger::PowerPlayed:
        return "When you play a Power: ";
    case RelicTrigger::CardExhausted:
        return "When a card is Exhausted: ";
    case RelicTrigger::EnemyKilled:
        return "When an enemy dies: ";
    case RelicTrigger::FirstHpLoss:
        return "First HP loss each battle: ";
    case RelicTrigger::HpLostOnTurn:
        return "Losing HP, except to an enemy skill you did not answer: ";
    case RelicTrigger::ThirdTurn:
        return "Start of turn 3: ";
    case RelicTrigger::TurnEndNoBlock:
        return "Ending a turn without using a guard die: ";
    case RelicTrigger::DeckShuffled:
        return "When your deck is shuffled: ";
    case RelicTrigger::GuardWon:
        return "When your guard die wins a clash: ";
    case RelicTrigger::FirstSkill:
        return "First Skill each turn: ";
    case RelicTrigger::Passive:
        break;
    }
    return "";
}

std::string DescribeRelic(const Relic &relic)
{
    if (relic.trigger == RelicTrigger::Passive)
    {
        return Tr(relic.text.c_str());
    }
    std::string text = Tr(GetTriggerText(relic));
    if (relic.effect.type == EffectType::Block)
    {
        text += Tr("store a ");
    }
    text += DescribeEffect(relic.effect, relic.target, Statuses{}, Statuses{});
    if (relic.target == Target::SingleEnemy)
    {
        text += Tr(" to a random enemy");
    }
    return text;
}
