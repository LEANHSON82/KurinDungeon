#pragma once
#include <string>
#include <vector>
#include "combat/heart.h"
#include "combat/hitType.h"
#include "combat/shots/shot.h"
#include "combat/status.h"
#include "combat/strikeStyle.h"
#include "enemyTrait.h"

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
    Hellbat,
    LavaSlime,
    EvilEye,
    Imp,
    Hellhound,
    DemonArcher,
    BloodFiend,
    Ghostfire,
    DarkSpearman,
    HellGuard,
    Minotaur,
    FlameGolem,
    Demoness,
    Warlock,
    DemonLord,
    Soldier,
    Priest,
    Templar,
    ElfRanger,
    OldMage,
    BloodOrb,
    TridentDemon,
    WhipDemoness,
    HammerDemon,
    HellKnight,
    GreatSlime,
    Captain,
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
    Explode,
};

enum class Twist
{
    None,
    RaiseAll,
    ExtraDie,
    Lock,
    Sacrifice,
    SpendMomentum,
    Slow,
    Scare,
    StealEnergy,
    Rally,
};

struct Intent
{
    IntentType type = IntentType::Attack;
    int value = 0;
    HitType hit = HitType::Blunt;
    Heart heart = Heart::Valor;
    int hits = 1;
    StatusType status = StatusType::Weak;
    int attack = 1;
    StrikeStyle strike = StrikeStyle::None;
    ShotId shot = ShotId::None;
    int picture = 0;
    std::string name;
    int die = 0;
    int speed = 0;
    int slow = 0;
    bool special = false;
    bool wide = false;
    Twist twist = Twist::None;
    int extra = 0;
    int aim = 0;
    bool done = false;
    bool met = false;
};

struct EnemyDefinition
{
    EnemyId id = EnemyId::Slime;
    std::string name;
    std::string folder;
    std::string idle;
    std::vector<std::string> attacks;
    std::string appear;
    bool canBlock = false;
    int maxHp = 0;
    HitType weakHit = HitType::Slash;
    HitType resistHit = HitType::Blunt;
    Heart heart = Heart::Valor;
    int skills = 1;
    int speedLow = 1;
    int speedHigh = 5;
    std::vector<Intent> moves;
    std::vector<Intent> rageMoves;
    std::vector<Intent> aloneMoves;
    std::vector<Intent> stanceMoves;
    std::vector<Intent> specials;
    int rhythm = 0;
    int chargeDie = 0;
    EnemyTrait trait = EnemyTrait::None;
    bool canHelp = false;
    Intent helpMove;
    int thorns = 0;
    int anger = 0;
    EnemyId summon = EnemyId::Skeleton;
    int splitCount = 0;
    EnemyId splitInto = EnemyId::SmallSlime;
};
