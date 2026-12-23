#include "enemy.h"
#include "enemyDatabase.h"

Enemy CreateEnemy(EnemyId id)
{
    const EnemyDefinition &definition = GetEnemyDefinition(id);
    Enemy enemy;
    enemy.id = id;
    enemy.maxHp = definition.maxHp;
    enemy.hp = definition.maxHp;
    enemy.status.thorns = definition.thorns;
    return enemy;
}

int CountSkills(const Enemy &enemy)
{
    return 1 + static_cast<int>(enemy.more.size());
}

const Intent &GetSkill(const Enemy &enemy, int skill)
{
    return skill <= 0 ? enemy.intent : enemy.more[skill - 1];
}

Intent &EditSkill(Enemy &enemy, int skill)
{
    return skill <= 0 ? enemy.intent : enemy.more[skill - 1];
}

bool IsAttack(IntentType type)
{
    return type == IntentType::Attack || type == IntentType::Pierce || type == IntentType::Drain || type == IntentType::Explode;
}

bool HasAttackDice(IntentType type)
{
    return type == IntentType::Attack || type == IntentType::Pierce || type == IntentType::Drain || type == IntentType::Buff || type == IntentType::Debuff;
}

bool HasGuardDie(IntentType type)
{
    return type == IntentType::Defend || type == IntentType::DefendAll || type == IntentType::HealAll || type == IntentType::Charge || type == IntentType::Summon;
}

int GetDieBase(const Intent &intent)
{
    return IsAttack(intent.type) ? intent.value : intent.die;
}

const char *GetIntentName(IntentType type)
{
    switch (type)
    {
    case IntentType::Attack:
        return "Attack";
    case IntentType::Pierce:
        return "Pierce";
    case IntentType::Drain:
        return "Drain";
    case IntentType::Defend:
        return "Defend";
    case IntentType::DefendAll:
        return "DefendAll";
    case IntentType::HealAll:
        return "HealAll";
    case IntentType::Buff:
        return "Buff";
    case IntentType::Debuff:
        return "Debuff";
    case IntentType::Charge:
        return "Charge";
    case IntentType::Summon:
        return "Summon";
    case IntentType::Explode:
        return "Explode";
    }
    return "Unknown";
}

int GetTypePercent(EnemyId id, DamageType type)
{
    const EnemyDefinition &enemy = GetEnemyDefinition(id);
    if (enemy.weak == type)
    {
        return weakPercent;
    }
    return enemy.resists && enemy.resist == type ? resistPercent : 100;
}
