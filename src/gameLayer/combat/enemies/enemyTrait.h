#pragma once

enum class EnemyTrait
{
    None,
    Graves,
    Stances,
    Challenge,
    HotFloor,
    Headsman,
    Lance,
    Momentum,
    HeavyBlade,
    Frenzy,
    HotCore,
    Followers,
    Charm,
    BlockBreaker,
    Pack,
    Swift,
    Rises,
    Healer,
    Hunter,
    Bulwark,
    Sniper,
    QuickDraw,
    Casting,
    Protector,
    Ambusher,
    Brawler,
    Plated,
    LastGift,
    Vampire,
    Marker,
    Piercer,
    Lash,
    Skewer,
    Thief,
    MoltenSkin,
    Fuse,
    Kindler,
    PackHunt,
    Shedding,
    Orders,
    Count,
};

const int traitCount = static_cast<int>(EnemyTrait::Count);

const int mostGraves = 3;
const int raisedHpPercent = 50;
const int stanceTurns = 2;
const int stanceBlock = 14;
const int challengeLoss = 2;
const int challengeGain = 1;
const int floorTurns = 3;
const int floorWins = 3;
const int floorBurn = 4;
const int headsmanDie = 4;
const int mostMomentum = 4;
const int momentumDie = 1;
const int momentumSpent = 3;
const int frenzyStrength = 1;
const int coreLimit = 5;
const int coreBurn = 4;
const int followerPercent = 50;
const int sacrificeDie = 5;
const int sacrificeHeal = 30;
const int lockTurns = 2;
const int packDie = 1;
const int swiftDie = 2;
const int riseHpPercent = 30;
const int bulwarkBlock = 10;
const int bulwarkPercent = 50;
const int sniperPercent = 150;
const int quickDrawDice = 1;
const int castingDie = 3;
const int protectorBlock = 5;
const int ambusherPoison = 1;
const int brawlerStrength = 1;
const int platedPercent = 50;
const int lastGiftHeal = 12;
const int vampirePercent = 50;
const int lashSlow = 2;
const int skewerPercent = 50;
const int thiefEnergy = 1;
const int moltenBurn = 2;
const int kindlerPercent = 150;
const int packHuntDie = 3;
const int twistSlow = 2;
const int twistEnergy = 1;
const int shedPercent = 20;
const int orderDie = 2;
const int orderBlock = 8;
const int attackOrder = 1;
const int shieldOrder = 2;

struct TraitDefinition
{
    const char *name = "";
    const char *text = "";
};

enum class BattleNote
{
    Grave,
    PounceStance,
    BearStance,
    Stronger,
    Weaker,
    FloorBurns,
    FloorCools,
    CoreErupts,
    Charmed,
    Locked,
    BlockBroken,
    Charging,
    Stopped,
    Rises,
    Slowed,
    Scared,
    EnergyStolen,
    Count,
};

const int noteCount = static_cast<int>(BattleNote::Count);

const TraitDefinition &GetTraitDefinition(EnemyTrait trait);
const char *GetNoteText(BattleNote note);
