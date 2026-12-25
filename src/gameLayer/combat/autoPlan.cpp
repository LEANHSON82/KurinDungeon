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
const float energyTheftWorth = 4.0f;
const float hinderWorth = 2.0f;
const float stopPart = 0.6f;
const float leastStop = 14.0f;
const float likelyChance = 0.5f;
const float spareGuardWeight = 0.7f;
const float energyChance = 1.5f;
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

static float GetTwistWorth(Twist twist)
{
    switch (twist)
    {
    case Twist::Lock:
        return lockWorth;
    case Twist::StealEnergy:
        return energyTheftWorth;
    case Twist::Slow:
    case Twist::Scare:
        return hinderWorth;
    default:
        break;
    }
    return 0.0f;
}

static float GetEnemyDieWorth(const Battle &battle, int enemy, int slot, int hero)
{
    const Intent &skill = GetSkill(battle.GetEnemies()[enemy], slot);
    float worth = GetAverage(battle.GetEnemyDice(enemy, slot, hero)) * static_cast<float>(battle.GetStrikePercent(enemy, skill, skill.aim, false)) / 100.0f;
    if (skill.type == IntentType::Debuff || skill.type == IntentType::Buff)
    {
        worth += static_cast<float>(skill.value) * 2.5f;
    }
    worth += GetTwistWorth(skill.twist);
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

struct SkillTrial
{
    const Battle &battle;
    const Card &card;
    int hero = 0;
    int target = 0;
    int slot = 0;
    bool guarded = false;
    bool first = true;
    int left = 0;
    int boost = 0;
    int clashes = 0;
    float landed = 1.0f;
    float power = 1.0f;
    float laterPower = 1.0f;
    float winTotal = 0.0f;
    SkillGuess guess = {};
};

static void GuessFreeDie(SkillTrial &trial, const Effect &effect, float average)
{
    if (IsHit(effect.type))
    {
        trial.landed = 1.0f;
        trial.guess.damage += average * trial.power;
        trial.power = trial.laterPower;
        return;
    }
    trial.landed = 0.0f;
    if (effect.type != EffectType::Evade && IsAimed(trial.battle, trial.hero))
    {
        trial.guess.saved += average * spareGuardWeight;
    }
}

static void GuessHitClash(SkillTrial &trial, Odds odds, float average, float worth)
{
    bool likely = odds.win >= likelyChance;
    trial.guess.damage += odds.win * average * trial.power;
    trial.power = likely ? trial.laterPower : trial.power;
    if (likely && trial.battle.GetPlayer().heroes[trial.hero].character == CharacterId::Monk)
    {
        trial.boost += Battle::flowDie;
    }
    if (!trial.guarded)
    {
        trial.guess.saved += (1.0f - odds.lose) * worth;
    }
    else if (trial.left == 0)
    {
        const Intent &skill = GetSkill(trial.battle.GetEnemies()[trial.target], trial.slot);
        trial.guess.extra += odds.win * GetBreakWorth(trial.battle, skill, trial.target, trial.hero);
    }
}

static void GuessEvadeClash(SkillTrial &trial, Odds odds, float worth)
{
    float again = 1.0f;
    for (int die = 0; die <= trial.left; die++)
    {
        trial.guess.saved += again * (1.0f - odds.lose) * worth;
        again *= odds.win;
    }
    trial.left = 0;
}

static void GuessClash(SkillTrial &trial, const Effect &effect, DiceRange mine)
{
    float average = GetAverage(mine);
    Odds odds = GetOdds(mine, trial.battle.GetEnemyDice(trial.target, trial.slot, trial.hero));
    float worth = GetEnemyDieWorth(trial.battle, trial.target, trial.slot, trial.hero);
    trial.left--;
    trial.clashes++;
    trial.landed = odds.win;
    trial.winTotal += odds.win;
    trial.guess.extra += (odds.win - odds.lose) * energyChance;
    if (IsHit(effect.type))
    {
        GuessHitClash(trial, odds, average, worth);
    }
    else if (effect.type == EffectType::Evade)
    {
        GuessEvadeClash(trial, odds, worth);
    }
    else
    {
        trial.guess.saved += odds.overlap;
        trial.guess.damage += effect.type == EffectType::Counter ? odds.win * average : 0.0f;
    }
}

static void GuessDie(SkillTrial &trial, const Effect &effect)
{
    bool hits = IsHit(effect.type);
    int opening = trial.first && hits ? trial.battle.GetDieBonus(trial.hero, trial.target, trial.slot, trial.guess.clashing) : 0;
    DiceRange mine = trial.battle.GetHeroDice(trial.hero, effect, trial.target, trial.boost + opening);
    trial.boost = 0;
    if (mine.high <= 0)
    {
        trial.landed = 0.0f;
        return;
    }
    trial.first = trial.first && !hits;
    if (trial.left > 0 && (hits || !trial.guarded))
    {
        GuessClash(trial, effect, mine);
        return;
    }
    GuessFreeDie(trial, effect, GetAverage(mine));
}

static void GuessRider(SkillTrial &trial, const Effect &effect)
{
    int victims = trial.card.target == Target::AllEnemies ? CountEnemiesAlive(trial.battle) : 1;
    switch (effect.type)
    {
    case EffectType::BoostNextDie:
        trial.boost += trial.landed >= likelyChance ? effect.value : 0;
        break;
    case EffectType::FastBoost:
        trial.boost += trial.battle.IsEndHero(trial.hero, true) ? effect.value : 0;
        break;
    case EffectType::SlowBoost:
        trial.boost += trial.battle.IsEndHero(trial.hero, false) ? effect.value : 0;
        break;
    case EffectType::ApplyStatus:
    case EffectType::DoublePoison:
    case EffectType::TriggerPoison:
    case EffectType::SpreadBurn:
        trial.guess.extra += trial.landed * GetRiderWorth(trial.battle, effect, trial.target) * static_cast<float>(victims);
        break;
    default:
        trial.guess.extra += GetTeamWorth(trial.battle, effect);
        break;
    }
}

SkillGuess GuessSkill(const Battle &battle, int hero, int choice, int target, int slot)
{
    const Card &card = GetCard(battle.GetChoice(hero, choice));
    const Enemy &rival = battle.GetEnemies()[target];
    const Intent &skill = GetSkill(rival, slot);
    SkillTrial trial{battle, card, hero, target, slot};
    trial.guess.clashing = battle.CanTakeClash(hero, target, slot);
    trial.guarded = HasGuardDie(skill.type);
    trial.left = trial.guess.clashing ? skill.hits : 0;
    trial.power = GetTargetPower(battle, card, target, false);
    trial.laterPower = GetTargetPower(battle, card, target, true);

    for (const Effect &effect : card.effects)
    {
        if (IsHit(effect.type) || IsGuard(effect.type))
        {
            GuessDie(trial, effect);
        }
        else
        {
            GuessRider(trial, effect);
        }
    }
    if (trial.clashes == 0)
    {
        return trial.guess;
    }
    float winChance = trial.winTotal / static_cast<float>(trial.clashes);
    bool challenged = HasTrait(rival, EnemyTrait::Challenge) && rival.mark == hero;
    trial.guess.extra += challenged ? challengeWorth * winChance : 0.0f;
    trial.guess.winPercent = static_cast<int>(winChance * 100.0f + 0.5f);
    return trial.guess;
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

static void FindBestSpot(const Battle &battle, int hero, int choice, const std::vector<float> &planned, bool canSteal, PlannedSkill &best, float &bestScore)
{
    const std::vector<Enemy> &enemies = battle.GetEnemies();
    for (int target = 0; target < static_cast<int>(enemies.size()); target++)
    {
        for (int slot = 0; battle.IsEnemyAlive(target) && slot < CountSkills(enemies[target]); slot++)
        {
            if (!battle.CanChoose(hero, choice, target, slot) || (!canSteal && IsStolen(battle, hero, target, slot)))
            {
                continue;
            }
            float score = ScoreChoice(battle, hero, choice, target, slot, planned);
            if (score > bestScore)
            {
                bestScore = score;
                best = {choice, battle.GetChoice(hero, choice), target, slot};
            }
        }
    }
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
    for (int choice = 0; choice < count && best.choice == noChoice; choice++)
    {
        FindBestSpot(battle, hero, choice, planned, true, best, bestScore);
    }
    if (best.choice != noChoice)
    {
        battle.Choose(hero, best.choice, best.target, best.slot);
        planned[best.target] += GuessSkill(battle, hero, best.choice, best.target, best.slot).damage;
    }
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
