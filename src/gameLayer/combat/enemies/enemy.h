#pragma once
#include <vector>
#include "combat/status.h"
#include "enemyDefinition.h"

struct Enemy
{
    EnemyId id = EnemyId::Slime;
    int maxHp = 0;
    int hp = 0;
    int block = 0;
    Statuses status;
    int step = 0;
    bool raging = false;
    bool alone = false;
    bool helped = false;
    Intent intent;
    std::vector<Intent> more;
};

Enemy CreateEnemy(EnemyId id);
int CountSkills(const Enemy &enemy);
const Intent &GetSkill(const Enemy &enemy, int skill);
Intent &EditSkill(Enemy &enemy, int skill);
const char *GetIntentName(IntentType type);
bool IsAttack(IntentType type);
bool HasAttackDice(IntentType type);
bool HasGuardDie(IntentType type);
int GetDieBase(const Intent &intent);
int GetTypePercent(EnemyId id, HitType hit, DamageType type);
bool DealsDamage(IntentType type);
