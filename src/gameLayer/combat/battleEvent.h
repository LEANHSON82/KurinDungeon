#pragma once
#include "enemies/enemyDefinition.h"
#include "status.h"

const int playerActor = -1;

inline bool IsHero(int actor)
{
    return actor < 0;
}

inline int GetHeroActor(int hero)
{
    return -1 - hero;
}

inline int GetHeroIndex(int actor)
{
    return -1 - actor;
}

enum class BattleEventType
{
    Damage,
    Block,
    Status,
    HpLoss,
    Heal,
    Death,
    Summon,
    Split,
    Clash,
    Guard,
    CardStart,
    SkillStart,
    Note,
};

struct BattleEvent
{
    BattleEventType type = BattleEventType::Damage;
    int source = playerActor;
    int target = playerActor;
    int value = 0;
    StatusType status = StatusType::Strength;
    int hpAfter = 0;
    int blockAfter = 0;
    int otherRoll = 0;
    int hitsLeft = 0;
    bool guarded = false;
    int slot = 0;
    int energy = 0;
    bool evade = false;
    bool counter = false;
    bool bleed = false;
    bool direct = false;
    bool spent = false;
    bool weak = false;
    bool resisted = false;
    bool quiet = false;
    bool tieLost = false;
    EnemyId newEnemy = EnemyId::Slime;
    int newMaxHp = 0;
};
