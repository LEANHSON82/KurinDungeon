#include <algorithm>
#include "battle.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"

int Battle::CountFollowers(int enemyIndex) const
{
    int count = 0;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        count += i != enemyIndex && IsEnemyAlive(i) ? 1 : 0;
    }
    return count;
}

int Battle::GetEnemyPercent(int enemyIndex, HitType hit, Heart heart) const
{
    int percent = GetTypePercent(enemies[enemyIndex].id, hit, heart);
    bool guarded = HasTrait(enemies[enemyIndex], EnemyTrait::Followers) && CountFollowers(enemyIndex) > 0;
    return guarded ? percent * followerPercent / 100 : percent;
}

int Battle::GetTraitDie(int enemyIndex, const Intent &skill, int hero) const
{
    const Enemy &enemy = enemies[enemyIndex];
    const HeroState &victim = player.heroes[hero];
    int bonus = 0;
    if (HasTrait(enemy, EnemyTrait::Headsman) && victim.hp * 2 <= victim.maxHp)
    {
        bonus += headsmanDie;
    }
    if (HasTrait(enemy, EnemyTrait::Momentum))
    {
        bonus += enemy.stack * (skill.twist == Twist::SpendMomentum ? momentumSpent : momentumDie);
    }
    if (skill.twist == Twist::Sacrifice)
    {
        bonus += CountFollowers(enemyIndex) * sacrificeDie;
    }
    return bonus;
}

void Battle::AddNote(int source, int target, BattleNote note)
{
    AddEvent(BattleEventType::Note, source, target, static_cast<int>(note));
}

void Battle::ApplyQuietly(int source, int target, StatusType type, int amount)
{
    ApplyStatus(source, target, type, amount);
    events.back().quiet = true;
}

void Battle::BurnTeam(int enemyIndex, int amount)
{
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (IsHeroAlive(i))
        {
            ApplyQuietly(enemyIndex, GetHeroActor(i), StatusType::Burn, amount);
        }
    }
}

void Battle::NoteClash(int enemyIndex, int hero, int mine, int theirs)
{
    Enemy &enemy = enemies[enemyIndex];
    enemy.markMet = enemy.markMet || hero == enemy.mark;
    if (mine <= theirs)
    {
        return;
    }
    enemy.lostClash = true;
    enemy.markWon = enemy.markWon || hero == enemy.mark;
    if (!counted)
    {
        counted = true;
        clashesWon++;
    }
}

void Battle::HeatCore(int enemyIndex, Heart heart)
{
    Enemy &enemy = enemies[enemyIndex];
    if (!HasTrait(enemy, EnemyTrait::HotCore) || enemy.hp <= 0)
    {
        return;
    }
    bool cools = heart == GetFearedHeart(GetEnemyDefinition(enemy.id).heart);
    enemy.stack = std::clamp(enemy.stack + (cools ? -1 : 1), 0, coreLimit);
}

void Battle::LeaveGrave(int enemyIndex, bool crushed)
{
    for (int i = 0; i < static_cast<int>(enemies.size()) && !crushed; i++)
    {
        if (i != enemyIndex && IsEnemyAlive(i) && HasTrait(enemies[i], EnemyTrait::Graves) && enemies[i].stack < mostGraves)
        {
            enemies[i].stack++;
            AddNote(i, i, BattleNote::Grave);
        }
    }
}

void Battle::BreakBlocks(int enemyIndex)
{
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (heroes[i].block > 0)
        {
            heroes[i].block = 0;
            AddNote(enemyIndex, GetHeroActor(i), BattleNote::BlockBroken);
        }
    }
}

void Battle::SacrificeFollowers(int enemyIndex)
{
    int count = CountFollowers(enemyIndex);
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (i != enemyIndex && IsEnemyAlive(i))
        {
            enemies[i].hp = 0;
            AddEvent(BattleEventType::Death, enemyIndex, i, 0);
        }
    }
    HealEnemy(enemyIndex, enemyIndex, count * sacrificeHeal);
}

void Battle::JudgeChallenge(int enemyIndex)
{
    Enemy &enemy = enemies[enemyIndex];
    if (enemy.markWon)
    {
        enemy.status.strength = std::max(0, enemy.status.strength - challengeLoss);
        AddNote(enemyIndex, enemyIndex, BattleNote::Weaker);
    }
    else if (!enemy.markMet && IsHeroAlive(enemy.mark))
    {
        enemy.status.strength += challengeGain;
        AddNote(enemyIndex, enemyIndex, BattleNote::Stronger);
    }
}

void Battle::EndTrait(int enemyIndex)
{
    Enemy &enemy = enemies[enemyIndex];
    switch (GetEnemyDefinition(enemy.id).trait)
    {
    case EnemyTrait::Challenge:
        JudgeChallenge(enemyIndex);
        break;
    case EnemyTrait::HotFloor:
        if (enemy.stack >= floorTurns)
        {
            bool cooled = clashesWon >= floorWins;
            AddNote(enemyIndex, enemyIndex, cooled ? BattleNote::FloorCools : BattleNote::FloorBurns);
            if (!cooled)
            {
                BurnTeam(enemyIndex, floorBurn);
            }
            enemy.stack = 0;
        }
        break;
    case EnemyTrait::Momentum:
        enemy.stack = enemy.lostClash || enemy.intent.special ? 0 : std::min(mostMomentum, enemy.stack + 1);
        break;
    case EnemyTrait::Frenzy:
        enemy.status.strength += frenzyStrength;
        AddNote(enemyIndex, enemyIndex, BattleNote::Stronger);
        break;
    case EnemyTrait::HotCore:
        if (enemy.stack >= coreLimit)
        {
            enemy.stack = 0;
            AddNote(enemyIndex, enemyIndex, BattleNote::CoreErupts);
            BurnTeam(enemyIndex, coreBurn);
        }
        break;
    default:
        break;
    }
}

void Battle::BeginTrait(int enemyIndex)
{
    Enemy &enemy = enemies[enemyIndex];
    enemy.lostClash = false;
    enemy.markMet = false;
    enemy.markWon = false;
    switch (GetEnemyDefinition(enemy.id).trait)
    {
    case EnemyTrait::HotFloor:
        enemy.stack++;
        break;
    case EnemyTrait::Challenge:
        enemy.mark = PickAim(std::vector<int>(heroes.size(), 0));
        break;
    case EnemyTrait::Stances:
        if (enemy.stack >= stanceTurns)
        {
            enemy.stack = 0;
            enemy.step = 0;
            enemy.stance = !enemy.stance;
            AddNote(enemyIndex, enemyIndex, enemy.stance ? BattleNote::BearStance : BattleNote::PounceStance);
        }
        enemy.stack++;
        if (enemy.stance)
        {
            GainBlock(enemyIndex, enemyIndex, stanceBlock);
        }
        break;
    default:
        break;
    }
}

void Battle::EndTraits()
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i))
        {
            EndTrait(i);
        }
    }
}

void Battle::BeginTraits()
{
    clashesWon = 0;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i))
        {
            BeginTrait(i);
        }
    }
}
