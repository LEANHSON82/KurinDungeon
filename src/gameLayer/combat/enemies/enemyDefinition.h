#pragma once
#include <string>
#include <vector>
#include "combat/status.h"

enum class EnemyId
{
    Slime,
    Guardian,
    Brute,
    Axeman,
    Warden,
    Bat,
    Skeleton,
    Werewolf,
    Orc,
    SkeletonArcher,
    ArmoredSkeleton,
    Deserter,
    Mercenary,
    OrcRider,
    GreatswordSkeleton,
    BlackLancer,
    Werebear,
    SmallSlime,
    Count,
};

const int enemyTypeCount = static_cast<int>(EnemyId::Count);

enum class IntentType
{
    Attack,
    Pierce,
    Drain,
    Defend,
    DefendAll,
    HealAll,
    Buff,
    Debuff,
    Charge,
    Summon,
};

struct Intent
{
    IntentType type = IntentType::Attack;
    int value = 0;
    int hits = 1;
    StatusType status = StatusType::Weak;
};

struct EnemyDefinition
{
    EnemyId id = EnemyId::Slime;
    std::string name;
    int maxHp = 0;
    std::vector<Intent> moves;
    std::vector<Intent> rageMoves;
    int thorns = 0;
    int anger = 0;
    EnemyId summon = EnemyId::Skeleton;
    int splitCount = 0;
    EnemyId splitInto = EnemyId::SmallSlime;
};
