#pragma once
#include "status.h"

const int playerActor = -1;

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
};
