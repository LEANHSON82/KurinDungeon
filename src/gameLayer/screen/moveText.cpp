#include "moveText.h"
#include <raylib.h>
#include "combat/enemies/enemyDatabase.h"
#include "language/language.h"

std::string DescribeGuard(const Intent &intent, DiceRange dice)
{
    if (intent.hits <= 0)
    {
        return "";
    }
    return std::string(TextFormat(Tr("Guard die %d-%d (beat it to cancel this)"), dice.low, dice.high)) + ". ";
}

static std::string DescribeHits(const Intent &intent, DiceRange dice)
{
    if (intent.hits > 1)
    {
        return TextFormat(Tr("Attacks %d times for %d-%d damage"), intent.hits, dice.low, dice.high);
    }
    return TextFormat(Tr("Attacks for %d-%d damage"), dice.low, dice.high);
}

std::string DescribeMove(const EnemyDefinition &definition, const Intent &intent, DiceRange dice)
{
    switch (intent.type)
    {
    case IntentType::Attack:
        return DescribeHits(intent, dice);
    case IntentType::Pierce:
        return DescribeHits(intent, dice) + ", " + Tr("ignores Block");
    case IntentType::Drain:
        return DescribeHits(intent, dice) + ", " + Tr("heals by the HP you lose");
    case IntentType::Buff:
        return DescribeHits(intent, dice) + ", " + TextFormat(Tr("on hit: gains %d %s"), intent.value, Tr(GetStatusDefinition(intent.status).name));
    case IntentType::Debuff:
        return DescribeHits(intent, dice) + ", " + TextFormat(Tr("on hit: %d %s"), intent.value, Tr(GetStatusDefinition(intent.status).name));
    case IntentType::Defend:
        return TextFormat(Tr("On use: gains %d Block"), intent.value);
    case IntentType::DefendAll:
        return TextFormat(Tr("On use: gives %d Block to every enemy"), intent.value);
    case IntentType::HealAll:
        if (definition.trait == EnemyTrait::Healer)
        {
            return TextFormat(Tr("On use: heals its weakest ally %d HP"), intent.value);
        }
        return TextFormat(Tr("On use: heals every enemy %d HP"), intent.value);
    case IntentType::Charge:
        return Tr("A very big attack comes after");
    case IntentType::Summon:
        return TextFormat(Tr("On use: summons %d %s"), intent.value, Tr(GetEnemyDefinition(definition.summon).name.c_str()));
    case IntentType::Explode:
        return TextFormat(Tr("Explodes for %d-%d damage, then dies"), dice.low, dice.high);
    }
    return "";
}

std::string DescribeTwist(const Intent &intent)
{
    std::string text = intent.wide ? std::string(". ") + Tr("Hits your whole team") : "";
    switch (intent.twist)
    {
    case Twist::RaiseAll:
        return text + ". " + Tr("Raises every grave");
    case Twist::ExtraDie:
        return text + ". " + TextFormat(Tr("Each hit adds one more die, up to %d"), intent.extra);
    case Twist::Lock:
        return text + ". " + Tr("On hit: no special skills for that hero next turn");
    case Twist::Sacrifice:
        return text + ". " + TextFormat(Tr("On hit: kills its followers and heals %d HP for each"), sacrificeHeal);
    case Twist::SpendMomentum:
        return text + ". " + TextFormat(Tr("Dice +%d for each Momentum"), momentumSpent);
    case Twist::Slow:
        return text + ". " + TextFormat(Tr("On hit: %d less speed next turn"), twistSlow);
    case Twist::Scare:
        return text + ". " + Tr("On hit: the hero loses 1 Morale");
    case Twist::StealEnergy:
        return text + ". " + TextFormat(Tr("On hit: steals %d energy"), twistEnergy);
    case Twist::Rally:
        return text + ". " + Tr("Its allies gain the same");
    case Twist::None:
        break;
    }
    return text;
}

void AddTraitLine(std::vector<std::string> &lines, const EnemyDefinition &definition)
{
    if (definition.trait != EnemyTrait::None)
    {
        const TraitDefinition &trait = GetTraitDefinition(definition.trait);
        lines.push_back(std::string(Tr(trait.name)) + ": " + Tr(trait.text));
    }
}

void AddHabitLines(std::vector<std::string> &lines, const EnemyDefinition &definition)
{
    if (definition.anger > 0)
    {
        lines.push_back(TextFormat(Tr("Anger: gains %d Strength each time an attack takes its HP"), definition.anger));
    }
    if (definition.splitCount > 0)
    {
        lines.push_back(TextFormat(Tr("Splits into %d %s when it dies"), definition.splitCount, Tr(GetEnemyDefinition(definition.splitInto).name.c_str())));
    }
    if (definition.canHelp && definition.trait != EnemyTrait::Healer)
    {
        lines.push_back(Tr("Heals everyone when an ally drops to half HP"));
    }
}
