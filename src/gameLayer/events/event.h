#pragma once
#include <string>
#include <vector>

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
    std::vector<Outcome> outcomes;
};

struct Event
{
    EventId id = EventId::OldShrine;
    std::string name;
    std::string text;
    std::vector<EventChoice> choices;
};
