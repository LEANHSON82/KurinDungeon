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
    Count,
};

const int noteCount = static_cast<int>(BattleNote::Count);

const TraitDefinition &GetTraitDefinition(EnemyTrait trait);
const char *GetNoteText(BattleNote note);
