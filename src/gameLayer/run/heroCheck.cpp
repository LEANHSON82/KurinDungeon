#include "heroCheck.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "run/player.h"

bool HasKeyword(CharacterId id, Keyword keyword)
{
    const std::vector<Keyword> &keywords = GetCharacter(id).keywords;
    return std::find(keywords.begin(), keywords.end(), keyword) != keywords.end();
}

static std::vector<DiceRange> GetSkillDice(DeckCard skill)
{
    std::vector<DiceRange> dice;
    for (const Effect &effect : GetCard(skill).effects)
    {
        bool isDie = effect.type == EffectType::Damage || effect.type == EffectType::Block || effect.type == EffectType::Evade || effect.type == EffectType::Counter;
        if (isDie)
        {
            dice.push_back(GetDiceRange(effect.value));
        }
    }
    return dice;
}

static int GetDiceTotal(const std::vector<DiceRange> &dice)
{
    int total = 0;
    for (const DiceRange &die : dice)
    {
        total += die.low + die.high;
    }
    return total;
}

DeckCard GetStrongestSkill(const HeroState &hero)
{
    DeckCard best = hero.guard;
    for (const DeckCard &skill : GetAllSkills(hero))
    {
        if (GetDiceTotal(GetSkillDice(skill)) > GetDiceTotal(GetSkillDice(best)))
        {
            best = skill;
        }
    }
    return best;
}

std::vector<DiceRange> GetCheckDice(const HeroState &hero)
{
    return GetSkillDice(GetStrongestSkill(hero));
}

int GetCheckTarget(const RunState &run, const EventChoice &choice, const HeroState &hero)
{
    int target = choice.target + run.tower * targetPerTower;
    if (HasKeyword(hero.character, choice.keyword))
    {
        target -= keywordHelp;
    }
    return std::max(1, target);
}

int GetCheckChance(const RunState &run, const EventChoice &choice, const HeroState &hero)
{
    std::vector<double> chances{1.0};
    for (const DiceRange &die : GetCheckDice(hero))
    {
        std::vector<double> next(chances.size() + die.high, 0.0);
        double share = 1.0 / (die.high - die.low + 1);
        for (std::size_t total = 0; total < chances.size(); total++)
        {
            for (int roll = die.low; roll <= die.high; roll++)
            {
                next[total + roll] += chances[total] * share;
            }
        }
        chances = next;
    }
    double chance = 0.0;
    for (std::size_t total = GetCheckTarget(run, choice, hero); total < chances.size(); total++)
    {
        chance += chances[total];
    }
    return static_cast<int>(chance * 100.0 + 0.5);
}

const char *GetChanceName(int chance)
{
    if (chance == 0)
    {
        return "None";
    }
    if (chance >= veryHighChance)
    {
        return "Very high";
    }
    if (chance >= highChance)
    {
        return "High";
    }
    if (chance >= mediumChance)
    {
        return "Medium";
    }
    return chance >= lowChance ? "Low" : "Very low";
}
