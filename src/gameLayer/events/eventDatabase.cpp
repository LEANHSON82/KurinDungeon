#include "eventDatabase.h"
#include "data/eventLoader.h"

static std::vector<Event> events;

void LoadEvents(const std::string &folder)
{
    events = ReadEvents(folder + "events.json");
}

const Event &GetEvent(EventId id)
{
    return events[static_cast<int>(id)];
}

EventId RollEvent(std::mt19937 &rng)
{
    std::uniform_int_distribution<int> pick(0, eventCount - 1);
    return static_cast<EventId>(pick(rng));
}
