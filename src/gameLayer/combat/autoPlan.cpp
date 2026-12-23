#include "autoPlan.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "combat/enemies/enemyAi.h"

const int planPasses = 3;
const float savedWeight = 1.15f;
const float lowHeroWeight = 1.6f;
const float killBonus = 10.0f;
const float focusWeight = 0.25f;
const float wastedWeight = 0.1f;
const float energyWorth = 1.0f;
const float challengeWorth = 7.0f;
const float lockWorth = 6.0f;
const float stopPart = 0.6f;
const float leastStop = 14.0f;
const int fairPercent = 50;
const float riskWeight = 2.0f;
const float lowestScore = -1000.0f;

struct Odds
{
    float win = 0.0f;
    float lose = 0.0f;
    float overlap = 0.0f;
};

static float GetAverage(DiceRange dice)
{
    return (dice.low + dice.high) / 2.0f;
}

static Odds GetOdds(DiceRange mine, DiceRange theirs)
{
    Odds odds;
    int total = 0;
    for (int my = mine.low; my <= mine.high; my++)
    {
        for (int their = theirs.low; their <= theirs.high; their++)
        {
            total++;
            odds.win += my > their ? 1.0f : 0.0f;
            odds.lose += my < their ? 1.0f : 0.0f;
            odds.overlap += static_cast<float>(std::min(my, their));
        }
    }
    odds.win /= static_cast<float>(total);
    odds.lose /= static_cast<float>(total);
    odds.overlap /= static_cast<float>(total);
    return odds;
}

static float GetStatusWorth(StatusType status, int value)
{
    float amount = static_cast<float>(value);
    switch (status)
    {
    case StatusType::Poison:
        return amount * 2.0f;
    case StatusType::Burn:
        return amount * 1.7f;
    case StatusType::Bleed:
        return amount * 1.6f;
    case StatusType::Weak:
        return amount * 2.0f;
    case StatusType::Vulnerable:
        return amount * 3.0f;
    case StatusType::Thorns:
    case StatusType::Momentum:
        return amount * 3.0f;
    case StatusType::Strength:
        return amount * 4.0f;
    case StatusType::Count:
        break;
    }
    return 0.0f;
}

static float GetHealWorth(const PlayerState &player, int hero, int value)
{
    if (hero < 0 || player.heroes[hero].hp <= 0)
    {
        return 0.0f;
    }
    return static_cast<float>(std::min(value, player.heroes[hero].maxHp - player.heroes[hero].hp));
}

static float GetTeamWorth(const Battle &battle, const Effect &effect)
{
    const PlayerState &player = battle.GetPlayer();
    float worth = 0.0f;
    switch (effect.type)
    {
    case EffectType::GainStatus:
        return GetStatusWorth(effect.status, effect.value);
    case EffectType::LoseHp:
        return -static_cast<float>(effect.value);
    case EffectType::HealAlly:
        return GetHealWorth(player, GetHurtHero(player), effect.value);
    case EffectType::HealTeam:
        for (int i = 0; i < battle.GetHeroCount(); i++)
        {
            worth += GetHealWorth(player, i, effect.value);
        }
        return worth;
    case EffectType::TeamBlock:
        return static_cast<float>(effect.value * battle.CountHeroesAlive()) * 0.3f;
    case EffectType::TeamMorale:
        for (int i = 0; i < battle.GetHeroCount(); i++)
        {
            worth += battle.IsHeroAlive(i) && battle.GetMorale(i) < battle.GetMoraleLimit() ? effect.value * 3.0f : 0.0f;
        }
        return worth;
    case EffectType::GiveStatus:
        return GetStatusWorth(effect.status, effect.value) * static_cast<float>(battle.CountHeroesAlive());
    default:
        break;
    }
    return worth;
}

static float GetRiderWorth(const Battle &battle, const Effect &effect, int enemy)
{
    const Statuses &theirs = battle.GetEnemies()[enemy].status;
    switch (effect.type)
    {
    case EffectType::ApplyStatus:
        return GetStatusWorth(effect.status, effect.value);
    case EffectType::DoublePoison:
        return static_cast<float>(theirs.poison) * 2.0f;
    case EffectType::TriggerPoison:
        return static_cast<float>(theirs.poison);
    case EffectType::SpreadBurn:
        return static_cast<float>(theirs.burn) * 1.7f * static_cast<float>(battle.GetEnemies().size() - 1);
    default:
        break;
    }
    return 0.0f;
}

