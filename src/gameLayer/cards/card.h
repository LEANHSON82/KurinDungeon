#pragma once
#include <string>
#include <vector>
#include "combat/damageType.h"
#include "combat/status.h"

enum class CardId
{
    Strike,
    ShieldBash,
    ShieldCharge,
    Defend,
    ThornStrike,
    Taunt,
    IronWall,
    Execute,
    Shoot,
    PoisonArrow,
    TripleShot,
    Dodge,
    DoubleShot,
    ToxicCloud,
    VenomBurst,
    DeadlyPoison,
    Spark,
    Ignite,
    Fireball,
    IceShield,
    FlameWave,
    Detonate,
    Wildfire,
    Meteor,
    TwinSlash,
    CrossCut,
    Whirlwind,
    Parry,
    BattleTrance,
    RecklessBlow,
    HeavyStrike,
    Finisher,
    QuickStab,
    Lacerate,
    Backstab,
    Vanish,
    SerratedEdge,
    CrimsonDance,
    BloodHarvest,
    Assassinate,
    AcidFlask,
    HealingDraught,
    Concoction,
    SmokeFlask,
    ToxicBomb,
    IronTonic,
    FireFlask,
    GrandElixir,
    HighNote,
    BattleHymn,
    Crescendo,
    SoundWall,
    Discord,
    WarMarch,
    Lullaby,
    GrandFinale,
    WildSwing,
    BloodPrice,
    SkullSplitter,
    Brace,
    Rampage,
    Cleave,
    BloodRush,
    LastStand,
    SoulBolt,
    CursedMark,
    SoulDrain,
    SpiritVeil,
    Wither,
    Nightmare,
    Haunt,
    Doom,
    RapidFists,
    RisingKick,
    DragonPalm,
    FlowingStep,
    SweepKick,
    IronBody,
    InnerFire,
    HundredFists,
    Count,
};

const int cardCount = static_cast<int>(CardId::Count);

enum class CardOwner
{
    Knight,
    Archer,
    Wizard,
    Duelist,
    Assassin,
    Alchemist,
    Bard,
    Berserker,
    Hexer,
    Monk,
};

enum class CardKind
{
    Attack,
    Guard,
};

enum class CardRarity
{
    Starter,
    Common,
    Uncommon,
    Rare,
};

enum class Target
{
    Self,
    SingleEnemy,
    AllEnemies,
};

enum class AreaStyle
{
    None,
    Sweep,
    Spin,
    Dash,
    Flames,
    Rain,
    Throw,
    Rise,
    Rings,
    Notes,
};

enum class EffectType
{
    Damage,
    DamageFromBurn,
    DamageFromThorns,
    DamageFromBleed,
    DamageFromMomentum,
    Block,
    Evade,
    Counter,
    BoostNextDie,
    FastBoost,
    SlowBoost,
    ApplyStatus,
    GainStatus,
    GiveStatus,
    DoublePoison,
    TriggerPoison,
    SpreadBurn,
    LoseHp,
    HealAlly,
    HealTeam,
    TeamBlock,
    TeamMorale,
    GainGold,
};

struct Effect
{
    EffectType type = EffectType::Damage;
    int value = 0;
    StatusType status = StatusType::Strength;
};

struct Card
{
    CardId id = CardId::Strike;
    CardOwner owner = CardOwner::Knight;
    std::string name;
    std::string picture;
    CardKind kind = CardKind::Attack;
    HitType hit = HitType::Slash;
    DamageType damage = DamageType::Physical;
    CardRarity rarity = CardRarity::Common;
    Target target = Target::SingleEnemy;
    AreaStyle area = AreaStyle::None;
    std::vector<Effect> effects;
    bool upgraded = false;
};

struct DeckCard
{
    CardId id = CardId::Strike;
    bool upgraded = false;
};

bool operator==(const DeckCard &a, const DeckCard &b);

std::string DescribeEffect(const Effect &effect, Target target, const Statuses &source, const Statuses &victim);
std::string DescribeEffects(const Card &card, const Statuses &source, const Statuses &victim);
std::string DescribeEffects(const Card &card);
const char *GetKindName(CardKind kind);
std::string GetCardName(const Card &card);
bool IsHit(EffectType type);
int CountHitDice(const Card &card);
bool IsGuard(EffectType type);
bool IsDie(EffectType type);
int CountBlockDice(const Card &card);
