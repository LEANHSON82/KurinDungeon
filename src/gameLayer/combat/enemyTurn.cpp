#include <algorithm>
#include "battle.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "map/dungeonMap.h"

Enemy Battle::MakeEnemy(EnemyId id) const
{
    Enemy enemy = CreateEnemy(id);
    const int teamHpPercent[speedSlots] = {soloEnemyHpPercent, pairEnemyHpPercent, trioEnemyHpPercent};
    enemy.maxHp = (enemy.maxHp * teamHpPercent[std::min(teamSize, speedSlots) - 1] + 99) / 100;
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

void Battle::ChooseEnemyIntents()
{
    int count = static_cast<int>(enemies.size());
    std::vector<int> skills(count, 0);
    int left = skillsPerTurn;
    for (int i = 0; i < count; i++)
    {
        if (enemies[i].hp > 0)
        {
            skills[i] = 1;
            left--;
        }
    }
    for (int round = 0; round < skillsPerTurn; round++)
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
    for (int i = 0; i < count; i++)
    {
        if (enemies[i].hp > 0)
        {
            ChooseSkills(enemies[i], enemies, skills[i]);
        }
        for (int slot = 0; slot < CountSkills(enemies[i]) && enemies[i].hp > 0; slot++)
        {
            Intent &skill = EditSkill(enemies[i], slot);
            const EnemyDefinition &definition = GetEnemyDefinition(enemies[i].id);
            skill.speed = skill.slow > 0 ? RollDie({speedLow, slowSpeedHigh}) : RollDie({definition.speedLow, definition.speedHigh});
            std::vector<int> aims;
            for (int mine = 0; mine < CountSpeedSlots(); mine++)
            {
                bool taken = false;
                for (int other = 0; other < slot; other++)
                {
                    taken = taken || GetSkill(enemies[i], other).aim == mine;
                }
                if (IsHeroAlive(GetSlotHero(mine)) && !taken)
                {
                    aims.push_back(mine);
                }
            }
            for (int mine = 0; mine < CountSpeedSlots() && aims.empty(); mine++)
            {
                if (IsHeroAlive(GetSlotHero(mine)))
                {
                    aims.push_back(mine);
                }
            }
            skill.aim = aims.empty() ? 0 : aims[RollDie({0, static_cast<int>(aims.size()) - 1})];
            skill.done = false;
        }
    }
}

void Battle::RunSkill(int enemyIndex, int slot)
{
    EditSkill(enemies[enemyIndex], slot).done = true;
    AddEvent(BattleEventType::SkillStart, enemyIndex, enemyIndex, slot);
    int wasTarget = targetHero;
    targetHero = GetSkillHero(enemyIndex, slot);
    enemyTurn = true;
    PerformIntent(enemyIndex, slot);
    enemyTurn = false;
    targetHero = wasTarget;
    CheckResult();
}

void Battle::FinishEnemies()
{
    for (int i = 0; i < static_cast<int>(enemies.size()) && !IsOver(); i++)
    {
        enemies[i].block = 0;
        if (IsEnemyAlive(i))
        {
            TakeDamageOverTime(i);
            CheckResult();
        }
    }
}

void Battle::PerformIntent(int enemyIndex, int slot)
{
    Intent intent = GetSkill(enemies[enemyIndex], slot);

    switch (intent.type)
    {
    case IntentType::Attack:
    case IntentType::Pierce:
        for (int hit = 0; hit < intent.hits && IsEnemyAlive(enemyIndex); hit++)
        {
            HitPlayer(enemyIndex, intent.value, intent.type == IntentType::Pierce);
        }
        break;
    case IntentType::Drain:
        if (intent.hits > 0)
        {
            HealEnemy(enemyIndex, enemyIndex, HitPlayer(enemyIndex, intent.value));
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
    case IntentType::Buff:
        if (intent.hits > 0)
        {
            LandEnemyDie(enemyIndex, slot, FaceHeldDice(enemyIndex, RollDie(GetEnemyDice(enemyIndex, slot))));
        }
        break;
    case IntentType::Debuff:
        if (intent.hits > 0)
        {
            LandEnemyDie(enemyIndex, slot, FaceHeldDice(enemyIndex, RollDie(GetEnemyDice(enemyIndex, slot))));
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
        DealDamage(enemyIndex, GetHeroActor(GetSkillHero(enemyIndex, slot)), intent.value);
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
    if (static_cast<int>(enemies.size()) < enemySlots)
    {
        enemies.push_back(placed);
        return static_cast<int>(enemies.size()) - 1;
    }
    return -1;
}
