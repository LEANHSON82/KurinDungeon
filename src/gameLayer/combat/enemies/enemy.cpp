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

bool IsAttack(IntentType type)
{
    return type == IntentType::Attack || type == IntentType::Pierce || type == IntentType::Drain || type == IntentType::Explode;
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
