#include "relicDatabase.h"
#include <algorithm>
#include "data/relicLoader.h"

static std::vector<Relic> relics;

void LoadRelics(const std::string &folder)
{
    relics = ReadRelics(folder + "relics.json");
}

const Relic &GetRelic(RelicId id)
{
    return relics[static_cast<int>(id)];
}

bool RollRelic(std::mt19937 &rng, const std::vector<RelicId> &owned, RelicId &relic, CardOwner owner)
{
    std::vector<RelicId> pool;
    for (int i = 0; i < relicCount; i++)
    {
        RelicId id = static_cast<RelicId>(i);
        bool alreadyOwned = std::find(owned.begin(), owned.end(), id) != owned.end();
        bool usable = owner == CardOwner::Neutral || GetRelic(id).owner == CardOwner::Neutral || GetRelic(id).owner == owner;
        if (!GetRelic(id).starter && !alreadyOwned && usable)
        {
            pool.push_back(id);
        }
    }
    if (pool.empty())
    {
        return false;
    }

    std::uniform_int_distribution<int> pick(0, static_cast<int>(pool.size()) - 1);
    relic = pool[pick(rng)];
    return true;
}
