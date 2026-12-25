#include "relicDatabase.h"
#include <algorithm>
#include "data/relicLoader.h"

const int favouritePercent = 60;

static std::vector<Relic> relics;

void LoadRelics(const std::string &folder)
{
    relics = ReadRelics(folder + "relics.json");
}

const Relic &GetRelic(RelicId id)
{
    return relics[static_cast<int>(id)];
}

bool HasRelic(const std::vector<RelicId> &owned, RelicId id)
{
    return std::find(owned.begin(), owned.end(), id) != owned.end();
}

static std::vector<RelicId> GetFreeRelics(const std::vector<RelicId> &owned, Keyword keyword)
{
    std::vector<RelicId> pool;
    for (const Relic &relic : relics)
    {
        bool wanted = keyword == Keyword::None || relic.keyword == keyword;
        if (!relic.fused && wanted && !HasRelic(owned, relic.id))
        {
            pool.push_back(relic.id);
        }
    }
    return pool;
}

bool RollRelic(std::mt19937 &rng, const std::vector<RelicId> &owned, RelicId &relic, Keyword favourite)
{
    std::uniform_int_distribution<int> roll(1, 100);
    std::vector<RelicId> pool = GetFreeRelics(owned, roll(rng) <= favouritePercent ? favourite : Keyword::None);
    if (pool.empty())
    {
        pool = GetFreeRelics(owned, Keyword::None);
    }
    if (pool.empty())
    {
        return false;
    }

    std::uniform_int_distribution<int> pick(0, static_cast<int>(pool.size()) - 1);
    relic = pool[pick(rng)];
    return true;
}

std::vector<RelicId> GetStartingRelics()
{
    return {RelicId::MagicStaff, RelicId::PoisonVial, RelicId::BloodFang, RelicId::OakShield, RelicId::WarDrum, RelicId::FieldBandage, RelicId::CrackedMirror};
}

int CountKeyword(const std::vector<RelicId> &owned, Keyword keyword)
{
    int count = 0;
    for (RelicId id : owned)
    {
        const Relic &relic = GetRelic(id);
        if (relic.keyword == keyword)
        {
            count += relic.fused ? fusedWeight : 1;
        }
    }
    return count;
}

static Relic MakeSet(Keyword keyword, RelicTrigger trigger, Target target, EffectType type, int value, int grow, StatusType status = StatusType::Strength)
{
    Relic set;
    set.keyword = keyword;
    set.trigger = trigger;
    set.target = target;
    set.effect.type = type;
    set.effect.value = value;
    set.grow = grow;
    set.own = keyword == Keyword::Clash || keyword == Keyword::Guard;
    set.cursed = keyword == Keyword::Curse;
    set.effect.status = status;
    return set;
}

const Relic &GetSetBonus(Keyword keyword)
{
    static const Relic sets[keywordCount]{
        Relic{},
        MakeSet(Keyword::Burn, RelicTrigger::TurnStart, Target::AllEnemies, EffectType::ApplyStatus, 1, 3, StatusType::Burn),
        MakeSet(Keyword::Poison, RelicTrigger::TurnStart, Target::AllEnemies, EffectType::ApplyStatus, 1, 1, StatusType::Poison),
        MakeSet(Keyword::Bleed, RelicTrigger::TurnStart, Target::AllEnemies, EffectType::ApplyStatus, 1, 1, StatusType::Bleed),
        MakeSet(Keyword::Guard, RelicTrigger::TurnStart, Target::Self, EffectType::TeamBlock, 5, 0),
        MakeSet(Keyword::Clash, RelicTrigger::TurnStart, Target::Self, EffectType::TeamMorale, 1, 0),
        MakeSet(Keyword::Healing, RelicTrigger::TurnStart, Target::Self, EffectType::HealAlly, 1, 1),
        MakeSet(Keyword::Curse, RelicTrigger::TurnStart, Target::AllEnemies, EffectType::LoseHp, 1, 5),
    };
    return sets[static_cast<int>(keyword)];
}

RelicId GetFusedRelic(Keyword keyword)
{
    for (const Relic &relic : relics)
    {
        if (relic.fused && relic.keyword == keyword)
        {
            return relic.id;
        }
    }
    return RelicId::Count;
}

bool CanFuse(const std::vector<RelicId> &owned, int first, int second)
{
    int count = static_cast<int>(owned.size());
    if (first == second || first < 0 || second < 0 || first >= count || second >= count)
    {
        return false;
    }
    const Relic &a = GetRelic(owned[first]);
    const Relic &b = GetRelic(owned[second]);
    bool match = a.keyword != Keyword::None && a.keyword == b.keyword && !a.fused && !b.fused;
    return match && !HasRelic(owned, GetFusedRelic(a.keyword));
}
