#include "eventDatabase.h"
#include <algorithm>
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

EventId RollEvent(std::mt19937 &rng, std::vector<EventId> &seen)
{
    if (static_cast<int>(seen.size()) >= eventCount)
    {
        seen.clear();
    }
    std::vector<EventId> fresh;
    for (int i = 0; i < eventCount; i++)
    {
        EventId id = static_cast<EventId>(i);
        if (std::find(seen.begin(), seen.end(), id) == seen.end())
        {
            fresh.push_back(id);
        }
    }
    std::uniform_int_distribution<int> pick(0, static_cast<int>(fresh.size()) - 1);
    EventId event = fresh[pick(rng)];
    seen.push_back(event);
    return event;
}
