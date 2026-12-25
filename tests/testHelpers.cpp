#include "testHelpers.h"
#include "relics/relicDatabase.h"
#include "run/runRules.h"

PlayerState MakeTeam(int hp, const std::vector<CharacterId> &heroes)
{
    PlayerState player;
    for (CharacterId id : heroes)
    {
        HeroState hero = MakeHero(id);
        hero.hp = hp;
        hero.maxHp = hp;
        player.heroes.push_back(hero);
    }
    return player;
}

PlayerState MakeSolo(int hp, CharacterId hero, CardId skill)
{
    PlayerState player = MakeTeam(hp, {hero});
    player.heroes[0].skills = {{skill, false}};
    return player;
}

int CountEvents(const std::vector<BattleEvent> &events, BattleEventType type)
{
    int count = 0;
    for (const BattleEvent &event : events)
    {
        count += event.type == type ? 1 : 0;
    }
    return count;
}

bool UseSkill(Battle &battle, int hero, CardId card, int target, int slot)
{
    for (int choice = 0; choice < choiceCount; choice++)
    {
        if (battle.CanUse(hero, choice) && battle.GetChoice(hero, choice).id == card)
        {
            return battle.Choose(hero, choice, target, slot);
        }
    }
    return false;
}

void StartTeamRun(RunState &run, std::uint32_t seed, int heroes, bool hard)
{
    std::vector<CharacterId> team;
    for (int i = 0; i < heroes; i++)
    {
        team.push_back(static_cast<CharacterId>(i));
    }
    StartNewRun(run, seed, team, RelicId::LuckyCoin, hard);
    ChooseTheme(run, 0);
}

int GetRelicPower(RelicId id, int helpers)
{
    const Relic &relic = GetRelic(id);
    return relic.effect.value + relic.grow * helpers;
}
