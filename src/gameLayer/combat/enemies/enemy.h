#pragma once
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
};

Enemy CreateEnemy(EnemyId id);
const char *GetIntentName(IntentType type);
bool IsAttack(IntentType type);
