#pragma once
#include <string>
#include <vector>
#include "characters/talk.h"

enum class EventId
{
    OldShrine,
    AbandonedCamp,
    LostScroll,
    HiddenSpring,
    CursedChest,
    OldVeteran,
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
};

struct Event
{
    EventId id = EventId::OldShrine;
    std::string name;
    std::string text;
    NpcId npc = NpcId::Maiden;
    Talk talk;
    std::vector<EventChoice> choices;
};
