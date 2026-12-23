#include <algorithm>
#include "battle.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "map/dungeonMap.h"

Enemy Battle::MakeEnemy(EnemyId id) const
{
    Enemy enemy = CreateEnemy(id);
    if (hard)
    {
        bool boss = IsBoss(id);
        enemy.maxHp = (enemy.maxHp * (boss ? hardBossHpPercent : hardEnemyHpPercent) + 99) / 100;
        enemy.hp = enemy.maxHp;
        enemy.status.strength = boss ? hardBossStrength : 0;
    }
    return enemy;
}

void Battle::StaggerCopies()
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        for (int other = 0; other < i; other++)
        {
            if (enemies[other].id == enemies[i].id)
            {
                enemies[i].step = GetNextOpening(enemies[i].id, enemies[other].step);
            }
        }
    }
}

int Battle::PickAim(const std::vector<int> &aimed)
{
    int fewest = -1;
    std::vector<int> aims;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (!IsHeroAlive(i))
        {
            continue;
        }
        if (fewest == -1 || aimed[i] < fewest)
        {
            fewest = aimed[i];
            aims.clear();
        }
        if (aimed[i] == fewest)
        {
            aims.push_back(i);
        }
    }
    return aims.empty() ? 0 : aims[RollDie({0, static_cast<int>(aims.size()) - 1})];
}

int Battle::CountWantedSkills() const
{
    int extra = 0;
    for (const Enemy &enemy : enemies)
    {
        if (enemy.hp <= 0)
        {
            continue;
        }
        int cap = GetEnemyDefinition(enemy.id).skills;
        int own = cap >= eliteSkillCap ? 1 : 0;
        if (cap >= bossSkillCap && IsBelowHalfHp(enemy))
        {
            own++;
        }
        extra = std::max(extra, own);
    }
    return std::max(leastSkills, CountHeroesAlive() + extra);
}

std::vector<int> Battle::ShareSkills() const
{
    int count = static_cast<int>(enemies.size());
    std::vector<int> skills(count, 0);
    int left = CountWantedSkills();
    for (int i = 0; i < count; i++)
    {
        if (enemies[i].hp > 0)
        {
            skills[i] = 1;
            left--;
        }
    }
    for (int i = 0; i < count; i++)
    {
        int cap = GetEnemyDefinition(enemies[i].id).skills;
        while (enemies[i].hp > 0 && left > 0 && cap >= eliteSkillCap && skills[i] < cap - 1)
        {
            skills[i]++;
            left--;
        }
    }
    for (int round = 0; round < bossSkillCap; round++)
    {
        for (int step = 0; step < count && left > 0; step++)
        {
            int i = (step + turn) % count;
            if (enemies[i].hp > 0 && skills[i] < GetEnemyDefinition(enemies[i].id).skills)
            {
                skills[i]++;
                left--;
            }
        }
    }
    return skills;
}

void Battle::ChooseEnemyIntents()
{
    int count = static_cast<int>(enemies.size());
    std::vector<int> skills = ShareSkills();
    std::vector<int> aimed(heroes.size(), 0);
    for (int i = 0; i < count; i++)
    {
        if (enemies[i].hp <= 0)
        {
            continue;
        }
        const EnemyDefinition &definition = GetEnemyDefinition(enemies[i].id);
        ChooseSkills(enemies[i], enemies, skills[i]);
        for (int slot = 0; slot < CountSkills(enemies[i]); slot++)
        {
            Intent &skill = EditSkill(enemies[i], slot);
            skill.speed = skill.slow > 0 ? RollDie({speedLow, slowSpeedHigh}) : RollDie({definition.speedLow, definition.speedHigh});
            skill.aim = PickTarget(i, slot, aimed);
            skill.done = false;
            skill.met = false;
            bool quick = HasTrait(enemies[i], EnemyTrait::QuickDraw) && skill.speed > heroes[skill.aim].speed;
            if (quick && IsAttack(skill.type))
            {
                skill.hits += quickDrawDice;
            }
            aimed[skill.aim]++;
        }
    }
}

void Battle::BreakSkill(int enemyIndex, int slot)
{
    Intent &skill = EditSkill(enemies[enemyIndex], slot);
    if (skill.hits > 0)
    {
        return;
    }
    skill.done = true;
    if (IsCharging(enemies[enemyIndex], skill))
    {
        enemies[enemyIndex].wait++;
        AddNote(enemyIndex, enemyIndex, BattleNote::Stopped);
    }
    else if (skill.type == IntentType::Charge)
    {
        enemies[enemyIndex].step++;
    }
}

