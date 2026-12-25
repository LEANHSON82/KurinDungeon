#pragma once
#include <string>
#include "cards/card.h"
#include "keyword.h"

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
    StrawDoll,
    CrackedMirror,
    RavenFeather,
    BoneChime,
    BlackCandle,
    CursedIdol,
    Count,
};

const int relicCount = static_cast<int>(RelicId::Count);

enum class RelicTrigger
{
    BattleStart,
    TurnStart,
    ThirdTurn,
    AttackUsed,
    ClashWon,
    GuardWon,
    EnemyKilled,
    FirstHpLoss,
    BattleWon,
    Passive,
};

const int setSize = 3;
const int fusedWeight = 2;

struct Relic
{
    RelicId id = RelicId::OakShield;
    std::string name;
    std::string art;
    RelicTrigger trigger = RelicTrigger::BattleStart;
    int every = 1;
    Target target = Target::Self;
    Effect effect;
    int grow = 0;
    bool own = false;
    bool cursed = false;
    std::string text;
    Keyword keyword = Keyword::None;
    bool fused = false;
};

std::string DescribeRelic(const Relic &relic);
