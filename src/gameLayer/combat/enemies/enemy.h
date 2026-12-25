#pragma once
#include <vector>
#include "combat/status.h"
#include "enemyDefinition.h"

struct Enemy
{
    EnemyId id = EnemyId::Slime;
    int tag = 0;
    int maxHp = 0;
    int hp = 0;
    int block = 0;
    Statuses status;
    int step = 0;
    bool raging = false;
    bool alone = false;
    bool helped = false;
    int wait = 1;
    int special = 0;
    bool ready = false;
    int stack = 0;
    bool stance = false;
    int mark = 0;
    bool lostClash = false;
    bool markMet = false;
    bool markWon = false;
    bool wonClash = false;
    bool hitHero = false;
    bool struck = false;
    bool risen = false;
    Intent intent;
    std::vector<Intent> more;
};

Enemy CreateEnemy(EnemyId id);
int CountSkills(const Enemy &enemy);
const Intent &GetSkill(const Enemy &enemy, int skill);
Intent &EditSkill(Enemy &enemy, int skill);
const char *GetIntentName(IntentType type);
bool HasTrait(const Enemy &enemy, EnemyTrait trait);
const Intent &GetComingSpecial(const Enemy &enemy);
bool IsCharging(const Enemy &enemy, const Intent &intent);
std::vector<Intent> GetAllMoves(const EnemyDefinition &definition);
bool IsAttack(IntentType type);
bool HasAttackDice(IntentType type);
bool HasGuardDie(IntentType type);
int GetDieBase(const Intent &intent);
int GetTypePercent(EnemyId id, HitType hit, Heart heart);
bool DealsDamage(IntentType type);