void Battle::RunSkill(int enemyIndex, int slot, int hero)
{
    EditSkill(enemies[enemyIndex], slot).done = true;
    AddEvent(BattleEventType::SkillStart, enemyIndex, enemyIndex, slot);
    enemyTurn = true;
    PerformIntent(enemyIndex, slot, hero);
    enemyTurn = false;
    CheckResult();
}

int Battle::HitHero(int enemyIndex, const Intent &skill, int hero, int roll)
{
    bool pierces = skill.type == IntentType::Pierce || HasTrait(enemies[enemyIndex], EnemyTrait::Lance) || HasTrait(enemies[enemyIndex], EnemyTrait::Piercer);
    return DealTyped(enemyIndex, GetHeroActor(hero), roll, GetStrikePercent(enemyIndex, skill, hero, skill.met), pierces);
}

void Battle::MarkHero(int enemyIndex, const Intent &skill, int hero)
{
    if (skill.type == IntentType::Debuff)
    {
        ApplyStatus(enemyIndex, GetHeroActor(hero), skill.status, skill.value);
        events.back().quiet = skill.wide;
    }
    if (HasTrait(enemies[enemyIndex], EnemyTrait::Charm) && heroes[hero].morale > -moraleLimit)
    {
        heroes[hero].morale--;
        AddNote(enemyIndex, GetHeroActor(hero), BattleNote::Charmed);
    }
    if (skill.twist == Twist::Lock)
    {
        heroes[hero].locked = lockTurns;
        AddNote(enemyIndex, GetHeroActor(hero), BattleNote::Locked);
    }
}

void Battle::UseTwist(int enemyIndex, int slot)
{
    Intent &skill = EditSkill(enemies[enemyIndex], slot);
    if (skill.twist == Twist::ExtraDie && skill.extra > 0)
    {
        skill.extra--;
        skill.hits++;
    }
    if (skill.twist == Twist::Sacrifice)
    {
        SacrificeFollowers(enemyIndex);
    }
}

void Battle::LandEnemyDie(int enemyIndex, int slot, int hero, int roll)
{
    Intent skill = GetSkill(enemies[enemyIndex], slot);
    if (roll > 0 && HasTrait(enemies[enemyIndex], EnemyTrait::BlockBreaker))
    {
        BreakBlocks(enemyIndex);
    }
    skill.aim = hero;
    std::vector<int> struck = GetStruck(enemyIndex, skill, hero);
    int dealt = 0;
    for (int victim : struck)
    {
        if (IsEnemyAlive(enemyIndex))
        {
            dealt += HitHero(enemyIndex, skill, victim, roll);
        }
    }
    CheckResult();
    if (IsOver() || roll <= 0 || !IsEnemyAlive(enemyIndex))
    {
        return;
    }
    for (int victim : struck)
    {
        if (IsHeroAlive(victim))
        {
            MarkHero(enemyIndex, skill, victim);
            ApplyTraitHit(enemyIndex, victim);
        }
    }
    if (skill.type != IntentType::Drain && HasTrait(enemies[enemyIndex], EnemyTrait::Vampire))
    {
        HealEnemy(enemyIndex, enemyIndex, dealt * vampirePercent / 100);
    }
    if (skill.type == IntentType::Drain)
    {
        HealEnemy(enemyIndex, enemyIndex, dealt);
        for (int i = 0; i < static_cast<int>(enemies.size()) && skill.wide; i++)
        {
            if (i != enemyIndex)
            {
                HealEnemy(enemyIndex, i, dealt / 2);
            }
        }
    }
    if (skill.type == IntentType::Buff)
    {
        ApplyStatus(enemyIndex, enemyIndex, StatusType::Strength, skill.value);
    }
    UseTwist(enemyIndex, slot);
}

