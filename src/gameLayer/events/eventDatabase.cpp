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

bool CanMeetEvent(EventId id, int tower)
{
    const std::vector<int> &towers = GetEvent(id).towers;
    return towers.empty() || std::find(towers.begin(), towers.end(), tower + 1) != towers.end();
}

static std::vector<EventId> GetFreshEvents(const std::vector<EventId> &seen, int tower)
{
    std::vector<EventId> fresh;
    for (int i = 0; i < eventCount; i++)
    {
        EventId id = static_cast<EventId>(i);
        if (CanMeetEvent(id, tower) && std::find(seen.begin(), seen.end(), id) == seen.end())
        {
            fresh.push_back(id);
        }
    }
    return fresh;
}

EventId RollEvent(std::mt19937 &rng, std::vector<EventId> &seen, int tower)
{
    std::vector<EventId> fresh = GetFreshEvents(seen, tower);
    if (fresh.empty())
    {
        seen.clear();
        fresh = GetFreshEvents(seen, tower);
    }
    std::uniform_int_distribution<int> pick(0, static_cast<int>(fresh.size()) - 1);
    EventId event = fresh[pick(rng)];
    seen.push_back(event);
    return event;
}
