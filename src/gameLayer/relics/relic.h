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
    BrawlerGloves,
    OldTome,
    PocketForge,
    AshUrn,
    BloodFang,
    LootBag,
    WarriorScar,
    ThornCrown,
    Hourglass,
    NightCloak,
    MagicBattery,
    OldCompass,
    Anchor,
    HolyHammer,
    VenomJar,
    LightQuiver,
    OilLamp,
    BurningInk,
    Count,
};

const int relicCount = static_cast<int>(RelicId::Count);

enum class RelicTrigger
{
    BattleStart,
    TurnStart,
    AttackPlayed,
    BattleWon,
    SkillPlayed,
    PowerPlayed,
    CardExhausted,
    EnemyKilled,
    FirstHpLoss,
    HpLostOnTurn,
    ThirdTurn,
    TurnEndNoBlock,
    DeckShuffled,
    BigBlock,
    FirstSkill,
    Passive,
};

struct Relic
{
    RelicId id = RelicId::OakShield;
    std::string name;
    std::string art;
    RelicTrigger trigger = RelicTrigger::BattleStart;
    int every = 1;
    Target target = Target::Self;
    Effect effect;
    std::string text;
    bool starter = false;
    CardOwner owner = CardOwner::Neutral;
};

std::string DescribeRelic(const Relic &relic);
