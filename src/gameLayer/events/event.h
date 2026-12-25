#pragma once
#include <string>
#include <vector>
#include "characters/character.h"
#include "characters/talk.h"
#include "combat/enemies/enemyDefinition.h"

enum class EventId
{
    OldShrine,
    AbandonedCamp,
    LostScroll,
    HiddenSpring,
    CursedChest,
    OldVeteran,
    WanderingSmith,
    ForgettingPool,
    Crossroads,
    Ambush,
    DemonContract,
    RuinedLibrary,
    GhostFerry,
    MagpieNest,
    ArmWrestling,
    BigEgg,
    LanternNight,
    TrollBridge,
    ShadowMirror,
    DemonKitchen,
    Count,
};

const int eventCount = static_cast<int>(EventId::Count);

enum class OutcomeType
{
    LoseHp,
    Heal,
    GainGold,
    GainRelic,
    GainMaxHp,
    LoseGold,
    LoseMaxHp,
    UpgradeSkill,
    LearnSkill,
    Fight,
    Revive,
    LoseRelic,
};

struct Outcome
{
    OutcomeType type = OutcomeType::GainGold;
    int value = 0;
};

struct EventChoice
{
    std::string label;
    Talk talk;
    std::vector<Outcome> outcomes;
    int target = 0;
    Heart heart = Heart::Valor;
    bool hasFriend = false;
    CharacterId friendId = CharacterId::Knight;
    std::vector<Outcome> winOutcomes;
    std::vector<Outcome> loseOutcomes;
    Talk loseTalk;
};

struct Event
{
    EventId id = EventId::OldShrine;
    std::string name;
    std::string text;
    NpcId npc = NpcId::Maiden;
    Talk talk;
    std::vector<EventChoice> choices;
    std::vector<int> towers;
    std::vector<std::vector<EnemyId>> enemies;
};