static int CountEnemiesAlive(const Battle &battle)
{
    int count = 0;
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        count += battle.IsEnemyAlive(i) ? 1 : 0;
    }
    return count;
}

static bool IsAimed(const Battle &battle, int hero)
{
    const std::vector<Enemy> &enemies = battle.GetEnemies();
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        for (int slot = 0; battle.IsEnemyAlive(i) && slot < CountSkills(enemies[i]); slot++)
        {
            const Intent &skill = GetSkill(enemies[i], slot);
            if ((skill.aim == hero || skill.wide) && battle.GetClasher(i, slot) == -1)
            {
                return true;
            }
        }
    }
    return false;
}

static float GetStopWorth(const Battle &battle, int target, int hero)
{
    const Intent &special = GetComingSpecial(battle.GetEnemies()[target]);
    if (special.type == IntentType::Summon)
    {
        return leastStop * static_cast<float>(1 + special.value) / 2.0f;
    }
    float victims = special.wide ? static_cast<float>(battle.CountHeroesAlive()) : 1.0f;
    float damage = GetAverage(battle.GetIntentDice(target, special, hero)) * static_cast<float>(special.hits + special.extra) * victims;
    return std::max(leastStop, damage * stopPart);
}

static float GetBreakWorth(const Battle &battle, const Intent &skill, int target, int hero)
{
    if (IsCharging(battle.GetEnemies()[target], skill))
    {
        return GetStopWorth(battle, target, hero);
    }
    switch (skill.type)
    {
    case IntentType::Charge:
        return 14.0f;
    case IntentType::Summon:
        return 16.0f;
    case IntentType::HealAll:
    case IntentType::DefendAll:
        return static_cast<float>(skill.value) * 1.2f;
    default:
        break;
    }
    return static_cast<float>(skill.value) * 0.6f;
}

static float GetEnemyDieWorth(const Battle &battle, int enemy, int slot, int hero)
{
    const Intent &skill = GetSkill(battle.GetEnemies()[enemy], slot);
    float worth = GetAverage(battle.GetEnemyDice(enemy, slot, hero)) * static_cast<float>(battle.GetStrikePercent(enemy, skill, skill.aim, false)) / 100.0f;
    if (skill.type == IntentType::Debuff || skill.type == IntentType::Buff)
    {
        worth += static_cast<float>(skill.value) * 2.5f;
    }
    worth += skill.twist == Twist::Lock ? lockWorth : 0.0f;
    if (skill.wide)
    {
        worth *= static_cast<float>(battle.CountHeroesAlive());
    }
    return worth;
}

static float GetTargetPower(const Battle &battle, const Card &card, int target, bool struck)
{
    int percent = 0;
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        if (battle.IsEnemyAlive(i) && (i == target || card.target == Target::AllEnemies))
        {
            percent += battle.GetEnemyPercent(i, card.hit, card.heart, struck);
        }
    }
    return static_cast<float>(percent) / 100.0f;
}

