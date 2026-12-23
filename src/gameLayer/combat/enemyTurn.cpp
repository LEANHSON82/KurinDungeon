#include <algorithm>
#include "battle.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "map/dungeonMap.h"

Enemy Battle::MakeEnemy(EnemyId id) const
{
    Enemy enemy = CreateEnemy(id);
    const int teamHpPercent[maxTeamSize] = {40, 70, 100, 130, 160};
    int teamSize = std::clamp(static_cast<int>(player.heroes.size()), 1, maxTeamSize);
    enemy.maxHp = (enemy.maxHp * teamHpPercent[teamSize - 1] + 99) / 100;
    enemy.hp = enemy.maxHp;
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
            skill.aim = PickAim(aimed);
            skill.done = false;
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
    if (skill.type == IntentType::Charge)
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

void Battle::LandEnemyDie(int enemyIndex, int slot, int hero, int roll)
{
    Intent skill = GetSkill(enemies[enemyIndex], slot);
    int target = GetHeroActor(hero);
    int dealt = DealRoll(enemyIndex, target, roll, skill.type == IntentType::Pierce);
    CheckResult();
    if (IsOver() || roll <= 0 || !IsEnemyAlive(enemyIndex))
    {
        return;
    }
    if (skill.type == IntentType::Drain)
    {
        HealEnemy(enemyIndex, enemyIndex, dealt);
    }
    if (skill.type == IntentType::Debuff && IsHeroAlive(hero))
    {
        ApplyStatus(enemyIndex, target, skill.status, skill.value);
    }
    if (skill.type == IntentType::Buff)
    {
        ApplyStatus(enemyIndex, enemyIndex, StatusType::Strength, skill.value);
    }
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
        for (int hit = 0; hit < intent.hits && !IsOver() && IsHeroAlive(hero); hit++)
        {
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
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            HealEnemy(enemyIndex, i, intent.value);
        }
        break;
    case IntentType::Charge:
        break;
    case IntentType::Summon:
        for (int i = 0; i < intent.value; i++)
        {
            SummonEnemy(enemyIndex);
        }
        break;
    case IntentType::Explode:
        DealRoll(enemyIndex, GetHeroActor(hero), RollDie(GetEnemyDice(enemyIndex, slot, hero)));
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

void Battle::SummonEnemy(int summoner)
{
    Enemy summoned = MakeEnemy(GetEnemyDefinition(enemies[summoner].id).summon);
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp == 0)
        {
            enemies[i] = summoned;
            AddEvent(BattleEventType::Summon, summoner, i, 0);
            return;
        }
    }

    if (static_cast<int>(enemies.size()) < maxEnemies)
    {
        enemies.push_back(summoned);
        AddEvent(BattleEventType::Summon, summoner, static_cast<int>(enemies.size()) - 1, 0);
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
