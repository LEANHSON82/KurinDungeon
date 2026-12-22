#pragma once
#include <string>
#include <vector>
#include "combat/status.h"

enum class CardId
{
    Strike,
    Defend,
    ShieldBash,
    HeavyStrike,
    Cleave,
    GuardedStrike,
    Brace,
    Taunt,
    IronWall,
    CrushingBlow,
    RecklessBlow,
    Sweep,
    SpikedArmor,
    ShieldCharge,
    Menace,
    Execute,
    BattleCry,
    Bulwark,
    Fortress,
    BarbedShield,
    GroundSlam,
    Shoot,
    Dodge,
    PoisonArrow,
    QuickShot,
    DoubleShot,
    LegShot,
    HitAndRun,
    Snipe,
    WarningShot,
    PiercingArrow,
    ToxicCloud,
    Venom,
    TripleShot,
    SmokeBomb,
    Focus,
    ArrowRain,
    DeadlyPoison,
    Volley,
    RefillQuiver,
    Spark,
    IceShield,
    Ignite,
    Fireball,
    ArcaneBolt,
    FrostArmor,
    Hex,
    FlameWave,
    ManaBurst,
    Blizzard,
    FireWall,
    Curse,
    ArcanePower,
    Inferno,
    Meteor,
    Detonate,
    Channel,
    Firestorm,
    Kindle,
    Bandage,
    Steady,
    BattlePlan,
    Surge,
    SecondWind,
    LeechStrike,
    DarkPact,
    Adrenaline,
    HolyRadiance,
    BattleRhythm,
    BurningPages,
    ThornStrike,
    SpikeTrap,
    BrambleWall,
    PoisonDart,
    VenomBurst,
    LastArrow,
    ToxicTips,
    LeapBack,
    PaperCharm,
    HeatShield,
    Wildfire,
    Smolder,
    Scribe,
    Count,
};

const int cardCount = static_cast<int>(CardId::Count);
const int costX = -1;

enum class CardOwner
{
    Neutral,
    Knight,
    Archer,
    Wizard,
};

enum class CardKind
{
    Attack,
    Skill,
    Power,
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

enum class EffectType
{
    Damage,
    Block,
    DrawCards,
    GainEnergy,
    LoseHp,
    ApplyStatus,
    Heal,
    GainGold,
    DamageFromBurn,
    AddCard,
    DoublePoison,
    DamageFromThorns,
    DamagePerAttack,
    TriggerPoison,
    SpreadBurn,
    Evade,
    Counter,
    BoostNextDie,
    FastBoost,
    SlowBoost,
    WinDraw,
    GainStatus,
};

struct Effect
{
    EffectType type = EffectType::Damage;
    int value = 0;
    StatusType status = StatusType::Strength;
    CardId card = CardId::Strike;
};

struct Card
{
    CardId id = CardId::Strike;
    CardOwner owner = CardOwner::Neutral;
    std::string name;
    std::string picture;
    CardKind kind = CardKind::Attack;
    CardRarity rarity = CardRarity::Common;
    int cost = 0;
    Target target = Target::Self;
    std::vector<Effect> effects;
    bool exhaust = false;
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
std::string GetCostText(const Card &card);
bool IsHit(EffectType type);
int CountHitDice(const Card &card);
bool IsGuard(EffectType type);
bool IsDie(EffectType type);
int CountBlockDice(const Card &card);
bool HasDice(const Card &card);