SkillGuess GuessSkill(const Battle &battle, int hero, int choice, int target, int slot)
{
    SkillGuess guess;
    const Card &card = GetCard(battle.GetChoice(hero, choice));
    const Intent &skill = GetSkill(battle.GetEnemies()[target], slot);
    guess.clashing = battle.CanTakeClash(hero, target, slot);
    bool guards = HasGuardDie(skill.type);
    int left = guess.clashing ? skill.hits : 0;
    int boost = 0;
    int others = card.target == Target::AllEnemies ? CountEnemiesAlive(battle) - 1 : 0;
    float freshPower = GetTargetPower(battle, card, target, false);
    float laterPower = GetTargetPower(battle, card, target, true);
    float power = freshPower;
    float landed = 1.0f;
    float winTotal = 0.0f;
    int clashes = 0;
    bool first = true;

    for (const Effect &effect : card.effects)
    {
        bool hits = IsHit(effect.type);
        if (hits || IsGuard(effect.type))
        {
            int bonus = boost + (first && hits ? battle.GetDieBonus(hero, target, slot, guess.clashing) : 0);
            DiceRange mine = battle.GetHeroDice(hero, effect, target, bonus);
            boost = 0;
            if (mine.high <= 0)
            {
                landed = 0.0f;
                continue;
            }
            first = first && !hits;
            float average = GetAverage(mine);
            bool clash = left > 0 && (hits || !guards);
            if (!clash)
            {
                landed = hits ? 1.0f : 0.0f;
                guess.damage += hits ? average * power : 0.0f;
                power = hits ? laterPower : power;
                bool useful = !hits && effect.type != EffectType::Evade && IsAimed(battle, hero);
                guess.saved += useful ? average * 0.7f : 0.0f;
                continue;
            }
            left--;
            clashes++;
            Odds odds = GetOdds(mine, battle.GetEnemyDice(target, slot, hero));
            float worth = GetEnemyDieWorth(battle, target, slot, hero);
            landed = odds.win;
            bool flows = hits && odds.win >= 0.5f && battle.GetPlayer().heroes[hero].character == CharacterId::Monk;
            boost += flows ? Battle::flowDie : 0;
            winTotal += odds.win;
            guess.extra += (odds.win - odds.lose) * 1.5f;
            if (guards)
            {
                guess.damage += odds.win * average * power;
                power = odds.win >= 0.5f ? laterPower : power;
                guess.extra += left == 0 ? odds.win * GetBreakWorth(battle, skill, target, hero) : 0.0f;
            }
            else if (hits)
            {
                guess.damage += odds.win * average * power;
                power = odds.win >= 0.5f ? laterPower : power;
                guess.saved += (1.0f - odds.lose) * worth;
            }
            else if (effect.type == EffectType::Evade)
            {
                float again = 1.0f;
                for (int die = 0; die <= left; die++)
                {
                    guess.saved += again * (1.0f - odds.lose) * worth;
                    again *= odds.win;
                }
                left = 0;
            }
            else
            {
                guess.saved += odds.overlap;
                guess.damage += effect.type == EffectType::Counter ? odds.win * average : 0.0f;
            }
            continue;
        }
        switch (effect.type)
        {
        case EffectType::BoostNextDie:
            boost += landed >= 0.5f ? effect.value : 0;
            break;
        case EffectType::FastBoost:
            boost += battle.IsEndHero(hero, true) ? effect.value : 0;
            break;
        case EffectType::SlowBoost:
            boost += battle.IsEndHero(hero, false) ? effect.value : 0;
            break;
        case EffectType::ApplyStatus:
        case EffectType::DoublePoison:
        case EffectType::TriggerPoison:
        case EffectType::SpreadBurn:
            guess.extra += landed * GetRiderWorth(battle, effect, target) * static_cast<float>(1 + others);
            break;
        default:
            guess.extra += GetTeamWorth(battle, effect);
            break;
        }
    }
    const Enemy &rival = battle.GetEnemies()[target];
    if (clashes > 0 && HasTrait(rival, EnemyTrait::Challenge) && rival.mark == hero)
    {
        guess.extra += challengeWorth * winTotal / static_cast<float>(clashes);
    }
    guess.winPercent = clashes > 0 ? static_cast<int>(winTotal * 100.0f / static_cast<float>(clashes) + 0.5f) : 0;
    return guess;
}

static bool IsStolen(const Battle &battle, int hero, int target, int slot)
{
    int clasher = battle.GetClasher(target, slot);
    return clasher != -1 && clasher != hero && battle.CanTakeClash(hero, target, slot);
}

static float ScoreChoice(const Battle &battle, int hero, int choice, int target, int slot, const std::vector<float> &planned)
{
    SkillGuess guess = GuessSkill(battle, hero, choice, target, slot);
    const Enemy &enemy = battle.GetEnemies()[target];
    float left = static_cast<float>(enemy.hp) - planned[target];
    float score = guess.damage;
    float spent = static_cast<float>(GetEnergyCost(GetCard(battle.GetChoice(hero, choice)))) * energyWorth;
    if (left <= 0.0f)
    {
        score *= wastedWeight;
    }
    else if (guess.damage >= left)
    {
        score = left + killBonus;
    }
    score += guess.damage * focusWeight * (1.0f - static_cast<float>(enemy.hp) / static_cast<float>(enemy.maxHp));
    score *= AddsEnemies(enemy.id) ? 1.15f : 1.0f;

    int aim = GetSkill(enemy, slot).aim;
    const HeroState &victim = battle.GetPlayer().heroes[aim];
    bool low = victim.hp * 2 < victim.maxHp;
    score += guess.saved * (low ? lowHeroWeight : savedWeight);
    return score + guess.extra - spent;
}

