#include <algorithm>
#include "battle.h"
#include "characters/characterDatabase.h"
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

int Battle::GetEnemyPercent(int enemyIndex, HitType hit, Heart heart, bool struck) const
{
    int percent = GetTypePercent(enemies[enemyIndex].id, hit, heart);
    bool guarded = HasTrait(enemies[enemyIndex], EnemyTrait::Followers) && CountFollowers(enemyIndex) > 0;
    percent = guarded ? percent * followerPercent / 100 : percent;
    percent = IsShielded(enemyIndex) ? percent * bulwarkPercent / 100 : percent;
    bool plated = HasTrait(enemies[enemyIndex], EnemyTrait::Plated) && !struck;
    return plated ? percent * platedPercent / 100 : percent;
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
    if (HasTrait(enemy, EnemyTrait::Pack))
    {
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            bonus += i != enemyIndex && IsEnemyAlive(i) && enemies[i].id == enemy.id ? packDie : 0;
        }
    }
    if (HasTrait(enemy, EnemyTrait::Swift) && heroes[hero].speed < skill.speed)
    {
        bonus += swiftDie;
    }
    if (HasTrait(enemy, EnemyTrait::Casting))
    {
        bonus += enemy.stack * castingDie;
    }
    bonus += CountOrders(enemyIndex) * orderDie;
    bool bitten = heroes[hero].bitten != -1 && heroes[hero].bitten != enemyIndex;
    if (HasTrait(enemy, EnemyTrait::PackHunt) && bitten)
    {
        bonus += packHuntDie;
    }
    return bonus;
}

int Battle::CountOrders(int enemyIndex) const
{
    int count = 0;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        bool commands = i != enemyIndex && IsEnemyAlive(i) && HasTrait(enemies[i], EnemyTrait::Orders);
        count += commands && enemies[i].stack == attackOrder ? 1 : 0;
    }
    return count;
}

void Battle::GiveOrder(int enemyIndex, bool stopped)
{
    enemies[enemyIndex].stack = turn % 2 == 1 ? attackOrder : shieldOrder;
    if (stopped)
    {
        enemies[enemyIndex].stack = 0;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[enemyIndex].stack == shieldOrder && IsEnemyAlive(i))
        {
            GainBlock(enemyIndex, i, orderBlock);
        }
    }
}

void Battle::DropPiece(int enemyIndex)
{
    const Enemy &enemy = enemies[enemyIndex];
    int lost = (enemy.maxHp - enemy.hp) * 100 / enemy.maxHp;
    if (enemy.stack < lost / shedPercent)
    {
        enemies[enemyIndex].stack++;
        SummonEnemy(enemyIndex);
    }
}

bool Battle::IsShielded(int enemyIndex) const
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (i != enemyIndex && IsEnemyAlive(i) && enemies[i].block > 0 && HasTrait(enemies[i], EnemyTrait::Bulwark))
        {
            return true;
        }
    }
    return false;
}

int Battle::GetNeighbour(int hero) const
{
    for (int i = hero + 1; i < GetHeroCount(); i++)
    {
        if (IsHeroAlive(i))
        {
            return i;
        }
    }
    for (int i = hero - 1; i >= 0; i--)
    {
        if (IsHeroAlive(i))
        {
            return i;
        }
    }
    return -1;
}

int Battle::GetReach(int enemyIndex, const Intent &skill, int hero) const
{
    if (skill.wide || skill.aim == hero)
    {
        return 100;
    }
    bool skewers = HasTrait(enemies[enemyIndex], EnemyTrait::Skewer) && IsAttack(skill.type);
    return skewers && GetNeighbour(skill.aim) == hero ? skewerPercent : 0;
}

int Battle::GetStrikePercent(int enemyIndex, const Intent &skill, int hero, bool met) const
{
    int percent = GetHeroPercent(hero, skill.hit, skill.heart) * GetReach(enemyIndex, skill, hero) / 100;
    if (HasTrait(enemies[enemyIndex], EnemyTrait::Sniper) && !met && IsAttack(skill.type))
    {
        percent = percent * sniperPercent / 100;
    }
    if (HasTrait(enemies[enemyIndex], EnemyTrait::Kindler) && heroes[hero].status.burn > 0)
    {
        percent = percent * kindlerPercent / 100;
    }
    return percent;
}

std::vector<int> Battle::GetStruck(int enemyIndex, const Intent &skill, int hero) const
{
    std::vector<int> struck{hero};
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (i != hero && IsHeroAlive(i) && GetReach(enemyIndex, skill, i) > 0)
        {
            struck.push_back(i);
        }
    }
    return struck;
}

int Battle::FindWeakHero(bool slowest) const
{
    int best = -1;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (!IsHeroAlive(i))
        {
            continue;
        }
        bool weaker = best == -1 || (slowest ? heroes[i].speed < heroes[best].speed : player.heroes[i].hp < player.heroes[best].hp);
        best = weaker ? i : best;
    }
    return std::max(0, best);
}

