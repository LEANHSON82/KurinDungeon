#pragma once
#include <string>
#include "cards/card.h"

enum class RelicId
{
    FieldBandage,
    MagicStaff,
    OakShield,
    IronBuckler,
    EmberStone,
    Satchel,
    HexAmulet,
    WarDrum,
    LuckyCoin,
    WolfFang,
    RedMushroom,
    FireRing,
    ScoutBoots,
    SpikedShield,
    HeavyPlate,
    PoisonVial,
    SnakeFang,
    Tinder,
    EmberOrb,
    Count,
};

const int relicCount = static_cast<int>(RelicId::Count);

enum class RelicTrigger
{
    BattleStart,
    TurnStart,
    AttackPlayed,
    BattleWon,
};

struct Relic
{
    RelicId id = RelicId::OakShield;
    std::string name;
    std::string art;
    RelicTrigger trigger = RelicTrigger::BattleStart;
    Target target = Target::Self;
    Effect effect;
    bool starter = false;
    CardOwner owner = CardOwner::Neutral;
};

std::string DescribeRelic(const Relic &relic);