static float GetRisk(const Battle &battle, int hero, int choice, int target, int slot)
{
    SkillGuess guess = GuessSkill(battle, hero, choice, target, slot);
    if (choice == guardChoice || !guess.clashing || guess.winPercent >= fairPercent)
    {
        return 0.0f;
    }
    return static_cast<float>(fairPercent - guess.winPercent) * riskWeight;
}

static bool FindBestSpot(const Battle &battle, int hero, int choice, const std::vector<float> &planned, bool careful, PlannedSkill &best, float &bestScore)
{
    const std::vector<Enemy> &enemies = battle.GetEnemies();
    bool found = false;
    for (int target = 0; target < static_cast<int>(enemies.size()); target++)
    {
        for (int slot = 0; battle.IsEnemyAlive(target) && slot < CountSkills(enemies[target]); slot++)
        {
            if (!battle.CanChoose(hero, choice, target, slot) || IsStolen(battle, hero, target, slot))
            {
                continue;
            }
            float score = ScoreChoice(battle, hero, choice, target, slot, planned);
            score -= careful ? GetRisk(battle, hero, choice, target, slot) : 0.0f;
            if (score > bestScore)
            {
                bestScore = score;
                best = {choice, battle.GetChoice(hero, choice), target, slot};
                found = true;
            }
        }
    }
    return found;
}

static void PlanHero(Battle &battle, int hero, bool useSpecials, std::vector<float> &planned)
{
    int count = useSpecials ? choiceCount : firstSpecial;
    PlannedSkill best;
    float bestScore = lowestScore;
    for (int choice = 0; choice < count; choice++)
    {
        FindBestSpot(battle, hero, choice, planned, false, best, bestScore);
    }
    if (best.choice != noChoice)
    {
        battle.Choose(hero, best.choice, best.target, best.slot);
        planned[best.target] += GuessSkill(battle, hero, best.choice, best.target, best.slot).damage;
    }
}

PlannedSkill FindTarget(const Battle &battle, int hero, int choice)
{
    std::vector<float> planned(battle.GetEnemies().size(), 0.0f);
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        const PlannedSkill &plan = battle.GetPlan(i);
        if (i != hero && battle.HasPlan(i) && battle.IsEnemyAlive(plan.target))
        {
            planned[plan.target] += GuessSkill(battle, i, plan.choice, plan.target, plan.slot).damage;
        }
    }
    PlannedSkill best{choice, battle.GetChoice(hero, choice), battle.GetFirstEnemyAlive(), 0};
    float bestScore = lowestScore;
    FindBestSpot(battle, hero, choice, planned, true, best, bestScore);
    return best;
}

bool PlanChoice(Battle &battle, int hero, int choice)
{
    if (!battle.CanUse(hero, choice))
    {
        return false;
    }
    battle.ClearChoice(hero);
    PlannedSkill best = FindTarget(battle, hero, choice);
    return battle.Choose(hero, choice, best.target, best.slot);
}

static bool KeepsSpecial(const Battle &battle, int hero, bool useSpecials)
{
    return !useSpecials && battle.GetPlan(hero).choice >= firstSpecial;
}

void PlanTurn(Battle &battle, bool useSpecials)
{
    std::vector<float> planned(battle.GetEnemies().size(), 0.0f);
    std::vector<float> guessed(static_cast<std::size_t>(battle.GetHeroCount()), 0.0f);
    std::vector<int> targets(static_cast<std::size_t>(battle.GetHeroCount()), 0);
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        const PlannedSkill &plan = battle.GetPlan(hero);
        if (!KeepsSpecial(battle, hero, useSpecials))
        {
            battle.ClearChoice(hero);
        }
        else if (battle.IsEnemyAlive(plan.target))
        {
            planned[plan.target] += GuessSkill(battle, hero, plan.choice, plan.target, plan.slot).damage;
        }
    }
    for (int pass = 0; pass < planPasses; pass++)
    {
        for (int hero = 0; hero < battle.GetHeroCount(); hero++)
        {
            if (!battle.IsHeroAlive(hero) || KeepsSpecial(battle, hero, useSpecials))
            {
                continue;
            }
            battle.ClearChoice(hero);
            planned[targets[hero]] -= guessed[hero];
            std::vector<float> before = planned;
            PlanHero(battle, hero, useSpecials, planned);
            targets[hero] = std::max(0, battle.GetPlan(hero).target);
            guessed[hero] = planned[targets[hero]] - before[targets[hero]];
        }
    }
}
