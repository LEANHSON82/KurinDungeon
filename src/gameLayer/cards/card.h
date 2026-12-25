#pragma once
#include <string>
#include <vector>
#include "combat/heart.h"
#include "combat/strikeStyle.h"
#include "combat/hitType.h"
#include "combat/status.h"

enum class CardId
{
    Strike,
    ShieldBash,
    ShieldCharge,
    Defend,
    ThornStrike,
    GuardianBlade,
    Execute,
    Shoot,
    PoisonArrow,
    TripleShot,
    Dodge,
    DoubleShot,
    ToxicCloud,
    DeadlyPoison,
    Spark,
    Ignite,
    Fireball,
    IceShield,
    IceLance,
    FlameWave,
    Meteor,
    TwinSlash,
    CrossCut,
    Whirlwind,
    Parry,
    BattleTrance,
    HeavyStrike,
    Finisher,
    QuickStab,
    Lacerate,
    VenomDagger,
    Backstab,
    Vanish,
    CrimsonDance,
    BloodHarvest,
    AcidFlask,
    HealingDraught,
    Concoction,
    SmokeFlask,
    ToxicBomb,
    FireFlask,
    GrandElixir,
    HighNote,
    BattleHymn,
    Crescendo,
    SoundWall,
    Discord,
    Lullaby,
    GrandFinale,
    WildSwing,
    BloodPrice,
    SkullSplitter,
    Brace,
    Rampage,
    Cleave,
    LastStand,
    SoulBolt,
    CursedMark,
    SoulDrain,
    SpiritVeil,
    Wither,
    Nightmare,
    Doom,
    RapidFists,
    RisingKick,
    DragonPalm,
    FlowingStep,
    SweepKick,
    IronBody,
    HundredFists,
    Count,
};

const int cardCount = static_cast<int>(CardId::Count);
const int highestTier = 3;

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
    DamageWhenHurt,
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

enum class TechniqueId
{
    None,
    ExtraSwing,
    BigBlow,
    ShieldUp,
    StepBack,
    WideSwing,
    AllIn,
    FirstStrike,
    LastWord,
    Embers,
    Toxin,
    DeepCut,
    KindHand,
    Spikes,
    SharedShield,
    HitBack,
    Jinx,
    Count,
};

const int techniqueCount = static_cast<int>(TechniqueId::Count);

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
    Heart heart = Heart::Valor;
    int tier = 0;
    Target target = Target::SingleEnemy;
    AreaStyle area = AreaStyle::None;
    StrikeStyle strike = StrikeStyle::None;
    std::vector<Effect> effects;
    bool upgraded = false;
    TechniqueId technique = TechniqueId::None;
};

struct DeckCard
{
    CardId id = CardId::Strike;
    bool upgraded = false;
    TechniqueId technique = TechniqueId::None;
};

bool operator==(const DeckCard &a, const DeckCard &b);

std::string DescribeEffect(const Effect &effect, Target target, const Statuses &source, const Statuses &victim);
std::string DescribeEffects(const Card &card, const Statuses &source, const Statuses &victim);
std::string DescribeEffects(const Card &card);
const char *GetKindName(CardKind kind);
std::string GetCardName(const Card &card);
std::string GetCardTitle(const Card &card);
bool IsHit(EffectType type);
bool IsGuard(EffectType type);
bool IsDie(EffectType type);