void Battle::PerformIntent(int enemyIndex, int slot, int hero)
{
    Intent intent = GetSkill(enemies[enemyIndex], slot);

    switch (intent.type)
    {
    case IntentType::Attack:
    case IntentType::Pierce:
    case IntentType::Drain:
    case IntentType::Buff:
    case IntentType::Debuff:
        for (int left = intent.hits; left > 0 && !IsOver() && IsHeroAlive(hero); left--)
        {
            int extra = GetSkill(enemies[enemyIndex], slot).extra;
            int roll = RollDie(GetEnemyDice(enemyIndex, slot, hero));
            Bleed(enemyIndex);
            if (IsOver() || !IsEnemyAlive(enemyIndex))
            {
                return;
            }
            LandEnemyDie(enemyIndex, slot, hero, roll);
            if (!IsEnemyAlive(enemyIndex))
            {
                return;
            }
            left += extra - GetSkill(enemies[enemyIndex], slot).extra;
        }
        break;
    case IntentType::Defend:
        GainBlock(enemyIndex, enemyIndex, intent.value);
        break;
    case IntentType::DefendAll:
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            if (IsEnemyAlive(i))
            {
                GainBlock(enemyIndex, i, intent.value);
            }
        }
        break;
    case IntentType::HealAll:
        if (HasTrait(enemies[enemyIndex], EnemyTrait::Healer))
        {
            HealWeakest(enemyIndex, intent.value);
            break;
        }
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            HealEnemy(enemyIndex, i, intent.value);
        }
        break;
    case IntentType::Charge:
        if (IsCharging(enemies[enemyIndex], intent))
        {
            enemies[enemyIndex].ready = true;
            AddNote(enemyIndex, enemyIndex, BattleNote::Charging);
        }
        break;
    case IntentType::Summon:
        RaiseEnemies(enemyIndex, intent);
        break;
    case IntentType::Explode:
        for (int victim : GetStruck(enemyIndex, intent, hero))
        {
            DealTyped(enemyIndex, GetHeroActor(victim), RollDie(GetEnemyDice(enemyIndex, slot, victim)), GetHeroPercent(victim, intent.hit, intent.heart));
        }
        LoseHp(enemyIndex, enemies[enemyIndex].hp);
        break;
    }
}

void Battle::HealEnemy(int healer, int enemyIndex, int amount)
{
    Enemy &enemy = enemies[enemyIndex];
    int hpBefore = enemy.hp;
    if (hpBefore == 0 || amount <= 0)
    {
        return;
    }

    enemy.hp = std::min(enemy.hp + amount, enemy.maxHp);
    AddEvent(BattleEventType::Heal, healer, enemyIndex, enemy.hp - hpBefore);
}

int Battle::SummonEnemy(int summoner)
{
    Enemy summoned = MakeEnemy(GetEnemyDefinition(enemies[summoner].id).summon);
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp == 0)
        {
            enemies[i] = summoned;
            AddEvent(BattleEventType::Summon, summoner, i, 0);
            return i;
        }
    }

    if (static_cast<int>(enemies.size()) < maxEnemies)
    {
        enemies.push_back(summoned);
        AddEvent(BattleEventType::Summon, summoner, static_cast<int>(enemies.size()) - 1, 0);
        return static_cast<int>(enemies.size()) - 1;
    }
    return -1;
}

void Battle::RaiseEnemies(int summoner, const Intent &skill)
{
    for (int i = 0; i < skill.value; i++)
    {
        SummonEnemy(summoner);
    }
    if (!HasTrait(enemies[summoner], EnemyTrait::Graves))
    {
        return;
    }
    int graves = skill.twist == Twist::RaiseAll ? enemies[summoner].stack : std::min(1, enemies[summoner].stack);
    for (int i = 0; i < graves; i++)
    {
        int raised = SummonEnemy(summoner);
        if (raised == -1)
        {
            return;
        }
        enemies[summoner].stack--;
        if (skill.twist != Twist::RaiseAll)
        {
            enemies[raised].risen = true;
            enemies[raised].hp = enemies[raised].maxHp * raisedHpPercent / 100;
            events.back().hpAfter = enemies[raised].hp;
        }
    }
}

void Battle::KillSummonedEnemies(int summoner)
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp > 0)
        {
            enemies[i].hp = 0;
            AddEvent(BattleEventType::Death, summoner, i, 0);
        }
    }
}

void Battle::SplitEnemy(int enemyIndex)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemies[enemyIndex].id);
    int count = definition.splitCount;
    EnemyId child = definition.splitInto;
    for (int i = 0; i < count; i++)
    {
        int slot = PlaceEnemy(enemyIndex, child);
        if (slot != -1)
        {
            AddEvent(BattleEventType::Split, enemyIndex, slot, 0);
        }
    }
}

int Battle::PlaceEnemy(int preferredSlot, EnemyId id)
{
    Enemy placed = MakeEnemy(id);
    if (!enemyTurn)
    {
        ChooseNextIntent(placed, enemies);
    }
    if (enemies[preferredSlot].hp == 0)
    {
        enemies[preferredSlot] = placed;
        return preferredSlot;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp == 0 && !AddsEnemies(enemies[i].id))
        {
            enemies[i] = placed;
            return i;
        }
    }
    if (static_cast<int>(enemies.size()) < maxEnemies)
    {
        enemies.push_back(placed);
        return static_cast<int>(enemies.size()) - 1;
    }
    return -1;
}
