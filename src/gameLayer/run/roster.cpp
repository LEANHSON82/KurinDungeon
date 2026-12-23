#include "roster.h"
#include <algorithm>

void FillRoster(RunState &run, const std::vector<CharacterId> &team)
{
    run.player.heroes.clear();
    run.bench.clear();
    for (CharacterId id : team)
    {
        run.player.heroes.push_back(MakeHero(id));
    }
    for (int i = 0; i < characterCount; i++)
    {
        CharacterId id = static_cast<CharacterId>(i);
        if (!IsInTeam(run, id))
        {
            run.bench.push_back(MakeHero(id));
        }
    }
}

int GetRosterSize(const RunState &run)
{
    return static_cast<int>(run.player.heroes.size() + run.bench.size());
}

const HeroState &GetRosterHero(const RunState &run, int index)
{
    int fielded = static_cast<int>(run.player.heroes.size());
    return index < fielded ? run.player.heroes[index] : run.bench[index - fielded];
}

HeroState &GetRosterHero(RunState &run, int index)
{
    int fielded = static_cast<int>(run.player.heroes.size());
    return index < fielded ? run.player.heroes[index] : run.bench[index - fielded];
}

int FindRosterHero(const RunState &run, CharacterId id)
{
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (GetRosterHero(run, i).character == id)
        {
            return i;
        }
    }
    return -1;
}

bool IsInTeam(const RunState &run, CharacterId id)
{
    for (const HeroState &hero : run.player.heroes)
    {
        if (hero.character == id)
        {
            return true;
        }
    }
    return false;
}

int CountLivingHeroes(const RunState &run)
{
    int count = 0;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        count += GetRosterHero(run, i).hp > 0 ? 1 : 0;
    }
    return count;
}

int GetWantedTeamSize(const RunState &run)
{
    return std::min(maxTeamSize, CountLivingHeroes(run));
}

bool CanFieldTeam(const RunState &run, const std::vector<CharacterId> &team)
{
    if (static_cast<int>(team.size()) != GetWantedTeamSize(run))
    {
        return false;
    }
    for (CharacterId id : team)
    {
        int hero = FindRosterHero(run, id);
        if (hero == -1 || GetRosterHero(run, hero).hp <= 0 || std::count(team.begin(), team.end(), id) != 1)
        {
            return false;
        }
    }
    if (run.teamPick != TeamPick::Gap)
    {
        return true;
    }
    for (const HeroState &hero : run.player.heroes)
    {
        if (std::find(team.begin(), team.end(), hero.character) == team.end())
        {
            return false;
        }
    }
    return true;
}

bool FieldTeam(RunState &run, const std::vector<CharacterId> &team)
{
    if (!CanFieldTeam(run, team))
    {
        return false;
    }
    std::vector<HeroState> fielded;
    std::vector<HeroState> rest;
    for (CharacterId id : team)
    {
        fielded.push_back(GetRosterHero(run, FindRosterHero(run, id)));
    }
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        if (std::find(team.begin(), team.end(), hero.character) == team.end())
        {
            rest.push_back(hero);
        }
    }
    run.player.heroes = fielded;
    run.bench = rest;
    run.teamPick = TeamPick::None;
    return true;
}

void BenchFallenHeroes(RunState &run)
{
    std::vector<HeroState> standing;
    for (const HeroState &hero : run.player.heroes)
    {
        if (hero.hp > 0)
        {
            standing.push_back(hero);
        }
        else
        {
            run.bench.push_back(hero);
        }
    }
    run.player.heroes = standing;
    if (static_cast<int>(standing.size()) < GetWantedTeamSize(run))
    {
        run.teamPick = TeamPick::Gap;
    }
}
