#pragma once
#include <string>
#include <vector>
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
    Count,
};

const int eventCount = static_cast<int>(EventId::Count);

enum class OutcomeType
{
    LoseHp,
    Heal,
    GainGold,
    GainRelic,
    GainCard,
    GainMaxHp,
    LoseGold,
    LoseMaxHp,
    UpgradeCard,
    RemoveCard,
    GainRareCard,
    ChooseCard,
    Fight,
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
    int chance = 0;
    std::vector<Outcome> winOutcomes;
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