int Battle::FindMarked() const
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i) && HasTrait(enemies[i], EnemyTrait::Marker) && IsHeroAlive(enemies[i].mark))
        {
            return enemies[i].mark;
        }
    }
    return -1;
}

int Battle::PickTarget(int enemyIndex, int slot, const std::vector<int> &aimed)
{
    int aim = PickAim(aimed);
    if (slot > 0)
    {
        return aim;
    }
    switch (GetEnemyDefinition(enemies[enemyIndex].id).trait)
    {
    case EnemyTrait::Challenge:
        return enemies[enemyIndex].mark;
    case EnemyTrait::Hunter:
        return FindWeakHero(false);
    case EnemyTrait::Ambusher:
        return FindWeakHero(true);
    default:
        break;
    }
    int marked = FindMarked();
    return marked != -1 ? marked : aim;
}

void Battle::HealWeakest(int healer, int amount)
{
    int weakest = -1;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        bool hurt = i != healer && IsEnemyAlive(i) && enemies[i].hp < enemies[i].maxHp;
        if (hurt && (weakest == -1 || enemies[i].hp < enemies[weakest].hp))
        {
            weakest = i;
        }
    }
    if (weakest != -1)
    {
        HealEnemy(healer, weakest, amount);
    }
}

void Battle::WinEnemyClash(int enemyIndex)
{
    Enemy &enemy = enemies[enemyIndex];
    if (enemy.wonClash)
    {
        return;
    }
    enemy.wonClash = true;
    if (HasTrait(enemy, EnemyTrait::Brawler))
    {
        enemy.status.strength += brawlerStrength;
        AddNote(enemyIndex, enemyIndex, BattleNote::Stronger);
    }
    if (HasTrait(enemy, EnemyTrait::Thief) && energy > 0)
    {
        energy -= thiefEnergy;
        AddNote(enemyIndex, enemyIndex, BattleNote::EnergyStolen);
    }
}

void Battle::BurnAttacker(int enemyIndex)
{
    bool melee = GetCharacter(player.heroes[actor].character).shot == ShotId::None;
    if (scorched || !melee || !HasTrait(enemies[enemyIndex], EnemyTrait::MoltenSkin))
    {
        return;
    }
    scorched = true;
    ApplyQuietly(enemyIndex, GetHeroActor(actor), StatusType::Burn, moltenBurn);
}

void Battle::ApplyTraitHit(int enemyIndex, int hero)
{
    enemies[enemyIndex].hitHero = true;
    if (HasTrait(enemies[enemyIndex], EnemyTrait::Ambusher))
    {
        ApplyQuietly(enemyIndex, GetHeroActor(hero), StatusType::Poison, ambusherPoison);
    }
    if (HasTrait(enemies[enemyIndex], EnemyTrait::Lash) && heroes[hero].slowed == 0)
    {
        heroes[hero].slowed = lashSlow;
        AddNote(enemyIndex, GetHeroActor(hero), BattleNote::Slowed);
    }
    if (HasTrait(enemies[enemyIndex], EnemyTrait::PackHunt) && heroes[hero].bitten == -1)
    {
        heroes[hero].bitten = enemyIndex;
    }
}

bool Battle::TryRise(int target)
{
    if (IsHero(target) || crushing || enemies[target].risen || !HasTrait(enemies[target], EnemyTrait::Rises))
    {
        return false;
    }
    enemies[target].risen = true;
    enemies[target].hp = std::max(1, enemies[target].maxHp * riseHpPercent / 100);
    AddNote(target, target, BattleNote::Rises);
    return true;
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
    if (mine < theirs)
    {
        WinEnemyClash(enemyIndex);
    }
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
    case EnemyTrait::Shedding:
        DropPiece(enemyIndex);
        break;
    case EnemyTrait::Casting:
        enemy.stack = enemy.lostClash ? 0 : 1;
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
    enemy.wonClash = false;
    bool stopped = turn > 1 && !enemy.hitHero;
    enemy.hitHero = false;
    enemy.struck = false;
    switch (GetEnemyDefinition(enemy.id).trait)
    {
    case EnemyTrait::HotFloor:
        enemy.stack++;
        break;
    case EnemyTrait::Orders:
        GiveOrder(enemyIndex, stopped);
        break;
    case EnemyTrait::Bulwark:
        GainBlock(enemyIndex, enemyIndex, bulwarkBlock);
        break;
    case EnemyTrait::Protector:
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            if (i != enemyIndex && IsEnemyAlive(i))
            {
                GainBlock(enemyIndex, i, protectorBlock);
            }
        }
        break;
    case EnemyTrait::Marker:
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
    for (HeroFighter &hero : heroes)
    {
        hero.bitten = -1;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i))
        {
            BeginTrait(i);
        }
    }
}
